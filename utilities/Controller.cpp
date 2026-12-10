#include "Controller.h"

#include <cctype>
#include <iostream>
#include <string>

#include "../abilities/Ability.h"
#include "Game.h"
#include "GameCommand.h"
#include "InputSystem.h"
#include "Move.h"
#include "Visual.h"

Controller::Controller(Game& game) : game_(game) {
  if (!input_system_.LoadConfig("controls.cfg")) {
    std::cout << "Invalid or missing controls.cfg.\n";
    std::cout << "Default controls will be used.\n";
  }
}

void Controller::Run() {
  PrintControls();

  while (game_.GetState() == GameState::kInProgress) {
    int pending_upgrades = game_.GetPlayerPendingUpgrades();

    if (pending_upgrades > 0) {
      char learn_key = input_system_.GetKey("learn_ability");
      char upgrade_key = input_system_.GetKey("upgrade_ability");

      std::cout << "\nAvailable upgrades: " << pending_upgrades << '\n';

      std::cout << "Learn ability: " << learn_key << "0-" << learn_key << "3\n";

      std::cout << "Upgrade ability: " << upgrade_key << "1-" << upgrade_key
                << "4\n";
    }

    Visual::Render(game_);

    if (!ProcessInput()) {
      std::cout << "Game exited by user.\n";
      return;
    }
  }

  Visual::Render(game_);
  if (game_.GetState() == GameState::kPlayerWon) {
    std::cout << "\nYou win!\n";
  } else if (game_.GetState() == GameState::kPlayerLost) {
    std::cout << "\nYou lose!\n";
  }
}

bool Controller::ProcessInput() {
  GameCommand command = input_system_.ReadCommand();

  switch (command.type) {
    case CommandType::kMove:
      if (!game_.PlayerMove(command.direction)) {
        std::cout << "Move was not performed (blocked or slowed).\n";
      }
      break;

    case CommandType::kUseAbility: {
      AbilityTarget target;
      target.x = command.target_x;
      target.y = command.target_y;

      if (!game_.PlayerUseAbility(command.ability_slot, target)) {
        std::cout << "Couldn't use ability.\n";
      }
      break;
    }

    case CommandType::kProcessUpgrade:
      if (!game_.PlayerProcessUpgrade(command.upgrade_choice,
                                      command.selection)) {
        std::cout << "Couldn't process upgrade.\n";
      }
      break;

    case CommandType::kExit:
      return false;

    case CommandType::kNone:
    default:
      break;
  }

  return true;
}

void Controller::PrintControls() const {
  std::cout << "\nControls:\n";

  std::cout << "Move up: " << input_system_.GetKey("move_up") << '\n';

  std::cout << "Move down: " << input_system_.GetKey("move_down") << '\n';

  std::cout << "Move left: " << input_system_.GetKey("move_left") << '\n';

  std::cout << "Move right: " << input_system_.GetKey("move_right") << '\n';

  for (int i = 1; i <= 4; ++i) {
    std::cout << "Ability " << i << ": "
              << input_system_.GetKey("ability_" + std::to_string(i)) << '\n';
  }

  std::cout << "Exit: " << input_system_.GetKey("exit") << '\n';

  std::cout << '\n';
}