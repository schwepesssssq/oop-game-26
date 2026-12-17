#include "IObjectVisitor.h"
#include "Serializer.h"
#include "Deserializer.h"
#include "ShieldStatus.h"

void ShieldStatus::OnTurnStart(Robot&) {}
void ShieldStatus::OnTurnEnd(Robot&) {}

int ShieldStatus::ModifyDamage(int incoming_damage) {
  if (incoming_damage <= 0) {
    return 0;
  }

  if (IsExpired()) {
    return incoming_damage;
  }

  if (incoming_damage <= shield_amount_) {
    shield_amount_ -= incoming_damage;
    return 0;
  }

  int remaining = incoming_damage - shield_amount_;
  shield_amount_ = 0;

  return remaining;
}



void ShieldStatus::Stack() { AddShield(10); }
void ShieldStatus::Serialize(std::ostream& out) const { Serializer::Serialize(out, *this); }

void ShieldStatus::Accept(IObjectVisitor& visitor) const { visitor.Visit(*this); }
