#include <utility>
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

  stream >> std::ws;
  if (stream.eof()) return command;
  if (command.type != CommandType::kUseAbility) return {};
  if (!(stream >> command.target_x >> command.target_y)) return {};

  stream >> std::ws;

  if (!stream.eof()) {
    return GameCommand{};
  }

  return command;
}






GameCommand InputSystem::ParseInput(const std::string& input) {
  if (input.empty()) return {};
  char key = std::tolower(static_cast<unsigned char>(input[0]));
  GameCommand command;
  if (input.size() == 2) {
    if (!std::isdigit(static_cast<unsigned char>(input[1]))) return {};
    int selection = input[1] - '0';
    if (key == config_.GetKey("learn_ability") && selection <= 3) {
      command.type = CommandType::kProcessUpgrade;
      command.selection = selection;
      return command;
    }
    if (key == config_.GetKey("upgrade_ability") && selection >= 1 && selection <= 4) {
      command.type = CommandType::kProcessUpgrade;
      command.upgrade_choice = UpgradeChoice::kUpgradeAbility;
      command.selection = selection - 1;
      return command;
    }
    return {};
  }
  if (input.size() != 1) return {};
  for (int i = 0; i < 4; ++i) {
    if (key != config_.GetKey("ability_" + std::to_string(i + 1))) continue;
    command.type = CommandType::kUseAbility;
    command.ability_slot = i;
    return command;
  }
  const std::pair<const char*, Direction> directions[] = {{"move_up", Direction::kUp}, {"move_down", Direction::kDown}, {"move_left", Direction::kLeft}, {"move_right", Direction::kRight}};
  for (auto [action, direction] : directions) {
    if (key != config_.GetKey(action)) continue;
    command.type = CommandType::kMove;
    command.direction = direction;
    return command;
  }
  const std::pair<const char*, CommandType> actions[] = {{"save", CommandType::kSave}, {"load", CommandType::kLoad}, {"exit", CommandType::kExit}, {"switch_visual_mode", CommandType::kSwitchVisualMode}};
  for (auto [action, type] : actions) if (key == config_.GetKey(action)) return GameCommand{type};
  return {};
}
