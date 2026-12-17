#ifndef ABILITY_H
#define ABILITY_H

#include <ostream>
#include <string>

class Map;
class Robot;

struct AbilityTarget {
  int x = -1;
  int y = -1;
};

enum class Abilities { kAoEAttack, kRangeAttack, kHealing, kTeleportation };

class IObjectVisitor;

class Ability {
 public:
  virtual ~Ability() = default;

  virtual bool UseAbility(Robot& user, Map& map,
                          const AbilityTarget& target = {}) = 0;

  virtual bool UpgradeAbility() = 0;

  virtual int GetId() const = 0;
  virtual std::string GetName() const = 0;

  virtual void Accept(IObjectVisitor& visitor) const = 0;
  virtual void Serialize(std::ostream& out) const = 0;
};

#endif