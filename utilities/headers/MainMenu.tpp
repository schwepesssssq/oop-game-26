#ifndef MAIN_MENU_TPP
#define MAIN_MENU_TPP

#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include "ConfigurableVisualStyle.h"
#include "Controller.h"
#include "GameCommand.h"
#include "MainMenu.h"

template <typename Style, typename LogWriter>
void MainMenu<Style, LogWriter>::PrintMenu() const {
  std::cout << "\n========== ROBOT GAME ==========\n";
  std::cout << "1. Фиксированные уровни\n";
  std::cout << "2. Случайные уровни\n";
  std::cout << "3. Бесконечная игра\n";
  std::cout << "4. Загрузить игру\n";
  std::cout << "5. Настройки логирования\n";
  std::cout << "0. Выход\n";
  std::cout << "Выберите режим: ";
}

template <typename Style, typename LogWriter>
int MainMenu<Style, LogWriter>::ReadChoice() const {
  std::string input;

  if (!std::getline(std::cin, input)) {
    return 0;
  }

  std::istringstream stream(input);

  int choice;
  char extra;

  if (!(stream >> choice) || (stream >> extra)) {
    return -1;
  }

  return choice;
}

template <typename Style, typename LogWriter>
void MainMenu<Style, LogWriter>::PrintLoggingMenu() const {
  std::cout << "\n========== LOGGING SETTINGS ==========\n";

  std::cout << "1. Program Info: "
            << (logger_.IsEnabled(LogLevel::kProgramInfo) ? "ON" : "OFF")
            << '\n';

  std::cout << "2. Game Info: "
            << (logger_.IsEnabled(LogLevel::kGameInfo) ? "ON" : "OFF") << '\n';

  std::cout << "3. Program Error: "
            << (logger_.IsEnabled(LogLevel::kProgramError) ? "ON" : "OFF")
            << '\n';

  std::cout << "4. Game Error: "
            << (logger_.IsEnabled(LogLevel::kGameError) ? "ON" : "OFF") << '\n';

  std::cout << "5. Enable all\n";
  std::cout << "6. Disable all\n";
  std::cout << "0. Back\n";

  std::cout << "\nYour choice: ";
}

template <typename Style, typename LogWriter>
void MainMenu<Style, LogWriter>::ConfigureLogging() {
  while (true) {
    PrintLoggingMenu();

    int choice = ReadChoice();

    if (choice == 0) {
      return;
    }

    LogSettings settings = logger_.GetSettings();

    if (choice == 5) {
      settings.EnableAll();

    } else if (choice == 6) {
      settings.DisableAll();

    } else {
      LogLevel level;

      switch (choice) {
        case 1:
          level = LogLevel::kProgramInfo;
          break;

        case 2:
          level = LogLevel::kGameInfo;
          break;

        case 3:
          level = LogLevel::kProgramError;
          break;

        case 4:
          level = LogLevel::kGameError;
          break;

        default:
          std::cout << "Invalid logging choice\n";

          logger_.Log(LogLevel::kProgramError,
                      "Invalid logging choice: " + std::to_string(choice));

          continue;
      }

      if (settings.IsEnabled(level)) {
        settings.Disable(level);
      } else {
        settings.Enable(level);
      }
    }

    logger_.SetSettings(settings);

    logger_.Log(LogLevel::kProgramInfo, "Logging settings updated");
  }
}

template <typename Style, typename LogWriter>
std::string MainMenu<Style, LogWriter>::GetGameModeName(GameMode mode) const {
  switch (mode) {
    case GameMode::kFixed:
      return "Fixed";

    case GameMode::kRandom:
      return "Random";

    case GameMode::kInfinite:
      return "Infinite";

    default:
      return "Unknown";
  }
}

template <typename Style, typename LogWriter>
std::string MainMenu<Style, LogWriter>::GetDifficultyName(
    Difficulty difficulty) const {
  switch (difficulty) {
    case Difficulty::kEasy:
      return "Easy";

    case Difficulty::kNormal:
      return "Normal";

    case Difficulty::kHard:
      return "Hard";

    default:
      return "Unknown";
  }
}

template <typename Style, typename LogWriter>
typename MainMenu<Style, LogWriter>::Session
MainMenu<Style, LogWriter>::CreateSession(GameMode mode,
                                          Difficulty difficulty) const {
  switch (mode) {
    case GameMode::kFixed: {
      Session session{std::in_place_type<FixedSession>, difficulty};

      std::get<FixedSession>(session).SetLogger(&logger_);

      return session;
    }

    case GameMode::kRandom: {
      Session session{std::in_place_type<RandomSession>, difficulty};

      std::get<RandomSession>(session).SetLogger(&logger_);

      return session;
    }

    case GameMode::kInfinite: {
      Session session{std::in_place_type<InfiniteSession>, difficulty};

      std::get<InfiniteSession>(session).SetLogger(&logger_);

      return session;
    }

    default:
      throw std::invalid_argument("Invalid game mode");
  }
}

template <typename Style, typename LogWriter>
typename MainMenu<Style, LogWriter>::Session
MainMenu<Style, LogWriter>::LoadSession() const {
  logger_.Log(LogLevel::kProgramInfo, "Loading game from " + save_filename_);

  try {
    GameMode mode = save_system_.ReadMode(save_filename_);

    Session loaded_session = CreateSession(mode);

    std::visit(
        [this](auto& session) { save_system_.Load(session, save_filename_); },
        loaded_session);

    logger_.Log(LogLevel::kProgramInfo, "Game loaded successfully");

    return loaded_session;

  } catch (const std::exception& error) {
    logger_.Log(LogLevel::kProgramError,
                std::string("Failed to load game: ") + error.what());

    throw;
  }
}

