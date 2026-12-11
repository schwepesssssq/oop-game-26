#ifndef MAIN_MENU_H
#define MAIN_MENU_H

#include <optional>
#include <string>
#include <variant>

#include "Difficulty.h"
#include "FileLevelGenerator.h"
#include "GameSession.h"
#include "RandomLevelGenerator.h"
#include "SaveSystem.h"

class MainMenu {
 public:
  void Run();

 private:
  using FixedSession = GameSession<FileLevelGenerator, 3>;
  using RandomSession = GameSession<RandomLevelGenerator, 5>;
  using InfiniteSession = GameSession<RandomLevelGenerator, 0>;

  using Session = std::variant<FixedSession, RandomSession, InfiniteSession>;
  void PrintDifficultyMenu() const;
  std::optional<Difficulty> ReadDifficulty() const;
  void PrintMenu() const;

  int ReadChoice() const;

  void RunSession(Session& session);

  Session CreateSession(GameMode mode,
                        Difficulty difficulty = Difficulty::kNormal) const;

  Session LoadSession() const;

  SaveSystem save_system_;

  const std::string save_filename_ = "save.txt";
};

#endif