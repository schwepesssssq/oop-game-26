#include "headers/FileLevelGenerator.h"

#include <fstream>
#include <stdexcept>

#include "../statuses/BurningStatus.h"
#include "../statuses/ShieldStatus.h"
#include "../statuses/SlowStatus.h"
#include "headers/MapValidator.h"

FileLevelGenerator::FileLevelGenerator(const std::string& directory)
    : directory_(directory) {}

std::vector<std::string> FileLevelGenerator::ReadLayout(
    int level_number) const {
  if (level_number < 1) {
    throw std::invalid_argument("Invalid level number");
  }

  std::string filename =
      directory_ + "/level_" + std::to_string(level_number) + ".txt";

  std::ifstream file(filename);

  if (!file.is_open()) {
    throw std::runtime_error("Cannot open level file: " + filename);
  }

  int width = 0;
  int height = 0;

  if (!(file >> width >> height)) {
    throw std::runtime_error("Invalid map dimensions");
  }

  if (width < Map::kMinSize || width > Map::kMaxSize ||
      height < Map::kMinSize || height > Map::kMaxSize) {
    throw std::runtime_error("Map size is out of range");
  }

  std::vector<std::string> layout;
  layout.reserve(height);

  int player_count = 0;
  int enemy_count = 0;

  for (int y = 0; y < height; ++y) {
    std::string row;

    if (!(file >> row)) {
      throw std::runtime_error("Not enough map rows");
    }

    if (row.size() != static_cast<std::size_t>(width)) {
      throw std::runtime_error("Invalid map row width");
    }

    for (char symbol : row) {
      switch (symbol) {
        case '.':
        case '#':
        case '~':
        case 'F':
        case 'S':
        case 'B':
        case 'H':
          break;

        case 'P':
          ++player_count;
          break;

        case 'E':
        case 'T':
          ++enemy_count;
          break;

        default:
          throw std::runtime_error("Unknown map symbol");
      }
    }

    layout.push_back(row);
  }

  std::string extra;

  if (file >> extra) {
    throw std::runtime_error("Unexpected data after map");
  }

  if (file.bad()) {
    throw std::runtime_error("Error reading level file");
  }

  if (player_count != 1) {
    throw std::runtime_error("Level must contain exactly one player");
  }

  if (enemy_count == 0) {
    throw std::runtime_error("Level must contain at least one enemy");
  }

  return layout;
}

void FileLevelGenerator::GenerateTerrain(
    Map& map, const std::vector<std::string>& layout) const {
  for (int y = 0; y < map.GetHeight(); ++y) {
    for (int x = 0; x < map.GetWidth(); ++x) {
      Cell* cell = map.GetCell(x, y);

      switch (layout[y][x]) {
        case '#':
          cell->SetCellType(CellType::kWall);
          break;

        case '~':
          cell->SetMoveCost(2);
          break;

        case 'S':
          cell->AddTrapStatus(std::make_unique<SlowStatus>(1));
          break;

        case 'B':
          cell->AddTrapStatus(std::make_unique<BurningStatus>(2, 5));
          break;

        case 'H':
          cell->AddTrapStatus(std::make_unique<ShieldStatus>(10));
          break;

        default:
          break;
      }
    }
  }
}

std::unique_ptr<Game> FileLevelGenerator::Generate(int level_number,
                                                   Difficulty difficulty) {
  auto layout = ReadLayout(level_number);

  int height = static_cast<int>(layout.size());
  int width = static_cast<int>(layout.front().size());

  auto game = std::make_unique<Game>(width, height, difficulty);

  GenerateTerrain(game->GetMap(), layout);

  GenerateEntities(*game, layout);

  const Robot* player = game->GetPlayer();

  MapValidator validator;

  if (!validator.IsConnected(game->GetMap(), player->GetPosX(),
                             player->GetPosY())) {
    throw std::runtime_error("Level map is not connected");
  }

  return game;
}

void FileLevelGenerator::GenerateEntities(
    Game& game, const std::vector<std::string>& layout) const {
  constexpr int kSpawnInterval = 10;

  const Map& map = game.GetMap();

  for (int y = 0; y < map.GetHeight(); ++y) {
    for (int x = 0; x < map.GetWidth(); ++x) {
      switch (layout[y][x]) {
        case 'P':
          if (!game.AddPlayerRobot(x, y)) {
            throw std::runtime_error("Failed to create player");
          }

          if (!game.AddAbilityToPlayer(0)) {
            throw std::runtime_error("Failed to add player ability");
          }
          break;

        case 'E':
          if (!game.AddEnemyRobot(x, y, 2)) {
            throw std::runtime_error("Failed to create enemy");
          }
          break;

        case 'F':
          if (!map.IsValidPosition(x + 1, y + 1)) {
            throw std::runtime_error("Factory is outside the map");
          }

          if (layout[y][x + 1] != '.' || layout[y + 1][x] != '.' ||
              layout[y + 1][x + 1] != '.') {
            throw std::runtime_error("Invalid factory placement");
          }

          if (!game.AddFactory(x, y, kSpawnInterval, 2)) {
            throw std::runtime_error("Failed to create factory");
          }
          break;

        default:
          break;
      }
    }
  }
}