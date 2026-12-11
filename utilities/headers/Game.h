#ifndef GAME_H
#define GAME_H

#include <istream>
#include <memory>
#include <ostream>
#include <vector>

#include "../../abilities/Ability.h"
#include "DifficultySettings.h"
#include "Map.h"
#include "Move.h"
#include "UpgradeChoice.h"

class Robot;
class RobotFactory;

enum class GameState { kInProgress, kPlayerWon, kPlayerLost };

class Game {
 public:
  Game(int map_width, int map_height,
       Difficulty difficulty = Difficulty::kNormal);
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
  void Serialize(std::ostream& out) const;

  static std::unique_ptr<Game> Deserialize(std::istream& in);
  bool TransferPlayerTo(Game& next_game);
  Difficulty GetDifficulty() const;

 private:
  Game(Map&& map, Difficulty difficulty);
  void EndMove();
  void EnemyMove();
  void CleanupDeadRobots();
  void CheckGameState();
  DifficultySettings difficulty_settings_;
  Map map_;
  Robot* player_;
  GameState state_;
  int moves_count_;
  static constexpr int kEnemyEnergyRegenPerTurn = 5;
  Move move_;
};

#endif