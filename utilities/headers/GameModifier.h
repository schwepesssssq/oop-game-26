#ifndef GAME_MODIFIER_H
#define GAME_MODIFIER_H

enum class GameModifier {
  kSingleAbilityPerTurn = 0,
  kRandomStatusPerTurn = 1,
  kKeepStatusesBetweenLevels = 2,
  kDisableAbilityUpgrade = 3
};

#endif