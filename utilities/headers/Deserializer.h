#pragma once
#include <istream>
#include <memory>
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
class Deserializer { public:
  template <typename Generator, int LevelCount>
  static void DeserializeSession(std::istream& in, GameSession<Generator, LevelCount>& obj, int version);

  static Cell DeserializeCell(std::istream& in);
  static std::unique_ptr<Robot> DeserializeRobot(std::istream& in);
  static std::unique_ptr<RobotFactory> DeserializeRobotFactory(std::istream& in);
  static void DeserializeInventory(std::istream& in, Inventory& obj);
  static Map DeserializeMap(std::istream& in);
  static std::unique_ptr<Game> DeserializeGame(std::istream& in, int version);
  static void DeserializeGameModifiers(std::istream& in, GameModifiers& obj);
  static std::unique_ptr<Ability> DeserializeAbility(std::istream& in);
  static std::unique_ptr<Status> DeserializeStatus(std::istream& in);
};
