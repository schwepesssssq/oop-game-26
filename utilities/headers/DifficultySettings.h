#ifndef DIFFICULTY_SETTINGS_H
#define DIFFICULTY_SETTINGS_H

#include "Difficulty.h"

class DifficultySettings {
 public:
  explicit DifficultySettings(Difficulty difficulty = Difficulty::kNormal);

  Difficulty GetDifficulty() const;

  int ModifyEnemyHealth(int health) const;
  int ModifyEnemyAttack(int attack) const;
  int ModifyFactoryInterval(int interval) const;

  int GetEnergyRegen() const;
  int GetModifierCount() const;

 private:
  Difficulty difficulty_;

  double enemy_health_multiplier_ = 1.0;
  double enemy_attack_multiplier_ = 1.0;
  double factory_interval_multiplier_ = 1.0;

  int energy_regen_ = 5;
  int modifier_count_ = 1;
};

#endif