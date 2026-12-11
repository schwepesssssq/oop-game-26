#include "SlowStatus.h"

#include "Robot.h"

void SlowStatus::OnTurnStart(Robot&) {}

void SlowStatus::OnTurnEnd(Robot&) {
  if (turns_left_ > 0) {
    --turns_left_;
  }
}

void SlowStatus::Serialize(std::ostream& out) const {
  out << GetName() << ' ' << turns_left_ << '\n';
}

void SlowStatus::Stack() { AddSlow(); }