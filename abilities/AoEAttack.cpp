#include "AoEAttack.h"

#include <cstdlib>

#include "../statuses/OverloadStatus.h"

AoEAttack::AoEAttack(int radius, int damage)
    : radius_(radius), damage_(damage) {}

bool AoEAttack::UseAbility(Robot& user, Map& map, const AbilityTarget&) {
  if (user.GetHealth() <= 0 || user.GetEnergy() < energy_cost_) {
    return false;
  }

  for (Robot* robot : map.GetRobots()) {
    if ((std::abs(user.GetPosX() - robot->GetPosX()) <= radius_) &&
        (std::abs(user.GetPosY() - robot->GetPosY()) <= radius_) &&
        (robot != &user)) {
      robot->TakeDamage(damage_);
    }
  }
  user.ConsumeEnergy(energy_cost_);

  user.AddStatus(std::make_unique<OverloadStatus>());
  return true;
}

bool AoEAttack::UpgradeAbility() {
  radius_ += upgrade_area_;
  return true;
}

void AoEAttack::Serialize(std::ostream& out) const {
  out << GetId() << ' ' << radius_ << ' ' << damage_ << '\n';
}