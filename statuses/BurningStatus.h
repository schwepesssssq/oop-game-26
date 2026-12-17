#ifndef BURNINGSTATUS_H
#define BURNINGSTATUS_H

#include "Status.h"

class BurningStatus : public Status {
  friend class Serializer;
  friend class Deserializer;
  int turns_left_;
  int damage_per_turn_;

 public:
  BurningStatus(int turns, int damage)
      : turns_left_(turns), damage_per_turn_(damage) {}

  void OnTurnStart(Robot& target) override;
  void OnTurnEnd(Robot& target) override;
  bool IsExpired() const override { return turns_left_ <= 0; }
  std::string GetName() const override { return "Burning"; }
  void Accept(IObjectVisitor& visitor) const override;
  void Serialize(std::ostream& out) const override;
  void AddDuration(int turns) { turns_left_ += turns; }
  void Stack() override;
};

#endif