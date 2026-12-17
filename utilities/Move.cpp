#include "ILogger.h"
#include "EventDispatcher.h"
#include "Move.h"

#include <utility>

#include "Cell.h"
#include "ILogger.h"
#include "Map.h"
#include "Robot.h"

void Move::SetLogger(const ILogger* logger) { logger_ = logger; }



std::string Move::GetRobotName(const Robot& robot) const {
  return robot.GetTeam() == Team::kPlayer ? "Player" : "Enemy";
}

std::string Move::FormatPosition(int x, int y) const {
  return "(" + std::to_string(x) + ", " + std::to_string(y) + ")";
}

MoveResult Move::TryToMove(Robot& robot, Direction direction, Map& map) const {
  constexpr int kMoveEnergyCost = 6;

  const std::string robot_name = GetRobotName(robot);

  if (robot.GetHealth() <= 0) {
    EventDispatcher::Publish(logger_, GameEvent::MoveCannotMoveRobotIsDead36 , robot_name);

    return MoveResult::kBlocked;
  }

  if (!robot.CanMove()) {
    EventDispatcher::Publish(logger_, GameEvent::MoveCannotMoveMovementBlockedBy35 , robot_name);

    return MoveResult::kBlocked;
  }

  if (robot.GetEnergy() < kMoveEnergyCost) {
    EventDispatcher::Publish(logger_, GameEvent::MoveCannotMoveInsufficientEnergy34 , robot_name);

    return MoveResult::kBlocked;
  }

  int old_x = robot.GetPosX();
  int old_y = robot.GetPosY();

  int robot_x = old_x;
  int robot_y = old_y;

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
      EventDispatcher::Publish(logger_, GameEvent::MoveCannotMoveInvalidDirection33 , robot_name);

      return MoveResult::kBlocked;
  }

  if (!map.IsValidPosition(robot_x, robot_y)) {
    EventDispatcher::Publish(logger_, GameEvent::MoveCannotMoveOutOfMap32 , robot_name, FormatPosition(robot_x, robot_y));

    return MoveResult::kBlocked;
  }

  Cell* next_cell = map.GetCell(robot_x, robot_y);

  if (next_cell->GetCellType() == CellType::kWall) {
    EventDispatcher::Publish(logger_, GameEvent::MoveCannotMoveWallAt31 , robot_name, FormatPosition(robot_x, robot_y));

    return MoveResult::kBlocked;
  }

  if (next_cell->GetCellType() == CellType::kFactory) {
    EventDispatcher::Publish(logger_, GameEvent::MoveCannotMoveFactoryAt30 , robot_name, FormatPosition(robot_x, robot_y));

    return MoveResult::kBlocked;
  }

  int cost = next_cell->GetMoveCost();

  if (robot.GetMovePoints() < cost) {
    EventDispatcher::Publish(logger_, GameEvent::MoveCannotMoveInsufficientMovementPoints29 , robot_name);

    return MoveResult::kBlocked;
  }

  for (Robot* another_robot : map.GetRobots()) {
    if (&robot == another_robot || another_robot->GetHealth() <= 0) {
      continue;
    }

    if (robot_x == another_robot->GetPosX() &&
        robot_y == another_robot->GetPosY()) {
      if (!robot.Interact(*another_robot)) {
        EventDispatcher::Publish(logger_, GameEvent::MoveCannotInteractWithRobotAt28 , robot_name, FormatPosition(robot_x, robot_y));

        return MoveResult::kBlocked;
      }

      EventDispatcher::Publish(logger_, GameEvent::MoveAtInteractedWithAt27 , robot_name, FormatPosition(old_x, old_y), GetRobotName(*another_robot), FormatPosition(robot_x, robot_y));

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

  EventDispatcher::Publish(logger_, GameEvent::MoveMovedFromTo26 , robot_name, FormatPosition(old_x, old_y), FormatPosition(robot_x, robot_y));

  if (next_cell->HasTraps()) {
    auto trap = next_cell->PopRandomTrapStatus();

    if (trap) {
      robot.AddStatus(std::move(trap));

      EventDispatcher::Publish(logger_, GameEvent::MoveActivatedTrapAt25 , robot_name, FormatPosition(robot_x, robot_y));
    }
  }

  return MoveResult::kMoved;
}