#include "Deserializer.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "AbilityFactory.h"
#include "Cell.h"
#include "Game.h"
#include "GameModifiers.h"
#include "Inventory.h"
#include "Map.h"
#include "Robot.h"
#include "RobotFactory.h"
#include "StatusFactory.h"
#include "abilities/AoEAttack.h"
#include "abilities/Healing.h"
#include "abilities/RangeAttack.h"
#include "abilities/Teleportation.h"
#include "statuses/BurningStatus.h"
#include "statuses/OverloadStatus.h"
#include "statuses/ShieldStatus.h"
#include "statuses/SlowStatus.h"

Cell Deserializer::DeserializeCell(std::istream& in) {
  std::string marker;

  if (!(in >> marker) || marker != "CELL") {
    throw std::runtime_error("Expected CELL");
  }

  int type_id;
  int move_cost;
  int discovered;
  int visible;

  if (!(in >> type_id >> move_cost >> discovered >> visible)) {
    throw std::runtime_error("Failed to read cell data");
  }

  if (type_id < 0 || type_id > 2) {
    throw std::runtime_error("Invalid cell type");
  }

  if (move_cost <= 0) {
    throw std::runtime_error("Invalid cell move cost");
  }

  if ((discovered != 0 && discovered != 1) || (visible != 0 && visible != 1)) {
    throw std::runtime_error("Invalid cell visibility");
  }

  if (visible == 1 && discovered == 0) {
    throw std::runtime_error("Invalid cell discovery state");
  }

  Cell cell(static_cast<CellType>(type_id), move_cost);

  cell.is_discovered_ = discovered == 1;
  cell.is_visible_ = visible == 1;

  int trap_count;

  if (!(in >> trap_count) || trap_count < 0) {
    throw std::runtime_error("Invalid trap count");
  }

  for (int i = 0; i < trap_count; ++i) {
    auto status = DeserializeStatus(in);

    cell.AddTrapStatus(std::move(status));
  }

  if (!(in >> marker) || marker != "END_CELL") {
    throw std::runtime_error("Expected END_CELL");
  }

  return cell;
}

std::unique_ptr<Robot> Deserializer::DeserializeRobot(std::istream& in) {
  std::string marker;

  if (!(in >> marker) || marker != "ROBOT") {
    throw std::runtime_error("Expected ROBOT");
  }

  int team_id;
  int max_health, health;
  int max_energy, energy;
  int attack, speed;
  int experience, experience_threshold, rank;
  int x, y;
  int move_points, vision_radius;
  int pending_upgrades;

  if (!(in >> team_id >> max_health >> health >> max_energy >> energy >>
        attack >> speed >> experience >> experience_threshold >> rank >> x >>
        y >> move_points >> vision_radius >> pending_upgrades)) {
    throw std::runtime_error("Failed to read robot data");
  }

  if (team_id != 0 && team_id != 1) {
    throw std::runtime_error("Invalid robot team");
  }

  if (max_health <= 0 || health < 0 || health > max_health || max_energy <= 0 ||
      energy < 0 || energy > max_energy) {
    throw std::runtime_error("Invalid robot health or energy");
  }

  if (attack <= 0 || speed <= 0 || vision_radius <= 0 || move_points < 0 ||
      move_points > speed) {
    throw std::runtime_error("Invalid robot characteristics");
  }

  if (rank <= 0 || experience < 0 || experience_threshold != 10LL * rank ||
      experience / 10 + 1 != rank) {
    throw std::runtime_error("Invalid robot experience or rank");
  }

  if (pending_upgrades < 0 || pending_upgrades > rank - 1) {
    throw std::runtime_error("Invalid pending upgrades");
  }

  if (x < 0 || y < 0) {
    throw std::runtime_error("Invalid robot position");
  }

  auto robot = std::make_unique<Robot>(max_health, max_energy, attack, speed,
                                       static_cast<Team>(team_id), x, y);

  robot->health_ = health;
  robot->energy_ = energy;
  robot->current_experience_ = experience;
  robot->experience_to_rank_up_ = experience_threshold;
  robot->rank_ = rank;
  robot->move_points_ = move_points;
  robot->vision_radius_ = vision_radius;
  robot->pending_upgrades_ = pending_upgrades;

  DeserializeInventory(in, robot->inventory_);

  int status_count;

  if (!(in >> status_count) || status_count < 0 || status_count > 4) {
    throw std::runtime_error("Invalid status count");
  }

  for (int i = 0; i < status_count; ++i) {
    auto status = DeserializeStatus(in);

    for (const auto& existing : robot->statuses_) {
      if (existing->GetName() == status->GetName()) {
        throw std::runtime_error("Duplicate robot status");
      }
    }

    robot->statuses_.push_back(std::move(status));
  }

  if (!(in >> marker) || marker != "END_ROBOT") {
    throw std::runtime_error("Expected END_ROBOT");
  }

  return robot;
}

