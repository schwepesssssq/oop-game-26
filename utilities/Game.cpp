#include "Game.h"

#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <utility>

#include "Cell.h"
#include "ILogger.h"
#include "Move.h"
#include "Robot.h"
#include "RobotFactory.h"
#include "StatusFactory.h"

Game::Game(int map_width, int map_height, Difficulty difficulty)
    : difficulty_settings_(difficulty),
      map_(map_width, map_height),
      player_(nullptr),
      state_(GameState::kInProgress),
      moves_count_(1) {}

Game::Game(Map&& map, Difficulty difficulty)
    : difficulty_settings_(difficulty),
      map_(std::move(map)),
      player_(nullptr),
      state_(GameState::kInProgress),
      moves_count_(1) {
  for (Robot* robot : map_.GetRobots()) {
    if (robot->GetTeam() == Team::kPlayer) {
      player_ = robot;
      break;
    }
  }

  if (!player_) {
    throw std::runtime_error("Player not found");
  }
}

bool Game::AddPlayerRobot(int x, int y) {
  if (player_ != nullptr || !map_.IsCellWalkable(x, y)) {
    return false;
  }

  auto player = std::make_unique<Robot>(100, 100, 15, 2, Team::kPlayer, x, y);

  player->SetLogger(logger_);

  Robot* player_ptr = player.get();

  map_.AddRobot(std::move(player));

  player_ = player_ptr;

  map_.UpdateVisibility(x, y, player_->GetVisionRadius());

  return true;
}

bool Game::AddEnemyRobot(int x, int y) {
  if (!map_.IsCellWalkable(x, y)) {
    return false;
  }

  int health = difficulty_settings_.ModifyEnemyHealth(100);
  int attack = difficulty_settings_.ModifyEnemyAttack(15);

  auto enemy =
      std::make_unique<Robot>(health, 100, attack, 2, Team::kEnemy, x, y);

  enemy->SetLogger(logger_);

  int random_spell = 2 + (std::rand() % 2);

  enemy->AddAbility(random_spell);

  map_.AddRobot(std::move(enemy));

  return true;
}

bool Game::AddFactory(int x, int y, int spawn_interval) {
  for (int dy = 0; dy < 2; ++dy) {
    for (int dx = 0; dx < 2; ++dx) {
      if (!map_.IsCellWalkable(x + dx, y + dy)) {
        return false;
      }
    }
  }

  int modified_interval =
      difficulty_settings_.ModifyFactoryInterval(spawn_interval);

  auto factory = std::make_unique<RobotFactory>(x, y, modified_interval);

  map_.AddFactory(std::move(factory));

  for (int dy = 0; dy < 2; ++dy) {
    for (int dx = 0; dx < 2; ++dx) {
      map_.GetCell(x + dx, y + dy)->SetCellType(CellType::kFactory);
    }
  }

  return true;
}

Map& Game::GetMap() { return map_; }

bool Game::PlayerMove(Direction direction) {
  if (state_ != GameState::kInProgress || !player_) {
    return false;
  }

  ProcessStartTurn();

  if (player_->GetHealth() <= 0) {
    CheckGameState();
    return false;
  }

  bool action_performed = false;

  while (player_->GetMovePoints() > 0) {
    MoveResult result = move_.TryToMove(*player_, direction, map_);

    if (result == MoveResult::kBlocked) {
      break;
    }

    action_performed = true;

    if (result == MoveResult::kInteracted) {
      break;
    }

    map_.UpdateVisibility(player_->GetPosX(), player_->GetPosY(),
                          player_->GetVisionRadius());
  }

  EndMove();

  return action_performed;
}

int Game::GetPlayerPendingUpgrades() const {
  if (player_ == nullptr) {
    return 0;
  }

  return player_->GetPendingUpgrades();
}

