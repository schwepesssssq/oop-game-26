#include "OverloadStatus.h"

#include "Robot.h"

void OverloadStatus::OnTurnStart(Robot&) {}
void OverloadStatus::OnTurnEnd(Robot&) {}

void OverloadStatus::Serialize(std::ostream& out) const {
  out << GetName() << '\n';
}

void OverloadStatus::Stack() {}