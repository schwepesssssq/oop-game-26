#include "LoggingObserver.h"
#include "ILogger.h"
void LoggingObserver::OnEvent(const ILogger* logger, GameEvent event, const std::vector<std::string>& values) {
  if (!logger) return;
  switch (event) {
    case GameEvent::GameTurnPlayerReceivedRandomStatus1:
      logger->Log(LogLevel::kGameInfo, std::string{} + "Turn " + values.at(0) + ": Player received random status " + values.at(1));
      break;
    case GameEvent::GamePlayerCannotUpgradeAbilityDisabled2:
      logger->Log(LogLevel::kGameError, std::string{} + "Player cannot upgrade ability: disabled by modifier");
      break;
    case GameEvent::GameCannotProcessUpgradePlayerNot3:
      logger->Log(LogLevel::kGameError, std::string{} + "Cannot process upgrade: player not found");
      break;
    case GameEvent::GamePlayerCannotUseAbilityOnly4:
      logger->Log(LogLevel::kGameError, std::string{} + "Player cannot use ability: "
        "only one ability per turn is allowed");
      break;
    case GameEvent::GamePlayerCannotUseAbilityRobot5:
      logger->Log(LogLevel::kGameError, std::string{} + "Player cannot use ability: "
          "robot died at the start of the turn");
      break;
    case GameEvent::GamePlayerCannotUseAbilityRobot6:
      logger->Log(LogLevel::kGameError, std::string{} + "Player cannot use ability: robot is dead");
      break;
    case GameEvent::GameCannotUseAbilityPlayerNot7:
      logger->Log(LogLevel::kGameError, std::string{} + "Cannot use ability: player not found");
      break;
    case GameEvent::GamePlayerCannotUseAbilityGame8:
      logger->Log(LogLevel::kGameError, std::string{} + "Player cannot use ability: game is finished");
      break;
    case GameEvent::GameEnemyAtDestroyed9:
      logger->Log(LogLevel::kGameInfo, std::string{} + "Enemy at (" + values.at(0) + ", " + values.at(1) + ") destroyed");
      break;
    case GameEvent::RobotStatusesPreservedBetweenLevels10:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " statuses preserved between levels: " + values.at(1));
      break;
    case GameEvent::RobotStatusesClearedBetweenLevels11:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " statuses cleared between levels: " + values.at(1));
      break;
    case GameEvent::RobotCannotProcessUpgradeInvalidUpgrade12:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot process upgrade: "
                                "invalid upgrade choice");
      break;
    case GameEvent::RobotUpgradedAbility13:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " upgraded ability: " + values.at(1));
      break;
    case GameEvent::RobotCannotUpgradeAbilityInSlot14:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot upgrade ability in slot " + values.at(1));
      break;
    case GameEvent::RobotCannotUpgradeAbilityInvalidSlot15:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot upgrade ability: "
                                    "invalid slot");
      break;
    case GameEvent::RobotLearnedAbility16:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " learned ability: " + values.at(1));
      break;
    case GameEvent::RobotCannotLearnAbilityWithId17:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot learn ability with ID " + values.at(1));
      break;
    case GameEvent::RobotCannotLearnAbilityInventoryIs18:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot learn ability: "
                                    "inventory is full");
      break;
    case GameEvent::RobotCannotProcessUpgradeNoPending19:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot process upgrade: "
                                  "no pending upgrades");
      break;
    case GameEvent::RobotCannotUseAbilityInvalidSlot20:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot use ability: invalid slot");
      break;
    case GameEvent::RobotCannotUseAbilityOverloadStatus21:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot use ability: Overload status");
      break;
    case GameEvent::RobotCharacteristicsUpdatedMaxHealthMax22:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " characteristics updated: " + "max health = " + values.at(1) + ", max energy = " + values.at(2) + ", attack = " + values.at(3) + ", pending upgrades = " + values.at(4));
      break;
    case GameEvent::RobotRankIncreasedFromTo23:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " rank increased from " + values.at(1) + " to " + values.at(2));
      break;
    case GameEvent::RobotGainedExperienceTotal24:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " gained " + values.at(1) + " experience. Total: " + values.at(2));
      break;
    case GameEvent::MoveActivatedTrapAt25:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " activated trap at " + values.at(1));
      break;
    case GameEvent::MoveMovedFromTo26:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " moved from " + values.at(1) + " to " + values.at(2));
      break;
    case GameEvent::MoveAtInteractedWithAt27:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " at " + values.at(1) + " interacted with " + values.at(2) + " at " + values.at(3));
      break;
    case GameEvent::MoveCannotInteractWithRobotAt28:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot interact with robot at " + values.at(1));
      break;
    case GameEvent::MoveCannotMoveInsufficientMovementPoints29:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot move: insufficient movement points");
      break;
    case GameEvent::MoveCannotMoveFactoryAt30:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot move: factory at " + values.at(1));
      break;
    case GameEvent::MoveCannotMoveWallAt31:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot move: wall at " + values.at(1));
      break;
    case GameEvent::MoveCannotMoveOutOfMap32:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot move: out of map bounds " + values.at(1));
      break;
    case GameEvent::MoveCannotMoveInvalidDirection33:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot move: invalid direction");
      break;
    case GameEvent::MoveCannotMoveInsufficientEnergy34:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot move: insufficient energy");
      break;
    case GameEvent::MoveCannotMoveMovementBlockedBy35:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot move: movement blocked by status");
      break;
    case GameEvent::MoveCannotMoveRobotIsDead36:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot move: robot is dead");
      break;
    case GameEvent::RobotFactoryFailedToSpawnEnemyAt37:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " failed to spawn Enemy at " + values.at(1));
      break;
    case GameEvent::RobotFactorySpawnedEnemyAt38:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " spawned Enemy at " + values.at(1));
      break;
    case GameEvent::RobotFactoryCannotSpawnNoFreeCells39:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot spawn: no free cells");
      break;
    case GameEvent::AbilityLogCannotUse40:
      logger->Log(LogLevel::kGameError, std::string{} + values.at(0) + " cannot use " + values.at(1) + ": " + values.at(2));
      break;
    case GameEvent::GameSessionActiveModifier41:
      logger->Log(LogLevel::kGameInfo, std::string{} + "Active modifier: " + values.at(0));
      break;
    case GameEvent::GameSessionActiveModifiersNone42:
      logger->Log(LogLevel::kGameInfo, std::string{} + "Active modifiers: None");
      break;
    case GameEvent::AoEAttackReceivedOverloadStatus43:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " received Overload status");
      break;
    case GameEvent::AoEAttackAoeAttackCompletedAffectedRobots44:
      logger->Log(LogLevel::kGameInfo, std::string{} + "AoE Attack completed: affected robots = " + values.at(0) + ", total damage = " + values.at(1) + ", energy spent = " + values.at(2));
      break;
    case GameEvent::AoEAttackAoeAttackHitAtActual45:
      logger->Log(LogLevel::kGameInfo, std::string{} + "AoE Attack hit " + values.at(0) + " at (" + values.at(1) + ", " + values.at(2) + "), actual damage: " + values.at(3) + ", health: " + values.at(4) + " -> " + values.at(5));
      break;
    case GameEvent::AoEAttackUsedAoeAttackAtRadius46:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " used AoE Attack at (" + values.at(1) + ", " + values.at(2) + "), radius: " + values.at(3) + ", damage: " + values.at(4));
      break;
    case GameEvent::RangeAttackAtReceivedBurningStatus47:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " at (" + values.at(1) + ", " + values.at(2) + ") received Burning status");
      break;
    case GameEvent::RangeAttackUsedFromOnAtActual48:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " used " + values.at(1) + " from (" + values.at(2) + ", " + values.at(3) + ") on " + values.at(4) + " at (" + values.at(5) + ", " + values.at(6) + "), actual damage: " + values.at(7) + ", health: " + values.at(8) + " -> " + values.at(9) + ", energy spent: " + values.at(10));
      break;
    case GameEvent::HealingReceivedShieldStatusFromExcess49:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " received Shield status from excess healing: " + values.at(1));
      break;
    case GameEvent::HealingUsedHealingRestoredHealthHealth50:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " used Healing: restored " + values.at(1) + " health, health: " + values.at(2) + " -> " + values.at(3) + ", energy spent: " + values.at(4));
      break;
    case GameEvent::TeleportationUsedTeleportationFromToEnergy51:
      logger->Log(LogLevel::kGameInfo, std::string{} + values.at(0) + " used Teleportation from (" + values.at(1) + ", " + values.at(2) + ") to (" + values.at(3) + ", " + values.at(4) + "), energy spent: " + values.at(5));
      break;
  }
}
