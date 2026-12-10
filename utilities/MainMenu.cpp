#include "MainMenu.h"

#include <exception>
#include <iostream>
#include <sstream>
#include <string>

#include "Controller.h"
#include "FileLevelGenerator.h"
#include "RandomLevelGenerator.h"

void MainMenu::PrintMenu() const {
  std::cout << "\n========== ROBOT GAME ==========\n";
  std::cout << "1. Фиксированные уровни\n";
  std::cout << "2. Случайные уровни\n";
  std::cout << "3. Бесконечная игра\n";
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

template <typename Generator, int LevelCount>
void MainMenu::RunSession() {
  GameSession<Generator, LevelCount> session;

  session.StartNewGame();

  while (true) {
    std::cout << "\n========== LEVEL " << session.GetCurrentLevel();

    if (!session.IsInfinite()) {
      std::cout << "/" << session.GetLevelCount();
    }

    std::cout << " ==========\n";

    {
      Controller controller(session.GetGame());
      controller.Run();
    }

    if (session.IsLost()) {
      std::cout << "Вы проиграли!\n";
      return;
    }

    if (session.IsCompleted()) {
      std::cout << "Все уровни пройдены!\n";
      return;
    }

    if (!session.AdvanceLevel()) {
      return;
    }
  }
}

void MainMenu::Run() {
  while (true) {
    PrintMenu();

    int choice = ReadChoice();

    try {
      switch (choice) {
        case 1:
          RunSession<FileLevelGenerator, 3>();
          break;

        case 2:
          RunSession<RandomLevelGenerator, 5>();
          break;

        case 3:
          RunSession<RandomLevelGenerator, 0>();
          break;

        case 0:
          return;

        default:
          std::cout << "Некорректный выбор!\n";
          break;
      }
    } catch (const std::exception& error) {
      std::cerr << "Ошибка: " << error.what() << '\n';
    }
  }
}