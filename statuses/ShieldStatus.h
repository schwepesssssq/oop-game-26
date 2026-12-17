#ifndef SHIELDSTATUS_H
#define SHIELDSTATUS_H

#include "Status.h"

class ShieldStatus : public Status {
  friend class Serializer;
  friend class Deserializer;
  int shield_amount_;

 public:
  explicit ShieldStatus(int amount) : shield_amount_(amount) {}
  void Accept(IObjectVisitor& visitor) const override;
  void Serialize(std::ostream& out) const override;
  void OnTurnStart(Robot& target) override;
  void OnTurnEnd(Robot& target) override;
  int ModifyDamage(int incoming_damage) override;
  bool IsExpired() const override { return shield_amount_ <= 0; }
  std::string GetName() const override { return "Shield"; }

  void AddShield(int amount) { shield_amount_ += amount; }
  void Stack() override;
};

#endif