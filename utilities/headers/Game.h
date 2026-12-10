#ifndef GAME_H
#define GAME_H

#include <memory>
#include <vector>

#include "../../abilities/Ability.h"
#include "Map.h"
#include "Move.h"
#include "UpgradeChoice.h"

class Robot;
class RobotFactory;

enum class GameState { kInProgress, kPlayerWon, kPlayerLost };

class Game {
 public:
  Game(int map_width, int map_height);
  std::unique_ptr<Robot> ExtractPlayer();

  bool ReplacePlayer(std::unique_ptr<Robot>& player);
  bool AddPlayerRobot(int x, int y);
  bool AddEnemyRobot(int x, int y);
  bool AddFactory(int x, int y, int spawn_interval);

  bool PlayerMove(Direction direction);

  Map& GetMap();
  const Map& GetMap() const;
  const Robot* GetPlayer() const;
  int GetPlayerPendingUpgrades() const;
  const std::vector<Robot*>& GetEnemies() const;
  GameState GetState() const;
  int GetMoveCount() const;
  bool AddAbilityToPlayer(int ability_id);
  bool PlayerUseAbility(int slot_index, const AbilityTarget& target);
  bool PlayerProcessUpgrade(UpgradeChoice choice, int selection);
  void ProcessStartTurn();

 private:
  static constexpr int kEnergyRegenPerTurn = 5;
  void EndMove();
  void EnemyMove();
  void CleanupDeadRobots();
  void CheckGameState();
  Map map_;
  Robot* player_;
  GameState state_;
  int moves_count_;
};

#endif