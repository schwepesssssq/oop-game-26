#ifndef FILE_LEVEL_GENERATOR_H
#define FILE_LEVEL_GENERATOR_H

#include <memory>
#include <string>
#include <vector>

#include "Difficulty.h"
#include "Game.h"

class FileLevelGenerator {
 public:
  explicit FileLevelGenerator(const std::string& directory = "levels");

  std::unique_ptr<Game> Generate(int level_number,
                                 Difficulty difficulty = Difficulty::kNormal);

 private:
  std::vector<std::string> ReadLayout(int level_number) const;
  void GenerateEntities(Game& game,
                        const std::vector<std::string>& layout) const;

  void GenerateTerrain(Map& map, const std::vector<std::string>& layout) const;

  std::string directory_;
};

#endif