void Game::EndMove() {
  CleanupDeadRobots();
  CheckGameState();

  if (state_ != GameState::kInProgress) {
    return;
  }

  EnemyMove();

  CleanupDeadRobots();
  CheckGameState();

  if (state_ != GameState::kInProgress) {
    return;
  }

  for (RobotFactory* factory : map_.GetFactories()) {
    factory->UpdateAndTrySpawn(*this);
  }

  if (player_ && player_->GetHealth() > 0) {
    player_->ProcessStatusesEnd();

    if (player_->GetHealth() > 0) {
      player_->RestoreEnergy(difficulty_settings_.GetEnergyRegen());

      player_->ResetMovePoints();
    }
  }

  CleanupDeadRobots();
  CheckGameState();

  ability_used_this_turn_ = false;
  turn_started_ = false;

  ++moves_count_;
}

void Game::EnemyMove() {
  if (!player_ || player_->GetHealth() <= 0) {
    return;
  }

  int player_x = player_->GetPosX();
  int player_y = player_->GetPosY();

  for (Robot* enemy : map_.GetRobots()) {
    if (enemy == player_ || enemy->GetHealth() <= 0) {
      continue;
    }

    if (player_->GetHealth() <= 0) {
      break;
    }

    enemy->ProcessStatusesStart();

    if (enemy->GetHealth() <= 0) {
      continue;
    }

    while (enemy->GetMovePoints() > 0) {
      int enemy_x = enemy->GetPosX();
      int enemy_y = enemy->GetPosY();

      Direction best_dir = Direction::kUp;

      if (std::abs(player_x - enemy_x) > std::abs(player_y - enemy_y)) {
        best_dir = (player_x > enemy_x) ? Direction::kRight : Direction::kLeft;
      } else {
        best_dir = (player_y > enemy_y) ? Direction::kDown : Direction::kUp;
      }

      MoveResult result = move_.TryToMove(*enemy, best_dir, map_);

      if (result == MoveResult::kBlocked || result == MoveResult::kInteracted) {
        break;
      }

      if (player_->GetHealth() <= 0) {
        break;
      }
    }

    if (enemy->GetHealth() > 0) {
      enemy->ProcessStatusesEnd();
      enemy->RestoreEnergy(kEnemyEnergyRegenPerTurn);
      enemy->ResetMovePoints();
    }
  }
}

void Game::CleanupDeadRobots() {
  std::vector<Robot*> dead_robots;

  for (Robot* robot : map_.GetRobots()) {
    if (robot != player_ && robot->GetHealth() <= 0) {
      dead_robots.push_back(robot);
    }
  }

  for (Robot* robot : dead_robots) {
    Log(LogLevel::kGameInfo, "Enemy at (" + std::to_string(robot->GetPosX()) +
                                 ", " + std::to_string(robot->GetPosY()) +
                                 ") destroyed");

    map_.DeleteRobot(robot);
  }
}

void Game::CheckGameState() {
  if (!player_ || player_->GetHealth() <= 0 || player_->GetEnergy() < 6) {
    state_ = GameState::kPlayerLost;
  } else if (map_.GetRobots().size() == 1) {
    state_ = GameState::kPlayerWon;
  }
}

bool Game::AddAbilityToPlayer(int ability_id) {
  if (!player_ || player_->GetHealth() <= 0) {
    return false;
  }

  return player_->AddAbility(ability_id);
}

bool Game::PlayerUseAbility(int slot_index, const AbilityTarget& target) {
  if (state_ != GameState::kInProgress) {
    Log(LogLevel::kGameError, "Player cannot use ability: game is finished");
    return false;
  }

  if (!player_) {
    Log(LogLevel::kGameError, "Cannot use ability: player not found");
    return false;
  }

  if (player_->GetHealth() <= 0) {
    Log(LogLevel::kGameError, "Player cannot use ability: robot is dead");
    return false;
  }

  if (HasModifier(GameModifier::kRandomStatusPerTurn)) {
    ProcessStartTurn();

    if (player_->GetHealth() <= 0) {
      Log(LogLevel::kGameError,
          "Player cannot use ability: "
          "robot died at the start of the turn");

      CheckGameState();
      return false;
    }
  }

  if (HasModifier(GameModifier::kSingleAbilityPerTurn) &&
      ability_used_this_turn_) {
    Log(LogLevel::kGameError,
        "Player cannot use ability: "
        "only one ability per turn is allowed");

    return false;
  }

  bool success = player_->UseAbility(slot_index, map_, target);

  if (success) {
    ability_used_this_turn_ = true;

    CleanupDeadRobots();

    map_.UpdateVisibility(player_->GetPosX(), player_->GetPosY(),
                          player_->GetVisionRadius());

    CheckGameState();
  }

  return success;
}

