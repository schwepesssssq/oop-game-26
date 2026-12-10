#include "SlowStatus.h"

#include "Robot.h"

void SlowStatus::OnTurnStart(Robot& target) {}

void SlowStatus::OnTurnEnd(Robot& target) {
  if (turns_left_ > 0) {
    --turns_left_;
  }
}

void SlowStatus::Serialize(std::ostream& out) const {
  out << GetName() << ' ' << turns_left_ << '\n';
}