std::unique_ptr<RobotFactory> Deserializer::DeserializeRobotFactory(
    std::istream& in) {
  std::string marker;

  if (!(in >> marker) || marker != "FACTORY") {
    throw std::runtime_error("Expected FACTORY");
  }

  int x, y;
  int spawn_interval;
  int move_count;

  if (!(in >> x >> y >> spawn_interval >> move_count)) {
    throw std::runtime_error("Failed to read factory data");
  }

  if (x < 0 || y < 0) {
    throw std::runtime_error("Invalid factory position");
  }

  if (spawn_interval <= 0) {
    throw std::runtime_error("Invalid factory spawn interval");
  }

  if (move_count < 0 || move_count >= spawn_interval) {
    throw std::runtime_error("Invalid factory move count");
  }

  int ability_id = -1;
  if (in >> marker && marker == "ABILITY") {
    if (!(in >> ability_id) || (ability_id != 2 && ability_id != 3))
      throw std::runtime_error("Invalid factory ability");
    in >> marker;
  }
  if (!in || marker != "END_FACTORY") {
    throw std::runtime_error("Expected END_FACTORY");
  }

  auto factory =
      std::make_unique<RobotFactory>(x, y, spawn_interval, ability_id);

  factory->move_count_ = move_count;

  return factory;
}

void Deserializer::DeserializeInventory(std::istream& in, Inventory& obj) {
  int count;

  if (!(in >> count) || count < 0 || count > obj.GetInventoryLimit()) {
    throw std::runtime_error("Invalid inventory size");
  }

  Inventory temporary;

  for (int i = 0; i < count; ++i) {
    auto ability = DeserializeAbility(in);

    if (!temporary.AddAbility(std::move(ability))) {
      throw std::runtime_error("Invalid inventory ability");
    }
  }

  obj.inventory_.swap(temporary.inventory_);
}

Map Deserializer::DeserializeMap(std::istream& in) {
  std::string marker;

  if (!(in >> marker) || marker != "MAP") {
    throw std::runtime_error("Expected MAP");
  }

  int width, height;

  if (!(in >> width >> height)) {
    throw std::runtime_error("Failed to read map size");
  }

  if (width < Map::kMinSize || width > Map::kMaxSize ||
      height < Map::kMinSize || height > Map::kMaxSize) {
    throw std::runtime_error("Invalid map size");
  }

  Map map(width, height);

  if (!(in >> marker) || marker != "CELLS") {
    throw std::runtime_error("Expected CELLS");
  }

  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      map.grid_[y][x] = DeserializeCell(in);
    }
  }

  if (!(in >> marker) || marker != "ROBOTS") {
    throw std::runtime_error("Expected ROBOTS");
  }

  int robot_count;

  if (!(in >> robot_count) || robot_count < 0) {
    throw std::runtime_error("Invalid robot count");
  }

  for (int i = 0; i < robot_count; ++i) {
    auto robot = DeserializeRobot(in);

    map.AddRobot(std::move(robot));
  }

  if (!(in >> marker) || marker != "FACTORIES") {
    throw std::runtime_error("Expected FACTORIES");
  }

  int factory_count;

  if (!(in >> factory_count) || factory_count < 0 ||
      factory_count > (width * height) / 4) {
    throw std::runtime_error("Invalid factory count");
  }

  for (int i = 0; i < factory_count; ++i) {
    auto factory = DeserializeRobotFactory(in);

    map.AddFactory(std::move(factory));
  }

  if (!(in >> marker) || marker != "END_MAP") {
    throw std::runtime_error("Expected END_MAP");
  }

  map.ValidateLoadedMap();

  return map;
}

