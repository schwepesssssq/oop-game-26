#ifndef GAME_COMMAND_H
#define GAME_COMMAND_H

#include "Move.h"
#include "UpgradeChoice.h"

enum class CommandType {
  kNone,
  kMove,
  kUseAbility,
  kProcessUpgrade,
  kSave,
  kLoad,
  kExit,
  kSwitchVisualMode
};

struct GameCommand {
  CommandType type = CommandType::kNone;

  Direction direction = Direction::kUp;

  int ability_slot = -1;

  int target_x = -1;
  int target_y = -1;

  UpgradeChoice upgrade_choice = UpgradeChoice::kLearnAbility;
  int selection = -1;
};

#endif