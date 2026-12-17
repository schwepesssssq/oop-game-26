#ifndef RANGEATTACK_H
#define RANGEATTACK_H

#include "../utilities/headers/Map.h"
#include "../utilities/headers/Robot.h"
#include "Ability.h"

class RangeAttack : public Ability {
  friend class Serializer;
  friend class Deserializer;
  int range_ = 3;
  int damage_ = 15;
  int energy_cost_ = 10;
  int damage_increase_bonus_ = 10;

 public:
  explicit RangeAttack(int range = 3, int damage = 20);
  bool UseAbility(Robot& user, Map& map, const AbilityTarget& target) override;
  bool UpgradeAbility() override;

  int GetId() const override { return 1; }
  std::string GetName() const override { return "RangeAttack"; }
  void Accept(IObjectVisitor& visitor) const override;
  void Serialize(std::ostream& out) const override;
};

#endif