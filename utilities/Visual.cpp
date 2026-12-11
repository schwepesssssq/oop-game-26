#include "Visual.h"

#include <cstdlib>
#include <format>
#include <iostream>

#include "../abilities/Ability.h"
#include "Cell.h"
#include "Game.h"
#include "InputSystem.h"
#include "Map.h"
#include "Robot.h"

void Visual::Render(const Game& game, const InputSystem& input_system,
                    const std::string& message) const {
  std::system("clear");

  RenderPlayer(game);
  RenderMap(game);
  RenderControls(input_system);
  RenderUpgrades(game, input_system);

  if (!message.empty()) {
    std::cout << '\n' << message << '\n';
  }

  std::cout << "\nEnter command: ";
}

void Visual::RenderPlayer(const Game& game) const {
  const Robot* player = game.GetPlayer();

  if (!player) {
    return;
  }

  auto robots = game.GetMap().GetRobots();

  std::cout << std::format(
      "[Move: {}] Player [Rank: {} | Health: {}/{} | "
      "Energy: {}/{} | Exp: {}/{} | Speed: {} | Enemies: {}]\n\n",
      game.GetMoveCount(), player->GetRank(), player->GetHealth(),
      player->GetMaxHealth(), player->GetEnergy(), player->GetMaxEnergy(),
      player->GetCurrentExperience(), player->GetExperienceToRankUp(),
      player->GetSpeed(), robots.empty() ? 0 : robots.size() - 1);

  std::cout << "Inventory: ";

  const auto& inventory = player->GetInventory();

  if (inventory.GetInventorySize() == 0) {
    std::cout << "[Empty]";
  } else {
    for (int i = 0; i < inventory.GetInventorySize(); ++i) {
      const Ability* ability = inventory.GetAbility(i);

      if (ability) {
        std::cout << i + 1 << ": " << ability->GetName() << "  ";
      }
    }
  }

  std::cout << "\n\n";
}

void Visual::RenderMap(const Game& game) const {
  const Map& map = game.GetMap();
  const Robot* player = game.GetPlayer();
  auto robots = map.GetRobots();

  for (int y = 0; y < map.GetHeight(); ++y) {
    for (int x = 0; x < map.GetWidth(); ++x) {
      const Cell* cell = map.GetCell(x, y);

      if (cell->IsVisible()) {
        bool robot_found = false;

        for (const auto* robot : robots) {
          if (x == robot->GetPosX() && y == robot->GetPosY()) {
            if (robot == player) {
              std::cout << "\033[34mP\033[0m ";
            } else {
              std::cout << "\033[31mE\033[0m ";
            }

            robot_found = true;
            break;
          }
        }

        if (robot_found) {
          continue;
        }

        switch (cell->GetCellType()) {
          case CellType::kWall:
            std::cout << "\033[33m#\033[0m ";
            break;

          case CellType::kFactory:
            std::cout << "\033[35mF\033[0m ";
            break;

          case CellType::kFree:
            if (cell->GetMoveCost() == 1) {
              std::cout << "  ";
            } else {
              std::cout << "\033[90m,\033[0m ";
            }
            break;
        }

      } else if (cell->IsDiscovered()) {
        switch (cell->GetCellType()) {
          case CellType::kWall:
            std::cout << "\033[90m#\033[0m ";
            break;

          case CellType::kFactory:
            std::cout << "\033[90mF\033[0m ";
            break;

          default:
            std::cout << "\033[90m?\033[0m ";
            break;
        }

      } else {
        std::cout << "\033[90m?\033[0m ";
      }
    }

    std::cout << '\n';
  }
}

void Visual::RenderControls(const InputSystem& input_system) const {
  std::cout << "\nControls:\n";

  std::cout << "Movement: " << input_system.GetKey("move_up") << '/'
            << input_system.GetKey("move_left") << '/'
            << input_system.GetKey("move_down") << '/'
            << input_system.GetKey("move_right") << '\n';

  std::cout << "Abilities: ";

  for (int i = 1; i <= 4; ++i) {
    std::cout << input_system.GetKey("ability_" + std::to_string(i)) << ' ';
  }

  std::cout << '\n';

  std::cout << "Save: " << input_system.GetKey("save")
            << " | Load: " << input_system.GetKey("load")
            << " | Menu: " << input_system.GetKey("exit") << '\n';
}

void Visual::RenderUpgrades(const Game& game,
                            const InputSystem& input_system) const {
  int pending_upgrades = game.GetPlayerPendingUpgrades();

  if (pending_upgrades <= 0) {
    return;
  }

  char learn_key = input_system.GetKey("learn_ability");
  char upgrade_key = input_system.GetKey("upgrade_ability");

  std::cout << "\nAvailable upgrades: " << pending_upgrades << '\n';

  std::cout << "Learn ability: " << learn_key << "0-" << learn_key << "3\n";

  std::cout << "Upgrade ability: " << upgrade_key << "1-" << upgrade_key
            << "4\n";
}

void Visual::RenderGameResult(const Game& game) const {
  if (game.GetState() == GameState::kPlayerWon) {
    std::cout << "\nYou win!\n";
  } else if (game.GetState() == GameState::kPlayerLost) {
    std::cout << "\nYou lose!\n";
  }
}