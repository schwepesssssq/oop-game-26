#include "headers/RandomLevelGenerator.h"

#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../statuses/BurningStatus.h"
#include "../statuses/ShieldStatus.h"
#include "../statuses/SlowStatus.h"
#include "headers/MapValidator.h"

RandomLevelGenerator::RandomLevelGenerator()
    : generator_(std::random_device{}()) {}

std::unique_ptr<Game> RandomLevelGenerator::Generate(int level_number,
                                                     Difficulty difficulty) {
  constexpr int kMaxAttempts = 100;

  if (level_number < 1) {
    throw std::invalid_argument("Invalid level number");
  }

  int level_difficulty = std::min(level_number - 1, 11);

  int enemy_count = 3 + level_difficulty * 2;

  int factory_count = std::min(1 + level_difficulty / 2, 5);

  int spawn_interval = std::max(10 - level_difficulty, 3);

  MapValidator validator;

  for (int attempt = 0; attempt < kMaxAttempts; ++attempt) {
    auto game = std::make_unique<Game>(20, 20, difficulty);

    GenerateTerrain(game->GetMap());

    if (!game->AddPlayerRobot(0, 0)) {
      continue;
    }

    if (!game->AddAbilityToPlayer(0)) {
      throw std::runtime_error("Failed to add player ability");
    }

    try {
      GenerateFactories(*game, factory_count, spawn_interval);

      if (!validator.IsConnected(game->GetMap(), 0, 0)) {
        continue;
      }

      GenerateEnemies(*game, enemy_count);

      return game;

    } catch (const std::runtime_error&) {
      continue;
    }
  }

  throw std::runtime_error("Failed to generate a valid level");
}

void RandomLevelGenerator::GenerateTerrain(Map& map) {
  constexpr int kWallSpawnThreshold = 85;
  constexpr int kAlternativeFreeThreshold = 65;

  std::uniform_int_distribution<int> dist(1, 100);

  for (int y = 0; y < map.GetHeight(); ++y) {
    for (int x = 0; x < map.GetWidth(); ++x) {
      bool is_spawn_zone = (x < 2 && y < 2);

      if (is_spawn_zone) {
        continue;
      }

      Cell* cell = map.GetCell(x, y);

      int random_number = dist(generator_);

      if (random_number > kWallSpawnThreshold) {
        cell->SetCellType(CellType::kWall);
        continue;
      }

      if (random_number > kAlternativeFreeThreshold) {
        cell->SetMoveCost(2);
      }

      int trap_roll = dist(generator_);

      if (trap_roll > 95) {
        cell->AddTrapStatus(std::make_unique<SlowStatus>(1));

        cell->AddTrapStatus(std::make_unique<BurningStatus>(3, 5));

      } else if (trap_roll > 80) {
        std::uniform_int_distribution<int> trap_dist(0, 2);
        int type_roll = trap_dist(generator_);

        if (type_roll == 0) {
          cell->AddTrapStatus(std::make_unique<SlowStatus>(1));

        } else if (type_roll == 1) {
          cell->AddTrapStatus(std::make_unique<BurningStatus>(2, 5));

        } else {
          cell->AddTrapStatus(std::make_unique<ShieldStatus>(10));
        }
      }
    }
  }
}

void RandomLevelGenerator::GenerateEnemies(Game& game, int enemy_count) {
  constexpr int kMinSpawnDistance = 5;

  const Map& map = game.GetMap();

  const Robot* player = game.GetPlayer();

  std::vector<std::pair<int, int>> available_positions;

  for (int y = 0; y < map.GetHeight(); ++y) {
    for (int x = 0; x < map.GetWidth(); ++x) {
      if (!map.IsCellWalkable(x, y)) {
        continue;
      }

      int distance =
          std::abs(x - player->GetPosX()) + std::abs(y - player->GetPosY());

      if (distance < kMinSpawnDistance) {
        continue;
      }

      available_positions.emplace_back(x, y);
    }
  }

  if (enemy_count < 0 ||
      static_cast<std::size_t>(enemy_count) > available_positions.size()) {
    throw std::runtime_error("Not enough cells for enemies");
  }

  std::shuffle(available_positions.begin(), available_positions.end(),
               generator_);

  for (int i = 0; i < enemy_count; ++i) {
    const auto& [x, y] = available_positions[i];

    if (!game.AddEnemyRobot(x, y, std::uniform_int_distribution<int>(2, 3)(generator_))) {
      throw std::runtime_error("Failed to create enemy");
    }
  }
}

void RandomLevelGenerator::GenerateFactories(Game& game, int factory_count,
                                             int spawn_interval) {
  constexpr int kMinSpawnDistance = 5;
  constexpr int kFactorySize = 2;

  const Map& map = game.GetMap();
  const Robot* player = game.GetPlayer();

  std::vector<std::pair<int, int>> positions;

  for (int y = 0; y <= map.GetHeight() - kFactorySize; ++y) {
    for (int x = 0; x <= map.GetWidth() - kFactorySize; ++x) {
      int distance =
          std::abs(x - player->GetPosX()) + std::abs(y - player->GetPosY());

      if (distance < kMinSpawnDistance) {
        continue;
      }

      positions.emplace_back(x, y);
    }
  }

  std::shuffle(positions.begin(), positions.end(), generator_);

  int created_factories = 0;

  for (const auto& [x, y] : positions) {
    if (created_factories == factory_count) {
      break;
    }

    if (game.AddFactory(x, y, spawn_interval)) {
      ++created_factories;
    }
  }

  if (created_factories != factory_count) {
    throw std::runtime_error("Failed to place all factories");
  }
}
