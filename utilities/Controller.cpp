#include "Controller.h"

#include "../abilities/Ability.h"
#include "Game.h"

Controller::Controller(Game& game) : game_(game) {
  if (!input_system_.LoadConfig("controls.cfg")) {
    message_ =
        "Invalid or missing controls.cfg. "
        "Default controls will be used.";
  }
}

CommandType Controller::Run() {
  while (game_.GetState() == GameState::kInProgress) {
    visual_.Render(game_, input_system_, message_);

    message_.clear();

    CommandType result = ProcessInput();

    if (result != CommandType::kNone) {
      return result;
    }
  }

  visual_.Render(game_, input_system_, message_);
  visual_.RenderGameResult(game_);

  return CommandType::kNone;
}

CommandType Controller::ProcessInput() {
  GameCommand command = input_system_.ReadCommand();

  switch (command.type) {
    case CommandType::kMove:
      if (!game_.PlayerMove(command.direction)) {
        message_ = "Move was not performed (blocked or slowed).";
      }
      break;

    case CommandType::kUseAbility: {
      AbilityTarget target;
      target.x = command.target_x;
      target.y = command.target_y;

      if (!game_.PlayerUseAbility(command.ability_slot, target)) {
        message_ = "Couldn't use ability.";
      }
      break;
    }

    case CommandType::kProcessUpgrade:
      if (!game_.PlayerProcessUpgrade(command.upgrade_choice,
                                      command.selection)) {
        message_ = "Couldn't process upgrade.";
      }
      break;

    case CommandType::kSave:
      return CommandType::kSave;

    case CommandType::kLoad:
      return CommandType::kLoad;

    case CommandType::kExit:
      return CommandType::kExit;

    case CommandType::kNone:
      message_ = "Invalid command.";
      break;
  }

  return CommandType::kNone;
}