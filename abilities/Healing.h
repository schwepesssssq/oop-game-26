#ifndef HEALING_H
#define HEALING_H

#include "../utilities/headers/Map.h"
#include "../utilities/headers/Robot.h"
#include "Ability.h"

class Healing : public Ability {
  friend class Serializer;
  friend class Deserializer;
  int healing_ = 25;
  int energy_cost_ = 15;
  int healing_increase_bonus_ = 10;

 public:
  explicit Healing(int healing_points = 25);
  bool UseAbility(Robot& user, Map& map, const AbilityTarget& target) override;
  bool UpgradeAbility() override;

  int GetId() const override { return 2; }
  std::string GetName() const override { return "Healing"; }
  void Accept(IObjectVisitor& visitor) const override;
  void Serialize(std::ostream& out) const override;
};

#endif