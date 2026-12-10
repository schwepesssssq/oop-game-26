#include "Map.h"

#include <algorithm>
#include <random>

#include "Robot.h"
#include "RobotFactory.h"

Map::Map(int width, int height)
    : width_(std::clamp(width, kMinSize, kMaxSize)),
      height_(std::clamp(height, kMinSize, kMaxSize)) {
  InitMap();
}

Map::~Map() = default;

int Map::GetWidth() const { return width_; }
int Map::GetHeight() const { return height_; }

bool Map::IsValidPosition(int x, int y) const {
  return x >= 0 && x < width_ && y >= 0 && y < height_;
}

Cell* Map::GetCell(int x, int y) {
  if (!IsValidPosition(x, y)) return nullptr;
  return &grid_[y][x];
}

const Cell* Map::GetCell(int x, int y) const {
  if (!IsValidPosition(x, y)) return nullptr;
  return &grid_[y][x];
}

bool Map::IsCellWalkable(int x, int y) const {
  if (!IsValidPosition(x, y)) {
    return false;
  }

  const Cell& cell = grid_[y][x];

  for (const auto& robot : robots_) {
    if (robot->GetHealth() <= 0) {
      continue;
    }

    if (x == robot->GetPosX() && y == robot->GetPosY()) {
      return false;
    }
  }

  return cell.GetCellType() != CellType::kWall &&
         cell.GetCellType() != CellType::kFactory;
}

std::vector<Robot*> Map::GetRobots() const {
  std::vector<Robot*> result;

  result.reserve(robots_.size());

  for (const auto& robot : robots_) {
    result.push_back(robot.get());
  }

  return result;
}

void Map::AddRobot(std::unique_ptr<Robot> robot) {
  if (!robot) {
    return;
  }

  robots_.push_back(std::move(robot));
}

void Map::DeleteRobot(Robot* robot) {
  std::erase_if(robots_,
                [robot](const auto& item) { return item.get() == robot; });
}

std::unique_ptr<Robot> Map::ExtractRobot(Robot* robot) {
  for (auto it = robots_.begin(); it != robots_.end(); ++it) {
    if (it->get() == robot) {
      auto extracted_robot = std::move(*it);

      robots_.erase(it);

      return extracted_robot;
    }
  }

  return nullptr;
}

std::vector<RobotFactory*> Map::GetFactories() const {
  std::vector<RobotFactory*> result;

  result.reserve(factories_.size());

  for (const auto& factory : factories_) {
    result.push_back(factory.get());
  }

  return result;
}

void Map::AddFactory(std::unique_ptr<RobotFactory> factory) {
  if (!factory) {
    return;
  }

  factories_.push_back(std::move(factory));
}

void Map::DeleteFactory(RobotFactory* factory) {
  std::erase_if(factories_,
                [factory](const auto& item) { return item.get() == factory; });
}

void Map::InitMap() {
  grid_.resize(height_);

  for (int y = 0; y < height_; ++y) {
    grid_[y].reserve(width_);

    for (int x = 0; x < width_; ++x) {
      grid_[y].emplace_back(CellType::kFree, 1);
    }
  }
}

void Map::UpdateVisibility(int center_x, int center_y, int vision_radius) {
  for (int y = 0; y < height_; ++y) {
    for (int x = 0; x < width_; ++x) {
      grid_[y][x].SetVisible(false);
    }
  }

  for (int dy = -vision_radius; dy <= vision_radius; ++dy) {
    for (int dx = -vision_radius; dx <= vision_radius; ++dx) {
      int new_x = center_x + dx;
      int new_y = center_y + dy;
      if (IsValidPosition(new_x, new_y)) {
        grid_[new_y][new_x].SetVisible(true);
      }
    }
  }
}