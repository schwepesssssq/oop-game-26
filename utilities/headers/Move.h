#ifndef MOVE_H
#define MOVE_H

class Robot;
class Map;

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
};

#endif