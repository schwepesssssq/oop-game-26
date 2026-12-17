#pragma once
class Cell;
class Robot;
class RobotFactory;
class Inventory;
class Map;
class Game;
class GameModifiers;
class AoEAttack;
class RangeAttack;
class Healing;
class Teleportation;
class BurningStatus;
class OverloadStatus;
class ShieldStatus;
class SlowStatus;
class Ability;
class Status;
class IObjectVisitor { public:
 virtual ~IObjectVisitor() = default;
 virtual void Visit(const AoEAttack& obj) = 0;
 virtual void Visit(const RangeAttack& obj) = 0;
 virtual void Visit(const Healing& obj) = 0;
 virtual void Visit(const Teleportation& obj) = 0;
 virtual void Visit(const BurningStatus& obj) = 0;
 virtual void Visit(const OverloadStatus& obj) = 0;
 virtual void Visit(const ShieldStatus& obj) = 0;
 virtual void Visit(const SlowStatus& obj) = 0;
};
