#include "Move.h"

#include <utility>

#include "Cell.h"
#include "Map.h"
#include "Robot.h"

MoveResult Move::TryToMove(Robot& robot, Direction direction, Map& map) const {
  constexpr int kMoveEnergyCost = 6;

  if (robot.GetHealth() <= 0 || !robot.CanMove()) {
    return MoveResult::kBlocked;
  }

  if (robot.GetEnergy() < kMoveEnergyCost) {
    return MoveResult::kBlocked;
  }

  int robot_x = robot.GetPosX();
  int robot_y = robot.GetPosY();

  switch (direction) {
    case Direction::kUp:
      --robot_y;
      break;

    case Direction::kDown:
      ++robot_y;
      break;

    case Direction::kRight:
      ++robot_x;
      break;

    case Direction::kLeft:
      --robot_x;
      break;

    default:
      return MoveResult::kBlocked;
  }

  if (!map.IsValidPosition(robot_x, robot_y)) {
    return MoveResult::kBlocked;
  }

  Cell* next_cell = map.GetCell(robot_x, robot_y);

  if (next_cell->GetCellType() == CellType::kWall ||
      next_cell->GetCellType() == CellType::kFactory) {
    return MoveResult::kBlocked;
  }

  int cost = next_cell->GetMoveCost();

  if (robot.GetMovePoints() < cost) {
    return MoveResult::kBlocked;
  }

  for (Robot* another_robot : map.GetRobots()) {
    if (&robot == another_robot || another_robot->GetHealth() <= 0) {
      continue;
    }

    if (robot_x == another_robot->GetPosX() &&
        robot_y == another_robot->GetPosY()) {
      if (!robot.Interact(*another_robot)) {
        return MoveResult::kBlocked;
      }

      if (another_robot->GetHealth() > 0) {
        robot.UseMovePoints(cost);
        robot.ConsumeEnergy(kMoveEnergyCost);

        return MoveResult::kInteracted;
      }

      break;
    }
  }

  robot.UseMovePoints(cost);
  robot.ConsumeEnergy(kMoveEnergyCost);
  robot.SetPosition(robot_x, robot_y);

  if (next_cell->HasTraps()) {
    auto trap = next_cell->PopRandomTrapStatus();

    if (trap) {
      robot.AddStatus(std::move(trap));
    }
  }

  return MoveResult::kMoved;
}