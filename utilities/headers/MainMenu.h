#ifndef MAIN_MENU_H
#define MAIN_MENU_H

#include <optional>
#include <string>
#include <variant>

#include "Difficulty.h"
#include "FileLevelGenerator.h"
#include "GameSession.h"
#include "LogSettings.h"
#include "Logger.h"
#include "RandomLevelGenerator.h"
#include "SaveSystem.h"
#include "SingleFileLogWriter.h"
#include "StandardVisualStyle.h"
#include "Visual.h"

template <typename Style = StandardVisualStyle,
          typename LogWriter = SingleFileLogWriter>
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

  void PrintLoggingMenu() const;

  void ConfigureLogging();

  std::string GetGameModeName(GameMode mode) const;

  std::string GetDifficultyName(Difficulty difficulty) const;

  void RunSession(Session& session, std::string message = "");

  Session CreateSession(GameMode mode,
                        Difficulty difficulty = Difficulty::kNormal) const;

  Session LoadSession() const;

  Logger<LogWriter> logger_;

  SaveSystem save_system_;

  Visual<Style> visual_;

  const std::string save_filename_ = "save.txt";
};

#include "MainMenu.tpp"

#endif  // MAIN_MENU_H