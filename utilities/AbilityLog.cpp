#include "AbilityLog.h"

#include "ILogger.h"
#include "Robot.h"

AbilityLog::AbilityLog(const Robot& user) : user_(user) {}

void AbilityLog::Error(const std::string& ability,
                       const std::string& reason) const {
  const ILogger* logger = user_.GetLogger();

  if (!logger) {
    return;
  }

  std::string robot_name =
      user_.GetTeam() == Team::kPlayer ? "Player" : "Enemy";

  logger->Log(LogLevel::kGameError,
              robot_name + " cannot use " + ability + ": " + reason);
}