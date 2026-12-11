#include "Map.h"

#include <algorithm>
#include <cstdlib>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>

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
      bool visible =
          std::abs(static_cast<long long>(x) - center_x) <= vision_radius &&
          std::abs(static_cast<long long>(y) - center_y) <= vision_radius;

      grid_[y][x].SetVisible(visible);
    }
  }
}

Map::Map(Map&& other) noexcept = default;

Map& Map::operator=(Map&& other) noexcept = default;

void Map::Serialize(std::ostream& out) const {
  out << "MAP\n";

  out << width_ << ' ' << height_ << '\n';

  out << "CELLS\n";

  for (int y = 0; y < height_; ++y) {
    for (int x = 0; x < width_; ++x) {
      grid_[y][x].Serialize(out);
    }
  }

  out << "ROBOTS\n";
  out << robots_.size() << '\n';

  for (const auto& robot : robots_) {
    robot->Serialize(out);
  }

  out << "FACTORIES\n";
  out << factories_.size() << '\n';

  for (const auto& factory : factories_) {
    factory->Serialize(out);
  }

  out << "END_MAP\n";
}

Map Map::Deserialize(std::istream& in) {
  std::string marker;

  if (!(in >> marker) || marker != "MAP") {
    throw std::runtime_error("Expected MAP");
  }

  int width, height;

  if (!(in >> width >> height)) {
    throw std::runtime_error("Failed to read map size");
  }

  if (width < kMinSize || width > kMaxSize || height < kMinSize ||
      height > kMaxSize) {
    throw std::runtime_error("Invalid map size");
  }

  Map map(width, height);

  // Загрузка клеток

  if (!(in >> marker) || marker != "CELLS") {
    throw std::runtime_error("Expected CELLS");
  }

  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      map.grid_[y][x] = Cell::Deserialize(in);
    }
  }

  // Загрузка роботов

  if (!(in >> marker) || marker != "ROBOTS") {
    throw std::runtime_error("Expected ROBOTS");
  }

  int robot_count;

  if (!(in >> robot_count) || robot_count < 0) {
    throw std::runtime_error("Invalid robot count");
  }

  for (int i = 0; i < robot_count; ++i) {
    auto robot = Robot::Deserialize(in);

    map.AddRobot(std::move(robot));
  }

  // Загрузка фабрик

  if (!(in >> marker) || marker != "FACTORIES") {
    throw std::runtime_error("Expected FACTORIES");
  }

  int factory_count;

  if (!(in >> factory_count) || factory_count < 0 ||
      factory_count > (width * height) / 4) {
    throw std::runtime_error("Invalid factory count");
  }

  for (int i = 0; i < factory_count; ++i) {
    auto factory = RobotFactory::Deserialize(in);

    map.AddFactory(std::move(factory));
  }

  if (!(in >> marker) || marker != "END_MAP") {
    throw std::runtime_error("Expected END_MAP");
  }

  map.ValidateLoadedMap();

  return map;
}

void Map::ValidateLoadedMap() const {
  std::vector<std::vector<bool>> occupied(height_,
                                          std::vector<bool>(width_, false));

  std::vector<std::vector<bool>> factory_cells(
      height_, std::vector<bool>(width_, false));

  int player_count = 0;

  // Проверка роботов
  for (const auto& robot : robots_) {
    int x = robot->GetPosX();
    int y = robot->GetPosY();

    if (!IsValidPosition(x, y)) {
      throw std::runtime_error("Robot outside map");
    }

    if (robot->GetTeam() == Team::kPlayer) {
      ++player_count;
    }

    if (grid_[y][x].GetCellType() != CellType::kFree) {
      throw std::runtime_error("Robot on invalid cell");
    }

    if (robot->GetHealth() > 0) {
      if (occupied[y][x]) {
        throw std::runtime_error("Overlapping robots");
      }

      occupied[y][x] = true;
    }
  }

  if (player_count != 1) {
    throw std::runtime_error("Invalid player count");
  }

  // Проверка фабрик
  for (const auto& factory : factories_) {
    int x = factory->GetPosX();
    int y = factory->GetPosY();

    if (x < 0 || y < 0 || x >= width_ - 1 || y >= height_ - 1) {
      throw std::runtime_error("Factory outside map");
    }

    for (int dy = 0; dy < 2; ++dy) {
      for (int dx = 0; dx < 2; ++dx) {
        int cell_x = x + dx;
        int cell_y = y + dy;

        if (factory_cells[cell_y][cell_x]) {
          throw std::runtime_error("Overlapping factories");
        }

        if (grid_[cell_y][cell_x].GetCellType() != CellType::kFactory) {
          throw std::runtime_error("Invalid factory terrain");
        }

        factory_cells[cell_y][cell_x] = true;
      }
    }
  }

  // Проверка клеток без соответствующих фабрик
  for (int y = 0; y < height_; ++y) {
    for (int x = 0; x < width_; ++x) {
      if (grid_[y][x].GetCellType() == CellType::kFactory &&
          !factory_cells[y][x]) {
        throw std::runtime_error("Factory cell without factory");
      }
    }
  }
}

bool Map::SwapRobot(Robot* robot,
                    std::unique_ptr<Robot>& replacement) noexcept {
  if (!robot || !replacement) {
    return false;
  }

  for (auto& item : robots_) {
    if (item.get() == robot) {
      item.swap(replacement);
      return true;
    }
  }

  return false;
}

bool Map::SwapRobot(Robot* robot, Map& other_map, Robot* other_robot) noexcept {
  if (!robot || !other_robot || this == &other_map) {
    return false;
  }

  for (auto& item : robots_) {
    if (item.get() != robot) {
      continue;
    }

    for (auto& other_item : other_map.robots_) {
      if (other_item.get() == other_robot) {
        item.swap(other_item);
        return true;
      }
    }

    return false;
  }

  return false;
}