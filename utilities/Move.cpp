#include "Move.h"

#include <utility>

#include "Cell.h"
#include "ILogger.h"
#include "Map.h"
#include "Robot.h"

void Move::SetLogger(const ILogger* logger) { logger_ = logger; }

void Move::Log(LogLevel level, const std::string& message) const {
  if (logger_) {
    logger_->Log(level, message);
  }
}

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
    Log(LogLevel::kGameError, robot_name + " cannot move: robot is dead");

    return MoveResult::kBlocked;
  }

  if (!robot.CanMove()) {
    Log(LogLevel::kGameError,
        robot_name + " cannot move: movement blocked by status");

    return MoveResult::kBlocked;
  }

  if (robot.GetEnergy() < kMoveEnergyCost) {
    Log(LogLevel::kGameError, robot_name + " cannot move: insufficient energy");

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
      Log(LogLevel::kGameError, robot_name + " cannot move: invalid direction");

      return MoveResult::kBlocked;
  }

  if (!map.IsValidPosition(robot_x, robot_y)) {
    Log(LogLevel::kGameError, robot_name + " cannot move: out of map bounds " +
                                  FormatPosition(robot_x, robot_y));

    return MoveResult::kBlocked;
  }

  Cell* next_cell = map.GetCell(robot_x, robot_y);

  if (next_cell->GetCellType() == CellType::kWall) {
    Log(LogLevel::kGameError, robot_name + " cannot move: wall at " +
                                  FormatPosition(robot_x, robot_y));

    return MoveResult::kBlocked;
  }

  if (next_cell->GetCellType() == CellType::kFactory) {
    Log(LogLevel::kGameError, robot_name + " cannot move: factory at " +
                                  FormatPosition(robot_x, robot_y));

    return MoveResult::kBlocked;
  }

  int cost = next_cell->GetMoveCost();

  if (robot.GetMovePoints() < cost) {
    Log(LogLevel::kGameError,
        robot_name + " cannot move: insufficient movement points");

    return MoveResult::kBlocked;
  }

  for (Robot* another_robot : map.GetRobots()) {
    if (&robot == another_robot || another_robot->GetHealth() <= 0) {
      continue;
    }

    if (robot_x == another_robot->GetPosX() &&
        robot_y == another_robot->GetPosY()) {
      if (!robot.Interact(*another_robot)) {
        Log(LogLevel::kGameError, robot_name +
                                      " cannot interact with robot at " +
                                      FormatPosition(robot_x, robot_y));

        return MoveResult::kBlocked;
      }

      Log(LogLevel::kGameInfo,
          robot_name + " at " + FormatPosition(old_x, old_y) +
              " interacted with " + GetRobotName(*another_robot) + " at " +
              FormatPosition(robot_x, robot_y));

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

  Log(LogLevel::kGameInfo, robot_name + " moved from " +
                               FormatPosition(old_x, old_y) + " to " +
                               FormatPosition(robot_x, robot_y));

  if (next_cell->HasTraps()) {
    auto trap = next_cell->PopRandomTrapStatus();

    if (trap) {
      robot.AddStatus(std::move(trap));

      Log(LogLevel::kGameInfo, robot_name + " activated trap at " +
                                   FormatPosition(robot_x, robot_y));
    }
  }

  return MoveResult::kMoved;
}