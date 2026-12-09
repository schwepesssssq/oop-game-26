#include "Healing.h"

#include "../statuses/ShieldStatus.h"

Healing::Healing(int healing_points) : healing_(healing_points) {}

bool Healing::UseAbility(Robot& user, Map& map) {
  // 1. Проверки
  if (user.GetHealth() <= 0) return false;

  if (user.GetEnergy() < energy_cost_) {
    std::cout << "Недостаточно энергии для лечения!\n";
    return false;
  }

  if (user.GetHealth() >= user.GetMaxHealth()) {
    std::cout << "Здоровье уже максимальное! Лечение переходит в щит.\n";
  }

  int current_health = user.GetHealth();
  int max_health = user.GetMaxHealth();

  user.Heal(healing_);

  int healed_actual = user.GetHealth() - current_health;
  int overflow = healing_ - healed_actual;

  if (overflow > 0) {
    user.AddStatus(std::make_unique<ShieldStatus>(overflow));
    std::cout << "Получен щит на " << overflow << " единиц!\n";
  }

  user.ConsumeEnergy(energy_cost_);

  std::cout << "Робот вылечен на " << healed_actual << " HP.\n";
  return true;
}

void Healing::UpgradeAbility() { healing_ += healing_increase_bonus_; }