#include "OverloadStatus.h"

#include "Robot.h"

void OverloadStatus::OnTurnStart(Robot& target) {}
void OverloadStatus::OnTurnEnd(Robot& target) {}

void OverloadStatus::Serialize(std::ostream& out) const {
  out << GetName() << '\n';
}