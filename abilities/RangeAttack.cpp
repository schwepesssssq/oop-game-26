#include "RangeAttack.h"

#include <cstdlib>

#include "../statuses/BurningStatus.h"
#include "../utilities/headers/AbilityLog.h"
#include "../utilities/headers/ILogger.h"

RangeAttack::RangeAttack(int range, int damage)
    : range_(range), damage_(damage) {}

bool RangeAttack::UseAbility(Robot& user, Map& map,
                             const AbilityTarget& target) {
  AbilityLog log(user);

  if (user.GetHealth() <= 0) {
    log.Error(GetName(), "robot is dead");
    return false;
  }

  if (user.GetEnergy() < energy_cost_) {
    log.Error(GetName(), "insufficient energy");
    return false;
  }

  int x = target.x;
  int y = target.y;
  if (x < 0 || x >= map.GetWidth() || y < 0 || y >= map.GetHeight()) {
    log.Error(GetName(), "target is out of map bounds");
    return false;
  }
  if (x >= 0 && x < map.GetWidth() && y >= 0 && y < map.GetHeight()) {
    for (Robot* robot : map.GetRobots()) {
      if ((robot->GetPosX() == x) && (robot->GetPosY() == y) &&
          (robot != &user)) {
        if ((std::abs(user.GetPosX() - x) <= range_) &&
            (std::abs(user.GetPosY() - y) <= range_)) {
          int old_health = robot->GetHealth();

          robot->TakeDamage(damage_);

          int actual_damage = old_health - robot->GetHealth();

          robot->AddStatus(std::make_unique<BurningStatus>(2, 5));

          user.ConsumeEnergy(energy_cost_);

          const ILogger* logger = user.GetLogger();

          if (logger && logger->IsEnabled(LogLevel::kGameInfo)) {
            const std::string user_name =
                user.GetTeam() == Team::kPlayer ? "Player" : "Enemy";

            const std::string target_name =
                robot->GetTeam() == Team::kPlayer ? "Player" : "Enemy";

            logger->Log(
                LogLevel::kGameInfo,
                user_name + " used " + GetName() + " from (" +
                    std::to_string(user.GetPosX()) + ", " +
                    std::to_string(user.GetPosY()) + ") on " + target_name +
                    " at (" + std::to_string(x) + ", " + std::to_string(y) +
                    "), actual damage: " + std::to_string(actual_damage) +
                    ", health: " + std::to_string(old_health) + " -> " +
                    std::to_string(robot->GetHealth()) +
                    ", energy spent: " + std::to_string(energy_cost_));

            logger->Log(LogLevel::kGameInfo,
                        target_name + " at (" + std::to_string(x) + ", " +
                            std::to_string(y) + ") received Burning status");
          }

          return true;
        }
      }
    }
  }
  if (x == user.GetPosX() && y == user.GetPosY()) {
    log.Error(GetName(), "cannot attack itself");
    return false;
  }

  for (const Robot* robot : map.GetRobots()) {
    if (robot->GetPosX() == x && robot->GetPosY() == y && robot != &user) {
      log.Error(GetName(), "target is out of range");
      return false;
    }
  }

  log.Error(GetName(), "no robot at target position");
  return false;
}

bool RangeAttack::UpgradeAbility() {
  damage_ += damage_increase_bonus_;
  return true;
}

void RangeAttack::Serialize(std::ostream& out) const {
  out << GetId() << ' ' << range_ << ' ' << damage_ << '\n';
}