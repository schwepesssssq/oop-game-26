#include "RangeAttack.h"

#include <cstdlib>
#include <iostream>

#include "../statuses/BurningStatus.h"

RangeAttack::RangeAttack(int range, int damage)
    : range_(range), damage_(damage) {}

bool RangeAttack::UseAbility(Robot& user, Map& map,
                             const AbilityTarget& target) {
  if (user.GetHealth() <= 0 || user.GetEnergy() < energy_cost_) {
    return false;
  }
  int x = target.x;
  int y = target.y;

  if (x >= 0 && x < map.GetWidth() && y >= 0 && y < map.GetHeight()) {
    for (Robot* robot : map.GetRobots()) {
      if ((robot->GetPosX() == x) && (robot->GetPosY() == y) &&
          (robot != &user)) {
        if ((std::abs(user.GetPosX() - x) <= range_) &&
            (std::abs(user.GetPosY() - y) <= range_)) {
          robot->TakeDamage(damage_);
          robot->AddStatus(std::make_unique<BurningStatus>(2, 5));
          user.ConsumeEnergy(energy_cost_);
          return true;
        }
      }
    }
  }

  return false;
}

bool RangeAttack::UpgradeAbility() {
  damage_ += damage_increase_bonus_;
  return true;
}

void RangeAttack::Serialize(std::ostream& out) const {
  out << GetId() << ' ' << range_ << ' ' << damage_ << '\n';
}