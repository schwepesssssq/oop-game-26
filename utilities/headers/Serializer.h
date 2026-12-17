#pragma once
#include <ostream>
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
template <typename Generator, int LevelCount> class GameSession;
class Serializer { public:
  template <typename Generator, int LevelCount>
  static void SerializeSession(std::ostream& out, const GameSession<Generator, LevelCount>& obj);

  static void Serialize(std::ostream& out, const Cell& obj);
  static void Serialize(std::ostream& out, const Robot& obj);
  static void Serialize(std::ostream& out, const RobotFactory& obj);
  static void Serialize(std::ostream& out, const Inventory& obj);
  static void Serialize(std::ostream& out, const Map& obj);
  static void Serialize(std::ostream& out, const Game& obj);
  static void Serialize(std::ostream& out, const GameModifiers& obj);
  static void Serialize(std::ostream& out, const AoEAttack& obj);
  static void Serialize(std::ostream& out, const RangeAttack& obj);
  static void Serialize(std::ostream& out, const Healing& obj);
  static void Serialize(std::ostream& out, const Teleportation& obj);
  static void Serialize(std::ostream& out, const BurningStatus& obj);
  static void Serialize(std::ostream& out, const OverloadStatus& obj);
  static void Serialize(std::ostream& out, const ShieldStatus& obj);
  static void Serialize(std::ostream& out, const SlowStatus& obj);
  static void Serialize(std::ostream& out, const Ability& obj);
  static void Serialize(std::ostream& out, const Status& obj);
};
