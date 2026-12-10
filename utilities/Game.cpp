#include "Game.h"

#include <algorithm>
#include <cstdlib>

#include "Cell.h"
#include "Move.h"
#include "Robot.h"
#include "RobotFactory.h"

Game::Game(int map_width, int map_height)
    : map_(map_width, map_height),
      player_(nullptr),
      state_(GameState::kInProgress),
      moves_count_(1) {}

bool Game::AddPlayerRobot(int x, int y) {
  if (player_ != nullptr || !map_.IsCellWalkable(x, y)) {
    return false;
  }

  auto player = std::make_unique<Robot>(100, 100, 15, 2, Team::kPlayer, x, y);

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

  auto enemy = std::make_unique<Robot>(100, 100, 15, 2, Team::kEnemy, x, y);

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

  auto factory = std::make_unique<RobotFactory>(x, y, spawn_interval);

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
  ProcessStartTurn();
  if (state_ != GameState::kInProgress || !player_ || player_->GetHealth() <= 0)
    return false;

  if (!player_->CanMove()) {
    EndMove();
    return false;
  }
  bool made_any_move = false;

  while (player_->GetMovePoints() > 0) {
    bool step_success = Move::TryToMove(*player_, direction, map_);

    if (!step_success) break;

    made_any_move = true;
    map_.UpdateVisibility(player_->GetPosX(), player_->GetPosY(),
                          player_->GetVisionRadius());
  }

  if (made_any_move) {
    EndMove();
    return true;
  }

  CheckGameState();
  return false;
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

  if (state_ != GameState::kInProgress) return;

  EnemyMove();

  for (auto factory : map_.GetFactories()) {
    factory->UpdateAndTrySpawn(*this);
  }

  CleanupDeadRobots();

  if (player_ && player_->GetHealth() > 0) {
    player_->ProcessStatusesEnd();
    player_->RestoreEnergy(kEnergyRegenPerTurn);
    player_->ResetMovePoints();
  }

  for (auto& enemy : map_.GetRobots()) {
    if (enemy == player_) {
      continue;
    }
    enemy->ProcessStatusesEnd();
    enemy->RestoreEnergy(kEnergyRegenPerTurn);
    enemy->ResetMovePoints();
  }

  CheckGameState();
  ++moves_count_;
}

void Game::EnemyMove() {
  if (!player_) return;

  int player_x = player_->GetPosX();
  int player_y = player_->GetPosY();

  for (auto& enemy : map_.GetRobots()) {
    if (enemy == player_) {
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

      bool moved = Move::TryToMove(*enemy, best_dir, map_);

      if (!moved) {
        enemy->UseMovePoints(enemy->GetMovePoints());
        break;
      }
    }
  }
}

void Game::CleanupDeadRobots() {
  std::vector<Robot*> dead_robots;

  for (Robot* robot : map_.GetRobots()) {
    if (robot == player_) {
      continue;
    }

    if (robot->GetHealth() <= 0) {
      dead_robots.push_back(robot);
    }
  }

  for (Robot* robot : dead_robots) {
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
  if (state_ != GameState::kInProgress || !player_ ||
      player_->GetHealth() <= 0) {
    return false;
  }

  bool success = player_->UseAbility(slot_index, map_, target);

  if (success) {
    map_.UpdateVisibility(player_->GetPosX(), player_->GetPosY(),
                          player_->GetVisionRadius());
  }

  return success;
}

bool Game::PlayerProcessUpgrade(UpgradeChoice choice, int selection) {
  if (player_ == nullptr) {
    return false;
  }

  return player_->ProcessUpgrade(choice, selection);
}

void Game::ProcessStartTurn() {
  if (player_ && player_->GetHealth() > 0) {
    player_->ProcessStatusesStart();
  }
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

  Robot* old_player = player_;
  Robot* new_player = player.get();

  map_.AddRobot(std::move(player));

  map_.DeleteRobot(old_player);

  player_ = new_player;

  player_->SetPosition(spawn_x, spawn_y);
  player_->PrepareForNextLevel();

  map_.UpdateVisibility(spawn_x, spawn_y, player_->GetVisionRadius());

  return true;
}