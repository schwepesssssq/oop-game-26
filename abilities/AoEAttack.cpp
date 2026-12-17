#include "ILogger.h"
#include "EventDispatcher.h"
#include "IObjectVisitor.h"
#include "Serializer.h"
#include "Deserializer.h"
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
    EventDispatcher::Publish(logger, GameEvent::AoEAttackUsedAoeAttackAtRadius46 , user_name, user.GetPosX(), user.GetPosY(), radius_, damage_);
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

        EventDispatcher::Publish(logger, GameEvent::AoEAttackAoeAttackHitAtActual45 , target_name, robot->GetPosX(), robot->GetPosY(), actual_damage, old_health, robot->GetHealth());
      }
    }
  }

  user.ConsumeEnergy(energy_cost_);

  user.AddStatus(std::make_unique<OverloadStatus>());

  if (logging) {
    EventDispatcher::Publish(logger, GameEvent::AoEAttackAoeAttackCompletedAffectedRobots44 , affected_robots, total_damage, energy_cost_);

    EventDispatcher::Publish(logger, GameEvent::AoEAttackReceivedOverloadStatus43 , user_name);
  }

  return true;
}

bool AoEAttack::UpgradeAbility() {
  radius_ += upgrade_area_;
  return true;
}


void AoEAttack::Serialize(std::ostream& out) const { Serializer::Serialize(out, *this); }

void AoEAttack::Accept(IObjectVisitor& visitor) const { visitor.Visit(*this); }
