#include "IObjectVisitor.h"
#include "Serializer.h"
#include "Deserializer.h"
#include "OverloadStatus.h"

#include "Robot.h"

void OverloadStatus::OnTurnStart(Robot&) {}
void OverloadStatus::OnTurnEnd(Robot&) {}



void OverloadStatus::Stack() {}
void OverloadStatus::Serialize(std::ostream& out) const { Serializer::Serialize(out, *this); }

void OverloadStatus::Accept(IObjectVisitor& visitor) const { visitor.Visit(*this); }
