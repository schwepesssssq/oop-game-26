#include "../../abilities/Ability.h"
#include "Game.h"

template <typename Style>
Controller<Style>::Controller(Game& game, Visual<Style>& visual,
                              int current_level, int level_count,
                              const std::string& message)
    : game_(game),
      input_system_(input_config_),
      visual_(visual),
      message_(message),
      current_level_(current_level),
      level_count_(level_count) {
  if (!input_config_.Load("controls.cfg")) {
    if (!message_.empty()) {
      message_ += '\n';
    }

    message_ +=
        "Invalid or missing controls.cfg. "
        "Default controls will be used.";
  }
}

template <typename Style>
CommandType Controller<Style>::Run() {
  while (game_.GetState() == GameState::kInProgress) {
    visual_.Render(game_, input_config_, message_, current_level_,
                   level_count_);

    message_.clear();

    CommandType result = ProcessInput();

    if (result != CommandType::kNone) {
      return result;
    }
  }

  visual_.Render(game_, input_config_, message_, current_level_, level_count_);

  visual_.RenderGameResult(game_);

  return CommandType::kNone;
}

template <typename Style>
CommandType Controller<Style>::ProcessInput() {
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
        if (game_.HasModifier(GameModifier::kSingleAbilityPerTurn) &&
            game_.IsAbilityUsedThisTurn()) {
          message_ = "Only one ability per turn is allowed.";
        } else {
          message_ = "Couldn't use ability.";
        }
      }

      break;
    }

    case CommandType::kProcessUpgrade:
      if (!game_.PlayerProcessUpgrade(command.upgrade_choice,
                                      command.selection)) {
        if (game_.HasModifier(GameModifier::kDisableAbilityUpgrade) &&
            command.upgrade_choice == UpgradeChoice::kUpgradeAbility) {
          message_ = "Ability upgrades are disabled.";
        } else {
          message_ = "Couldn't process upgrade.";
        }
      }
      break;

    case CommandType::kSave:
      return CommandType::kSave;

    case CommandType::kLoad:
      return CommandType::kLoad;

    case CommandType::kExit:
      return CommandType::kExit;

    case CommandType::kSwitchVisualMode:
      visual_.SwitchMode();
      break;

    case CommandType::kNone:
      message_ = "Invalid command.";
      break;
  }

  return CommandType::kNone;
}