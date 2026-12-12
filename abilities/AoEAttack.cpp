#include "AoEAttack.h"

#include <cstdlib>

#include "../statuses/OverloadStatus.h"
#include "../utilities/headers/AbilityLog.h"
#include "../utilities/headers/ILogger.h"

AoEAttack::AoEAttack(int radius, int damage)
    : radius_(radius), damage_(damage) {}

bool AoEAttack::UseAbility(Robot& user, Map& map, const AbilityTarget&) {
  AbilityLog log(user);

  if (user.GetHealth() <= 0) {
    log.Error(GetName(), "robot is dead");
    return false;
  }

  if (user.GetEnergy() < energy_cost_) {
    log.Error(GetName(), "insufficient energy");
    return false;
  }

  const ILogger* logger = user.GetLogger();

  const bool logging = logger && logger->IsEnabled(LogLevel::kGameInfo);

  const std::string user_name =
      user.GetTeam() == Team::kPlayer ? "Player" : "Enemy";

  if (logging) {
    logger->Log(
        LogLevel::kGameInfo,
        user_name + " used AoE Attack at (" + std::to_string(user.GetPosX()) +
            ", " + std::to_string(user.GetPosY()) + "), radius: " +
            std::to_string(radius_) + ", damage: " + std::to_string(damage_));
  }

  int affected_robots = 0;
  int total_damage = 0;

  for (Robot* robot : map.GetRobots()) {
    if ((std::abs(user.GetPosX() - robot->GetPosX()) <= radius_) &&
        (std::abs(user.GetPosY() - robot->GetPosY()) <= radius_) &&
        (robot != &user)) {
      int old_health = robot->GetHealth();

      robot->TakeDamage(damage_);

      int actual_damage = old_health - robot->GetHealth();

      if (logging && old_health > 0) {
        ++affected_robots;
        total_damage += actual_damage;

        const std::string target_name =
            robot->GetTeam() == Team::kPlayer ? "Player" : "Enemy";

        logger->Log(LogLevel::kGameInfo,
                    "AoE Attack hit " + target_name + " at (" +
                        std::to_string(robot->GetPosX()) + ", " +
                        std::to_string(robot->GetPosY()) +
                        "), actual damage: " + std::to_string(actual_damage) +
                        ", health: " + std::to_string(old_health) + " -> " +
                        std::to_string(robot->GetHealth()));
      }
    }
  }

  user.ConsumeEnergy(energy_cost_);

  user.AddStatus(std::make_unique<OverloadStatus>());

  if (logging) {
    logger->Log(LogLevel::kGameInfo,
                "AoE Attack completed: affected robots = " +
                    std::to_string(affected_robots) +
                    ", total damage = " + std::to_string(total_damage) +
                    ", energy spent = " + std::to_string(energy_cost_));

    logger->Log(LogLevel::kGameInfo, user_name + " received Overload status");
  }

  return true;
}

bool AoEAttack::UpgradeAbility() {
  radius_ += upgrade_area_;
  return true;
}

void AoEAttack::Serialize(std::ostream& out) const {
  out << GetId() << ' ' << radius_ << ' ' << damage_ << '\n';
}