bool Game::PlayerProcessUpgrade(UpgradeChoice choice, int selection) {
  if (!player_) {
    Log(LogLevel::kGameError, "Cannot process upgrade: player not found");
    return false;
  }

  if (HasModifier(GameModifier::kDisableAbilityUpgrade) &&
      choice == UpgradeChoice::kUpgradeAbility) {
    Log(LogLevel::kGameError,
        "Player cannot upgrade ability: disabled by modifier");
    return false;
  }

  return player_->ProcessUpgrade(choice, selection);
}

void Game::ProcessStartTurn() {
  if (state_ != GameState::kInProgress || !player_ ||
      player_->GetHealth() <= 0) {
    return;
  }

  if (HasModifier(GameModifier::kRandomStatusPerTurn)) {
    if (turn_started_) {
      return;
    }

    ApplyRandomStatus();

    turn_started_ = true;
  }

  player_->ProcessStatusesStart();
}

const Map& Game::GetMap() const { return map_; }
const Robot* Game::GetPlayer() const { return player_; }
GameState Game::GetState() const { return state_; }
int Game::GetMoveCount() const { return moves_count_; }

std::unique_ptr<Robot> Game::ExtractPlayer() {
  if (player_ == nullptr) {
    return nullptr;
  }

  auto extracted_player = map_.ExtractRobot(player_);

  if (extracted_player) {
    extracted_player->SetLogger(nullptr);

    player_ = nullptr;
  }

  return extracted_player;
}

bool Game::ReplacePlayer(std::unique_ptr<Robot>& player) {
  if (!player || !player_) {
    return false;
  }

  if (player->GetTeam() != Team::kPlayer || player->GetHealth() <= 0) {
    return false;
  }

  if (state_ != GameState::kInProgress) {
    return false;
  }

  int spawn_x = player_->GetPosX();
  int spawn_y = player_->GetPosY();

  Robot* new_player = player.get();

  if (!map_.SwapRobot(player_, player)) {
    return false;
  }

  player_ = new_player;

  player_->SetLogger(logger_);

  player.reset();

  player_->SetPosition(spawn_x, spawn_y);
  player_->PrepareForNextLevel(
      HasModifier(GameModifier::kKeepStatusesBetweenLevels));

  map_.UpdateVisibility(spawn_x, spawn_y, player_->GetVisionRadius());

  return true;
}

void Game::Serialize(std::ostream& out) const {
  out << "GAME\n";

  out << static_cast<int>(state_) << ' ' << moves_count_ << ' '
      << static_cast<int>(GetDifficulty()) << '\n';

  out << "MODIFIERS\n";

  modifiers_.Serialize(out);

  out << (ability_used_this_turn_ ? 1 : 0) << ' ' << (turn_started_ ? 1 : 0)
      << '\n';

  out << "END_MODIFIERS\n";

  map_.Serialize(out);

  out << "END_GAME\n";
}