std::unique_ptr<Game> Deserializer::DeserializeGame(std::istream& in,
                                                    int version) {
  if (version < 2 || version > 5) {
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

    DeserializeGameModifiers(in, modifiers);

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

  Map map = DeserializeMap(in);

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

void Deserializer::DeserializeGameModifiers(std::istream& in,
                                            GameModifiers& obj) {
  int count;

  if (!(in >> count) || count < 0 || count > 4) {
    throw std::runtime_error("Invalid modifier count");
  }

  GameModifiers temporary;

  for (int i = 0; i < count; ++i) {
    int modifier_id;

    if (!(in >> modifier_id)) {
      throw std::runtime_error("Failed to read modifier");
    }

    if (modifier_id < 0 || modifier_id > 3) {
      throw std::runtime_error("Invalid modifier ID");
    }

    if (!temporary.AddModifier(static_cast<GameModifier>(modifier_id))) {
      throw std::runtime_error("Duplicate game modifier");
    }
  }

  obj.modifiers_.swap(temporary.modifiers_);
}

std::unique_ptr<Ability> Deserializer::DeserializeAbility(std::istream& in) {
  int id;

  if (!(in >> id)) {
    throw std::runtime_error("Failed to read ability ID");
  }

  switch (id) {
    case 0: {
      int radius, damage;

      if (!(in >> radius >> damage) || radius <= 0 || damage <= 0) {
        throw std::runtime_error("Invalid AoEAttack");
      }

      return std::make_unique<AoEAttack>(radius, damage);
    }

    case 1: {
      int range, damage;

      if (!(in >> range >> damage) || range <= 0 || damage <= 0) {
        throw std::runtime_error("Invalid RangeAttack");
      }

      return std::make_unique<RangeAttack>(range, damage);
    }

    case 2: {
      int healing;

      if (!(in >> healing) || healing <= 0) {
        throw std::runtime_error("Invalid Healing");
      }

      return std::make_unique<Healing>(healing);
    }

    case 3: {
      int radius, energy;

      if (!(in >> radius >> energy) || radius <= 0 || energy <= 0) {
        throw std::runtime_error("Invalid Teleportation");
      }

      return std::make_unique<Teleportation>(radius, energy);
    }

    default:
      throw std::runtime_error("Unknown ability ID");
  }
}

std::unique_ptr<Status> Deserializer::DeserializeStatus(std::istream& in) {
  std::string name;

  if (!(in >> name)) {
    throw std::runtime_error("Failed to read status name");
  }

  if (name == "Burning") {
    int turns, damage;

    if (!(in >> turns >> damage) || turns < 0 || damage <= 0) {
      throw std::runtime_error("Invalid BurningStatus");
    }

    return std::make_unique<BurningStatus>(turns, damage);
  }

  if (name == "Overload") {
    return std::make_unique<OverloadStatus>();
  }

  if (name == "Shield") {
    int amount;

    if (!(in >> amount) || amount < 0) {
      throw std::runtime_error("Invalid ShieldStatus");
    }

    return std::make_unique<ShieldStatus>(amount);
  }

  if (name == "Slow") {
    int turns;

    if (!(in >> turns) || turns < 0) {
      throw std::runtime_error("Invalid SlowStatus");
    }

    return std::make_unique<SlowStatus>(turns);
  }

  throw std::runtime_error("Unknown status name");
}