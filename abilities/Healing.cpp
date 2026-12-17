#include "ILogger.h"
#include "EventDispatcher.h"
#include "IObjectVisitor.h"
#include "Serializer.h"
#include "Deserializer.h"
#include "Healing.h"

#include "../statuses/ShieldStatus.h"
#include "../utilities/headers/AbilityLog.h"
#include "../utilities/headers/ILogger.h"
Healing::Healing(int healing_points) : healing_(healing_points) {}

bool Healing::UseAbility(Robot& user, Map&, const AbilityTarget&) {
  AbilityLog log(user);

  if (user.GetHealth() <= 0) {
    log.Error(GetName(), "robot is dead");
    return false;
  }

  if (user.GetEnergy() < energy_cost_) {
    log.Error(GetName(), "insufficient energy");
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

  const ILogger* logger = user.GetLogger();

  if (logger && logger->IsEnabled(LogLevel::kGameInfo)) {
    const std::string user_name =
        user.GetTeam() == Team::kPlayer ? "Player" : "Enemy";

    EventDispatcher::Publish(logger, GameEvent::HealingUsedHealingRestoredHealthHealth50 , user_name, healed_actual, current_health, user.GetHealth(), energy_cost_);

    if (overflow > 0) {
      EventDispatcher::Publish(logger, GameEvent::HealingReceivedShieldStatusFromExcess49 , user_name, overflow);
    }
  }

  return true;
}

bool Healing::UpgradeAbility() {
  healing_ += healing_increase_bonus_;
  return true;
}


void Healing::Serialize(std::ostream& out) const { Serializer::Serialize(out, *this); }

void Healing::Accept(IObjectVisitor& visitor) const { visitor.Visit(*this); }
