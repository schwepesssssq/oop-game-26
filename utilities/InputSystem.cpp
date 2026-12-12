#include "headers/InputSystem.h"

#include <cctype>
#include <iostream>
#include <sstream>

GameCommand InputSystem::ReadCommand() {
  std::string input;

  if (!std::getline(std::cin >> std::ws, input)) {
    GameCommand command;
    command.type = CommandType::kExit;
    return command;
  }

  std::istringstream stream(input);

  std::string key;
  stream >> key;

  GameCommand command = ParseInput(key);

  if (command.type == CommandType::kUseAbility) {
    stream >> std::ws;

    if (!stream.eof()) {
      if (!(stream >> command.target_x >> command.target_y)) {
        return GameCommand{};
      }
    }
  }

  stream >> std::ws;

  if (!stream.eof()) {
    return GameCommand{};
  }

  return command;
}

bool InputSystem::LoadConfig(const std::string& filename) {
  return config_.Load(filename);
}

GameCommand InputSystem::ParseInput(const std::string& input) {
  GameCommand command;

  if (input.empty()) {
    return command;
  }

  char key = std::tolower(static_cast<unsigned char>(input[0]));

  if (input.length() == 1) {
    for (int i = 0; i < 4; ++i) {
      std::string action = "ability_" + std::to_string(i + 1);

      if (key == config_.GetKey(action)) {
        command.type = CommandType::kUseAbility;
        command.ability_slot = i;
        return command;
      }
    }

    if (key == config_.GetKey("move_up")) {
      command.type = CommandType::kMove;
      command.direction = Direction::kUp;

    } else if (key == config_.GetKey("move_down")) {
      command.type = CommandType::kMove;
      command.direction = Direction::kDown;

    } else if (key == config_.GetKey("move_left")) {
      command.type = CommandType::kMove;
      command.direction = Direction::kLeft;

    } else if (key == config_.GetKey("move_right")) {
      command.type = CommandType::kMove;
      command.direction = Direction::kRight;

    } else if (key == config_.GetKey("save")) {
      command.type = CommandType::kSave;

    } else if (key == config_.GetKey("load")) {
      command.type = CommandType::kLoad;

    } else if (key == config_.GetKey("exit")) {
      command.type = CommandType::kExit;

    } else if (key == config_.GetKey("switch_visual_mode")) {
      command.type = CommandType::kSwitchVisualMode;
    }

    return command;
  }

  if (input.length() == 2 &&
      std::isdigit(static_cast<unsigned char>(input[1]))) {
    int selection = input[1] - '0';

    if (key == config_.GetKey("learn_ability") && selection >= 0 &&
        selection <= 3) {
      command.type = CommandType::kProcessUpgrade;
      command.upgrade_choice = UpgradeChoice::kLearnAbility;
      command.selection = selection;

    } else if (key == config_.GetKey("upgrade_ability") && selection >= 1 &&
               selection <= 4) {
      command.type = CommandType::kProcessUpgrade;
      command.upgrade_choice = UpgradeChoice::kUpgradeAbility;
      command.selection = selection - 1;
    }
  }

  return command;
}

char InputSystem::GetKey(const std::string& action) const {
  return config_.GetKey(action);
}