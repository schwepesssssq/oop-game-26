#include "BurningStatus.h"

#include "Robot.h"

void BurningStatus::OnTurnStart(Robot& target) {
  target.ApplyDamage(damage_per_turn_);
}

void BurningStatus::OnTurnEnd(Robot& target) {
  if (turns_left_ > 0) {
    --turns_left_;
  }
}