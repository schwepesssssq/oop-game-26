#include "ILogger.h"
#include "EventDispatcher.h"
#include "IObjectVisitor.h"
#include "Serializer.h"
#include "Deserializer.h"
#include "Teleportation.h"

#include <cstdlib>

#include "../utilities/headers/AbilityLog.h"
#include "../utilities/headers/Cell.h"
#include "../utilities/headers/ILogger.h"

Teleportation::Teleportation(int radius, int energy_points)
    : radius_(radius), energy_points_(energy_points) {}

bool Teleportation::UseAbility(Robot& user, Map& map,
                               const AbilityTarget& target) {
  AbilityLog log(user);

  if (user.GetHealth() <= 0) {
    log.Error(GetName(), "robot is dead");
    return false;
  }

  if (user.GetEnergy() < energy_points_) {
    log.Error(GetName(), "insufficient energy");
    return false;
  }

  int x = target.x;
  int y = target.y;

  if (x < 0 || x >= map.GetWidth() || y < 0 || y >= map.GetHeight()) {
    log.Error(GetName(), "out of map bounds");
    return false;
  }

  if (!map.IsCellWalkable(x, y)) {
    const Cell* cell = map.GetCell(x, y);

    if (cell->GetCellType() == CellType::kWall) {
      log.Error(GetName(), "destination is a wall");
    } else if (cell->GetCellType() == CellType::kFactory) {
      log.Error(GetName(), "destination is a factory");
    } else {
      log.Error(GetName(), "destination is occupied");
    }

    return false;
  }

  if (std::abs(user.GetPosX() - x) > radius_ ||
      std::abs(user.GetPosY() - y) > radius_) {
    log.Error(GetName(), "destination is out of range");
    return false;
  }

  int old_x = user.GetPosX();
  int old_y = user.GetPosY();

  user.SetPosition(x, y);
  user.ConsumeEnergy(energy_points_);

  const ILogger* logger = user.GetLogger();

  if (logger && logger->IsEnabled(LogLevel::kGameInfo)) {
    const std::string user_name =
        user.GetTeam() == Team::kPlayer ? "Player" : "Enemy";

    EventDispatcher::Publish(logger, GameEvent::TeleportationUsedTeleportationFromToEnergy51 , user_name, old_x, old_y, x, y, energy_points_);
  }

  return true;
}

bool Teleportation::UpgradeAbility() {
  if (energy_points_ - energy_cost_decrease_ <= 0) {
    return false;
  }

  energy_points_ -= energy_cost_decrease_;

  return true;
}


void Teleportation::Serialize(std::ostream& out) const { Serializer::Serialize(out, *this); }

void Teleportation::Accept(IObjectVisitor& visitor) const { visitor.Visit(*this); }
