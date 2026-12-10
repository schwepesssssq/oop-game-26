#include "ShieldStatus.h"

void ShieldStatus::OnTurnStart(Robot& target) {}
void ShieldStatus::OnTurnEnd(Robot& target) {}

int ShieldStatus::ModifyDamage(int incoming_damage) {
  if (incoming_damage <= shield_amount_) {
    shield_amount_ -= incoming_damage;
    return 0;
  } else {
    int remaining = incoming_damage - shield_amount_;
    shield_amount_ = 0;
    return remaining;
  }
}

void ShieldStatus::Serialize(std::ostream& out) const {
  out << GetName() << ' ' << shield_amount_ << '\n';
}