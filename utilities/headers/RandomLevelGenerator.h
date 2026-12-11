#ifndef RANDOM_LEVEL_GENERATOR_H
#define RANDOM_LEVEL_GENERATOR_H

#include <memory>
#include <random>

#include "Difficulty.h"
#include "Game.h"

class RandomLevelGenerator {
 public:
  RandomLevelGenerator();

  std::unique_ptr<Game> Generate(int level_number,
                                 Difficulty difficulty = Difficulty::kNormal);

 private:
  void GenerateTerrain(Map& map);

  void GenerateEnemies(Game& game, int enemy_count);

  void GenerateFactories(Game& game, int factory_count, int spawn_interval);

  std::mt19937 generator_;
};

#endif