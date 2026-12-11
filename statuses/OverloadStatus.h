#ifndef OVERLOADSTATUS_H
#define OVERLOADSTATUS_H

#include "Status.h"

class OverloadStatus : public Status {
 public:
  void OnTurnStart(Robot& target) override;
  void OnTurnEnd(Robot& target) override;
  bool CanUseAbility() const override { return false; }
  bool IsExpired() const override { return false; }
  std::string GetName() const override { return "Overload"; }
  void Serialize(std::ostream& out) const override;
  void Stack() override;
};

#endif