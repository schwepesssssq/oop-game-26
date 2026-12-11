#include "Teleportation.h"

#include <cstdlib>
#include <iostream>

Teleportation::Teleportation(int radius, int energy_points)
    : radius_(radius), energy_points_(energy_points) {}

bool Teleportation::UseAbility(Robot& user, Map& map,
                               const AbilityTarget& target) {
  if (user.GetHealth() <= 0 || user.GetEnergy() < energy_points_) {
    return false;
  }

  int x = target.x;
  int y = target.y;

  if (!map.IsCellWalkable(x, y)) {
    return false;
  }

  if (std::abs(user.GetPosX() - x) > radius_ ||
      std::abs(user.GetPosY() - y) > radius_) {
    return false;
  }

  user.SetPosition(x, y);
  user.ConsumeEnergy(energy_points_);

  return true;
}

bool Teleportation::UpgradeAbility() {
  if (energy_points_ - energy_cost_decrease_ <= 0) {
    return false;
  }
  energy_points_ -= energy_cost_decrease_;
  return true;
}

void Teleportation::Serialize(std::ostream& out) const {
  out << GetId() << ' ' << radius_ << ' ' << energy_points_ << '\n';
}