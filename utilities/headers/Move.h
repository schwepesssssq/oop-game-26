#ifndef MOVE_H
#define MOVE_H

#include <string>

#include "LogLevel.h"

class Robot;
class Map;
class ILogger;

enum class Direction {
  kUp,
  kDown,
  kLeft,
  kRight,
};

enum class MoveResult {
  kBlocked,
  kMoved,
  kInteracted,
};

class Move {
 public:
  MoveResult TryToMove(Robot& robot, Direction direction, Map& map) const;

  void SetLogger(const ILogger* logger);

 private:
  const ILogger* logger_ = nullptr;

  void Log(LogLevel level, const std::string& message) const;

  std::string GetRobotName(const Robot& robot) const;

  std::string FormatPosition(int x, int y) const;
};

#endif