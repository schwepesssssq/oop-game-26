#pragma once
#include <ostream>
#include "IObjectVisitor.h"
#include "Serializer.h"
class SerializationVisitor : public IObjectVisitor {
 std::ostream& out_;
 public:
 explicit SerializationVisitor(std::ostream& out):out_(out) {}
 void Visit(const AoEAttack& obj) override { Serializer::Serialize(out_, obj); }
 void Visit(const RangeAttack& obj) override { Serializer::Serialize(out_, obj); }
 void Visit(const Healing& obj) override { Serializer::Serialize(out_, obj); }
 void Visit(const Teleportation& obj) override { Serializer::Serialize(out_, obj); }
 void Visit(const BurningStatus& obj) override { Serializer::Serialize(out_, obj); }
 void Visit(const OverloadStatus& obj) override { Serializer::Serialize(out_, obj); }
 void Visit(const ShieldStatus& obj) override { Serializer::Serialize(out_, obj); }
 void Visit(const SlowStatus& obj) override { Serializer::Serialize(out_, obj); }
};
