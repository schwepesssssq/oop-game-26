#include "IObjectVisitor.h"
#include "Serializer.h"
#include "Deserializer.h"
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



void BurningStatus::Stack() { AddDuration(2); }
void BurningStatus::Serialize(std::ostream& out) const { Serializer::Serialize(out, *this); }

void BurningStatus::Accept(IObjectVisitor& visitor) const { visitor.Visit(*this); }
