#include "RobotFactory.h"

#include <stdexcept>
#include <string>
#include <vector>

#include "Game.h"
#include "ILogger.h"

RobotFactory::RobotFactory(int x, int y, int spawn_interval)
    : top_left_x_(x),
      top_left_y_(y),
      spawn_interval_((spawn_interval > 0) ? spawn_interval : 3),
      move_count_(0) {}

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
      logger->Log(LogLevel::kGameError,
                  factory_name + " cannot spawn: no free cells");
    }

    return false;
  }

  auto [spawn_x, spawn_y] = free_cells.front();

  bool success = game.AddEnemyRobot(spawn_x, spawn_y);

  if (logger) {
    std::string position =
        "(" + std::to_string(spawn_x) + ", " + std::to_string(spawn_y) + ")";

    if (success) {
      logger->Log(LogLevel::kGameInfo,
                  factory_name + " spawned Enemy at " + position);
    } else {
      logger->Log(LogLevel::kGameError,
                  factory_name + " failed to spawn Enemy at " + position);
    }
  }

  return success;
}

int RobotFactory::GetPosX() const { return top_left_x_; }
int RobotFactory::GetPosY() const { return top_left_y_; }
int RobotFactory::GetMoveCount() const { return move_count_; }
int RobotFactory::GetSpawnInterval() const { return spawn_interval_; }
void RobotFactory::Serialize(std::ostream& out) const {
  out << "FACTORY\n";

  out << top_left_x_ << ' ' << top_left_y_ << '\n';

  out << spawn_interval_ << ' ' << move_count_ << '\n';

  out << "END_FACTORY\n";
}
std::unique_ptr<RobotFactory> RobotFactory::Deserialize(std::istream& in) {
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

  if (!(in >> marker) || marker != "END_FACTORY") {
    throw std::runtime_error("Expected END_FACTORY");
  }

  auto factory = std::make_unique<RobotFactory>(x, y, spawn_interval);

  factory->move_count_ = move_count;

  return factory;
}