std::unique_ptr<Game> Game::Deserialize(std::istream& in, int version) {
  if (version < 2 || version > 4) {
    throw std::runtime_error("Unsupported game version");
  }

  std::string marker;

  if (!(in >> marker) || marker != "GAME") {
    throw std::runtime_error("Expected GAME");
  }

  int state_id;
  int moves_count;
  int difficulty_id;

  if (!(in >> state_id >> moves_count >> difficulty_id)) {
    throw std::runtime_error("Failed to read game data");
  }

  if (state_id < 0 || state_id > 2) {
    throw std::runtime_error("Invalid game state");
  }

  if (moves_count < 1) {
    throw std::runtime_error("Invalid move count");
  }

  if (difficulty_id < static_cast<int>(Difficulty::kEasy) ||
      difficulty_id > static_cast<int>(Difficulty::kHard)) {
    throw std::runtime_error("Invalid difficulty");
  }

  Difficulty difficulty = static_cast<Difficulty>(difficulty_id);

  GameModifiers modifiers;

  int ability_used = 0;
  int turn_started = 0;

  if (version >= 3) {
    if (!(in >> marker) || marker != "MODIFIERS") {
      throw std::runtime_error("Expected MODIFIERS");
    }

    modifiers.Deserialize(in);

    if (!(in >> ability_used) || (ability_used != 0 && ability_used != 1)) {
      throw std::runtime_error("Invalid ability usage flag");
    }

    if (version >= 4) {
      if (!(in >> turn_started) || (turn_started != 0 && turn_started != 1)) {
        throw std::runtime_error("Invalid turn started flag");
      }
    }

    if (!(in >> marker) || marker != "END_MODIFIERS") {
      throw std::runtime_error("Expected END_MODIFIERS");
    }
  }

  Map map = Map::Deserialize(in);

  if (!(in >> marker) || marker != "END_GAME") {
    throw std::runtime_error("Expected END_GAME");
  }

  auto game = std::unique_ptr<Game>(new Game(std::move(map), difficulty));

  game->state_ = static_cast<GameState>(state_id);
  game->moves_count_ = moves_count;

  game->SetModifiers(modifiers);

  game->ability_used_this_turn_ = (ability_used == 1);
  game->turn_started_ = (turn_started == 1);

  return game;
}

bool Game::TransferPlayerTo(Game& next_game) {
  if (this == &next_game) {
    return false;
  }

  if (!player_ || !next_game.player_) {
    return false;
  }

  if (state_ != GameState::kPlayerWon ||
      next_game.state_ != GameState::kInProgress) {
    return false;
  }

  if (player_->GetTeam() != Team::kPlayer || player_->GetHealth() <= 0 ||
      next_game.player_->GetTeam() != Team::kPlayer ||
      next_game.player_->GetHealth() <= 0) {
    return false;
  }

  int old_x = player_->GetPosX();
  int old_y = player_->GetPosY();

  int spawn_x = next_game.player_->GetPosX();
  int spawn_y = next_game.player_->GetPosY();

  if (!map_.SwapRobot(player_, next_game.map_, next_game.player_)) {
    return false;
  }

  std::swap(player_, next_game.player_);

  player_->SetLogger(logger_);

  next_game.player_->SetLogger(next_game.logger_);

  player_->SetPosition(old_x, old_y);

  next_game.player_->SetPosition(spawn_x, spawn_y);
  next_game.player_->PrepareForNextLevel(
      next_game.HasModifier(GameModifier::kKeepStatusesBetweenLevels));

  next_game.map_.UpdateVisibility(spawn_x, spawn_y,
                                  next_game.player_->GetVisionRadius());

  return true;
}

Difficulty Game::GetDifficulty() const {
  return difficulty_settings_.GetDifficulty();
}

void Game::SetModifiers(const GameModifiers& modifiers) {
  modifiers_ = modifiers;
}

const GameModifiers& Game::GetModifiers() const { return modifiers_; }

bool Game::HasModifier(GameModifier modifier) const {
  return modifiers_.HasModifier(modifier);
}

bool Game::IsAbilityUsedThisTurn() const { return ability_used_this_turn_; }

void Game::ApplyRandomStatus() {
  if (!player_ || player_->GetHealth() <= 0) {
    return;
  }

  if (!HasModifier(GameModifier::kRandomStatusPerTurn)) {
    return;
  }

  StatusFactory factory;

  auto status = factory.CreateRandom(status_generator_);

  std::string status_name = status->GetName();

  player_->AddStatus(std::move(status));

  Log(LogLevel::kGameInfo, "Turn " + std::to_string(moves_count_) +
                               ": Player received random status " +
                               status_name);
}

bool Game::IsTurnStarted() const { return turn_started_; }

void Game::SetLogger(const ILogger* logger) {
  logger_ = logger;

  move_.SetLogger(logger_);

  for (Robot* robot : map_.GetRobots()) {
    robot->SetLogger(logger_);
  }
}

const ILogger* Game::GetLogger() const { return logger_; }

void Game::Log(LogLevel level, const std::string& message) const {
  if (logger_) {
    logger_->Log(level, message);
  }
}