template <typename Style, typename LogWriter>
void MainMenu<Style, LogWriter>::RunSession(Session& session,
                                            std::string message) {
  while (true) {
    CommandType result = std::visit(
        [this, &message](auto& current_session) {
          Controller<Style> controller(current_session.GetGame(), visual_,
                                       current_session.GetCurrentLevel(),
                                       current_session.GetLevelCount(),
                                       message);

          return controller.Run();
        },
        session);

    message.clear();

    if (result == CommandType::kExit) {
      logger_.Log(LogLevel::kProgramInfo, "Returning to main menu");

      return;
    }

    if (result == CommandType::kSave) {
      logger_.Log(LogLevel::kProgramInfo, "Saving game to " + save_filename_);

      try {
        std::visit(
            [this](const auto& current_session) {
              save_system_.Save(current_session, save_filename_);
            },
            session);

        message = "Игра успешно сохранена!";

        logger_.Log(LogLevel::kProgramInfo, "Game saved successfully");

      } catch (const std::exception& error) {
        message = std::string("Ошибка сохранения: ") + error.what();

        logger_.Log(LogLevel::kProgramError,
                    std::string("Failed to save game: ") + error.what());
      }

      continue;
    }

    if (result == CommandType::kLoad) {
      try {
        Session loaded_session = LoadSession();

        session = std::move(loaded_session);

        message = "Игра успешно загружена!";

      } catch (const std::exception& error) {
        message = std::string("Ошибка загрузки: ") + error.what();
      }

      continue;
    }

    bool next_level = std::visit(
        [this](auto& current_session) {
          if (current_session.IsLost()) {
            std::cout << "Вы проиграли!\n";

            logger_.Log(LogLevel::kGameInfo, "Player lost the game");

            return false;
          }

          if (current_session.IsCompleted()) {
            std::cout << "Все уровни пройдены!\n";

            logger_.Log(LogLevel::kGameInfo, "All levels completed");

            return false;
          }

          int previous_level = current_session.GetCurrentLevel();

          if (!current_session.AdvanceLevel()) {
            return false;
          }

          logger_.Log(LogLevel::kGameInfo,
                      "Level transition: " + std::to_string(previous_level) +
                          " -> " +
                          std::to_string(current_session.GetCurrentLevel()));

          return true;
        },
        session);

    if (!next_level) {
      logger_.Log(LogLevel::kProgramInfo, "Game session finished");

      return;
    }

    message = "Следующий уровень!";
  }
}

template <typename Style, typename LogWriter>
void MainMenu<Style, LogWriter>::Run() {
  if constexpr (std::is_same_v<Style, ConfigurableVisualStyle>) {
    if (!visual_.GetStyle().IsConfigLoaded()) {
      std::cerr << "Invalid or missing visual.cfg. "
                << "Default visual settings will be used.\n";
    }
  }

  while (true) {
    PrintMenu();

    int choice = ReadChoice();

    if (choice == 0) {
      logger_.Log(LogLevel::kProgramInfo, "Application closed");

      return;
    }

    if (choice == 5) {
      ConfigureLogging();
      continue;
    }

    if (choice == 4) {
      try {
        Session session = LoadSession();

        RunSession(session, "Игра успешно загружена!");

      } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
      }

      continue;
    }

    try {
      GameMode mode;

      switch (choice) {
        case 1:
          mode = GameMode::kFixed;
          break;

        case 2:
          mode = GameMode::kRandom;
          break;

        case 3:
          mode = GameMode::kInfinite;
          break;

        default:
          std::cout << "Некорректный выбор!\n";

          logger_.Log(LogLevel::kProgramError, "Invalid main menu choice");

          continue;
      }

      auto difficulty = ReadDifficulty();

      if (!difficulty.has_value()) {
        continue;
      }

      logger_.Log(LogLevel::kProgramInfo,
                  "Creating new game. Mode: " + GetGameModeName(mode) +
                      ", Difficulty: " + GetDifficultyName(difficulty.value()));

      Session session = CreateSession(mode, difficulty.value());

      std::visit([](auto& current_session) { current_session.StartNewGame(); },
                 session);

      logger_.Log(LogLevel::kProgramInfo, "New game started successfully");

      RunSession(session);

    } catch (const std::exception& error) {
      std::cerr << "Ошибка: " << error.what() << '\n';

      logger_.Log(LogLevel::kProgramError,
                  std::string("Game session error: ") + error.what());
    }
  }
}

template <typename Style, typename LogWriter>
void MainMenu<Style, LogWriter>::PrintDifficultyMenu() const {
  std::cout << "\n========== DIFFICULTY ==========\n";
  std::cout << "1. Easy\n";
  std::cout << "2. Normal\n";
  std::cout << "3. Hard\n";
  std::cout << "0. Back\n";
  std::cout << "\nYour choice: ";
}

template <typename Style, typename LogWriter>
std::optional<Difficulty> MainMenu<Style, LogWriter>::ReadDifficulty() const {
  while (true) {
    PrintDifficultyMenu();

    int choice = ReadChoice();

    switch (choice) {
      case 1:
        return Difficulty::kEasy;

      case 2:
        return Difficulty::kNormal;

      case 3:
        return Difficulty::kHard;

      case 0:
        return std::nullopt;

      default:
        std::cout << "Invalid difficulty choice\n";

        logger_.Log(LogLevel::kProgramError, "Invalid difficulty choice");
    }
  }
}

#endif  // MAIN_MENU_TPP