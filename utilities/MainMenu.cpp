#include "MainMenu.h"

#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

#include "Controller.h"
#include "GameCommand.h"

void MainMenu::PrintMenu() const {
  std::cout << "\n========== ROBOT GAME ==========\n";
  std::cout << "1. Фиксированные уровни\n";
  std::cout << "2. Случайные уровни\n";
  std::cout << "3. Бесконечная игра\n";
  std::cout << "4. Загрузить игру\n";
  std::cout << "0. Выход\n";
  std::cout << "Выберите режим: ";
}

int MainMenu::ReadChoice() const {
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

MainMenu::Session MainMenu::CreateSession(GameMode mode,
                                          Difficulty difficulty) const {
  switch (mode) {
    case GameMode::kFixed:
      return Session{std::in_place_type<FixedSession>, difficulty};

    case GameMode::kRandom:
      return Session{std::in_place_type<RandomSession>, difficulty};

    case GameMode::kInfinite:
      return Session{std::in_place_type<InfiniteSession>, difficulty};

    default:
      throw std::invalid_argument("Invalid game mode");
  }
}

MainMenu::Session MainMenu::LoadSession() const {
  GameMode mode = save_system_.ReadMode(save_filename_);

  Session loaded_session = CreateSession(mode);

  std::visit(
      [this](auto& session) { save_system_.Load(session, save_filename_); },
      loaded_session);

  return loaded_session;
}

void MainMenu::RunSession(Session& session) {
  while (true) {
    CommandType result = std::visit(
        [](auto& current_session) {
          std::cout << "\n========== LEVEL "
                    << current_session.GetCurrentLevel();

          if (!current_session.IsInfinite()) {
            std::cout << "/" << current_session.GetLevelCount();
          }

          std::cout << " ==========\n";

          std::cout << "Difficulty: ";

          switch (current_session.GetDifficulty()) {
            case Difficulty::kEasy:
              std::cout << "Easy";
              break;

            case Difficulty::kNormal:
              std::cout << "Normal";
              break;

            case Difficulty::kHard:
              std::cout << "Hard";
              break;
          }

          std::cout << '\n';

          Controller controller(current_session.GetGame());

          return controller.Run();
        },
        session);

    if (result == CommandType::kExit) {
      return;
    }

    if (result == CommandType::kSave) {
      try {
        std::visit(
            [this](const auto& current_session) {
              save_system_.Save(current_session, save_filename_);
            },
            session);

        std::cout << "Игра успешно сохранена!\n";

      } catch (const std::exception& error) {
        std::cerr << "Ошибка сохранения: " << error.what() << '\n';
      }

      continue;
    }

    if (result == CommandType::kLoad) {
      try {
        Session loaded_session = LoadSession();

        session = std::move(loaded_session);

        std::cout << "Игра успешно загружена!\n";

      } catch (const std::exception& error) {
        std::cerr << "Ошибка загрузки: " << error.what() << '\n';
      }

      continue;
    }

    bool next_level = std::visit(
        [](auto& current_session) {
          if (current_session.IsLost()) {
            std::cout << "Вы проиграли!\n";
            return false;
          }

          if (current_session.IsCompleted()) {
            std::cout << "Все уровни пройдены!\n";
            return false;
          }

          return current_session.AdvanceLevel();
        },
        session);

    if (!next_level) {
      return;
    }
  }
}

void MainMenu::Run() {
  while (true) {
    PrintMenu();

    int choice = ReadChoice();

    if (choice == 0) {
      return;
    }

    try {
      if (choice == 4) {
        Session session = LoadSession();

        std::cout << "Игра успешно загружена!\n";

        RunSession(session);

        continue;
      }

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
          continue;
      }

      auto difficulty = ReadDifficulty();

      if (!difficulty.has_value()) {
        continue;
      }

      Session session = CreateSession(mode, difficulty.value());

      std::visit([](auto& current_session) { current_session.StartNewGame(); },
                 session);

      RunSession(session);

    } catch (const std::exception& error) {
      std::cerr << "Ошибка: " << error.what() << '\n';
    }
  }
}

void MainMenu::PrintDifficultyMenu() const {
  std::cout << "\n========== DIFFICULTY ==========\n";
  std::cout << "1. Easy\n";
  std::cout << "2. Normal\n";
  std::cout << "3. Hard\n";
  std::cout << "0. Back\n";
  std::cout << "\nYour choice: ";
}
std::optional<Difficulty> MainMenu::ReadDifficulty() const {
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
    }
  }
}