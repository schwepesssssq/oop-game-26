#include "IObjectVisitor.h"
#include "Serializer.h"
#include "Deserializer.h"
#include "SlowStatus.h"

#include "Robot.h"

void SlowStatus::OnTurnStart(Robot&) {}

void SlowStatus::OnTurnEnd(Robot&) {
  if (turns_left_ > 0) {
    --turns_left_;
  }
}



void SlowStatus::Stack() { AddSlow(); }
void SlowStatus::Serialize(std::ostream& out) const { Serializer::Serialize(out, *this); }

void SlowStatus::Accept(IObjectVisitor& visitor) const { visitor.Visit(*this); }
