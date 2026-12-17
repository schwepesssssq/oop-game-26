#include "ILogger.h"
#include "EventDispatcher.h"
#include "Serializer.h"
#include "Deserializer.h"
#include "RobotFactory.h"

#include <stdexcept>
#include <random>
#include <string>
#include <vector>

#include "Game.h"
#include "ILogger.h"

RobotFactory::RobotFactory(int x, int y, int spawn_interval, int ability_id)
    : top_left_x_(x),
      top_left_y_(y),
      spawn_interval_((spawn_interval > 0) ? spawn_interval : 3),
      move_count_(0), ability_id_(ability_id) {
  if (ability_id != -1 && ability_id != 2 && ability_id != 3)
    throw std::invalid_argument("Invalid factory ability");
}

bool RobotFactory::UpdateAndTrySpawn(Game& game) {
  ++move_count_;

  if (move_count_ < spawn_interval_) {
    return false;
  }

  move_count_ = 0;

  const Map& map = game.GetMap();
  const ILogger* logger = game.GetLogger();

  std::string factory_name = "Factory at (" + std::to_string(top_left_x_) +
                             ", " + std::to_string(top_left_y_) + ")";

  std::vector<std::pair<int, int>> free_cells;

  for (int x = top_left_x_ - 1; x <= top_left_x_ + 2; ++x) {
    for (int y = top_left_y_ - 1; y <= top_left_y_ + 2; ++y) {
      if (x >= top_left_x_ && x <= top_left_x_ + 1 && y >= top_left_y_ &&
          y <= top_left_y_ + 1) {
        continue;
      }

      if (map.IsCellWalkable(x, y)) {
        free_cells.emplace_back(x, y);
      }
    }
  }

  if (free_cells.empty()) {
    if (logger) {
      EventDispatcher::Publish(logger, GameEvent::RobotFactoryCannotSpawnNoFreeCells39 , factory_name);
    }

    return false;
  }

  auto [spawn_x, spawn_y] = free_cells.front();

  int ability_id = ability_id_;
  if (ability_id == -1) {
    static thread_local std::mt19937 generator(std::random_device{}());
    ability_id = std::uniform_int_distribution<int>(2, 3)(generator);
  }
  bool success = game.AddEnemyRobot(spawn_x, spawn_y, ability_id);

  if (logger) {
    std::string position =
        "(" + std::to_string(spawn_x) + ", " + std::to_string(spawn_y) + ")";

    if (success) {
      EventDispatcher::Publish(logger, GameEvent::RobotFactorySpawnedEnemyAt38 , factory_name, position);
    } else {
      EventDispatcher::Publish(logger, GameEvent::RobotFactoryFailedToSpawnEnemyAt37 , factory_name, position);
    }
  }

  return success;
}

int RobotFactory::GetPosX() const { return top_left_x_; }
int RobotFactory::GetPosY() const { return top_left_y_; }
int RobotFactory::GetMoveCount() const { return move_count_; }
int RobotFactory::GetSpawnInterval() const { return spawn_interval_; }


void RobotFactory::Serialize(std::ostream& out) const { Serializer::Serialize(out, *this); }

std::unique_ptr<RobotFactory> RobotFactory::Deserialize(std::istream& in) { return Deserializer::DeserializeRobotFactory(in); }
