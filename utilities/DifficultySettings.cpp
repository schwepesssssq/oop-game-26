#include "DifficultySettings.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

DifficultySettings::DifficultySettings(Difficulty difficulty)
    : difficulty_(difficulty) {
  switch (difficulty_) {
    case Difficulty::kEasy:
      enemy_health_multiplier_ = 0.75;
      enemy_attack_multiplier_ = 0.75;
      factory_interval_multiplier_ = 1.5;
      energy_regen_ = 10;
      modifier_count_ = 0;
      break;

    case Difficulty::kNormal:
      break;

    case Difficulty::kHard:
      enemy_health_multiplier_ = 1.5;
      enemy_attack_multiplier_ = 1.5;
      factory_interval_multiplier_ = 0.75;
      energy_regen_ = 3;
      modifier_count_ = 2;
      break;

    default:
      throw std::invalid_argument("Invalid difficulty");
  }
}

Difficulty DifficultySettings::GetDifficulty() const { return difficulty_; }

int DifficultySettings::ModifyEnemyHealth(int health) const {
  return std::max(
      1, static_cast<int>(std::round(health * enemy_health_multiplier_)));
}

int DifficultySettings::ModifyEnemyAttack(int attack) const {
  return std::max(
      1, static_cast<int>(std::round(attack * enemy_attack_multiplier_)));
}

int DifficultySettings::ModifyFactoryInterval(int interval) const {
  return std::max(
      1, static_cast<int>(std::round(interval * factory_interval_multiplier_)));
}

int DifficultySettings::GetEnergyRegen() const { return energy_regen_; }

int DifficultySettings::GetModifierCount() const { return modifier_count_; }