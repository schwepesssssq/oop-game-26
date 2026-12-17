#ifndef SLOWSTATUS_H
#define SLOWSTATUS_H

#include "Status.h"

class SlowStatus : public Status {
  friend class Serializer;
  friend class Deserializer;
  int turns_left_;

 public:
  explicit SlowStatus(int turns = 1) : turns_left_(turns) {}
  void Accept(IObjectVisitor& visitor) const override;
  void Serialize(std::ostream& out) const override;
  void OnTurnStart(Robot& target) override;
  void OnTurnEnd(Robot& target) override;
  bool CanMove() const override { return IsExpired(); }
  bool IsExpired() const override { return turns_left_ <= 0; }
  std::string GetName() const override { return "Slow"; }
  void Stack() override;

  void AddSlow(int turns = 1) { turns_left_ += turns; }
};

#endif