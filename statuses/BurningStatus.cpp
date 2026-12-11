#include "BurningStatus.h"

#include "Robot.h"

void BurningStatus::OnTurnStart(Robot& target) {
  if (!IsExpired()) {
    target.ApplyDamage(damage_per_turn_);
  }
}

void BurningStatus::OnTurnEnd(Robot&) {
  if (turns_left_ > 0) {
    --turns_left_;
  }
}

void BurningStatus::Serialize(std::ostream& out) const {
  out << GetName() << ' ' << turns_left_ << ' ' << damage_per_turn_ << '\n';
}

void BurningStatus::Stack() { AddDuration(2); }