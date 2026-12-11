#include "Healing.h"

#include "../statuses/ShieldStatus.h"

Healing::Healing(int healing_points) : healing_(healing_points) {}

bool Healing::UseAbility(Robot& user, Map&, const AbilityTarget&) {
  if (user.GetHealth() <= 0) return false;

  if (user.GetEnergy() < energy_cost_) {
    return false;
  }

  int current_health = user.GetHealth();

  user.Heal(healing_);

  int healed_actual = user.GetHealth() - current_health;
  int overflow = healing_ - healed_actual;

  if (overflow > 0) {
    user.AddStatus(std::make_unique<ShieldStatus>(overflow));
  }

  user.ConsumeEnergy(energy_cost_);

  return true;
}

bool Healing::UpgradeAbility() {
  healing_ += healing_increase_bonus_;
  return true;
}

void Healing::Serialize(std::ostream& out) const {
  out << GetId() << ' ' << healing_ << '\n';
}