#ifndef GAME_H
#define GAME_H

#include <istream>
#include <memory>
#include <ostream>
#include <random>
#include <string>
#include <vector>

#include "../../abilities/Ability.h"
#include "DifficultySettings.h"
#include "GameModifiers.h"
#include "LogLevel.h"
#include "Map.h"
#include "Move.h"
#include "UpgradeChoice.h"

class Robot;
class RobotFactory;
class ILogger;

enum class GameState { kInProgress, kPlayerWon, kPlayerLost };

class Game {
  friend class Serializer;
  friend class Deserializer;
 public:
  Game(int map_width, int map_height,
       Difficulty difficulty = Difficulty::kNormal);
  std::unique_ptr<Robot> ExtractPlayer();

  bool ReplacePlayer(std::unique_ptr<Robot>& player);
  bool AddPlayerRobot(int x, int y);
  bool AddEnemyRobot(int x, int y, int ability_id = 2);
  bool AddFactory(int x, int y, int spawn_interval, int ability_id = -1);

  bool PlayerMove(Direction direction);
  void SetModifiers(const GameModifiers& modifiers);
  const GameModifiers& GetModifiers() const;
  bool HasModifier(GameModifier modifier) const;
  void SetLogger(const ILogger* logger);

  const ILogger* GetLogger() const;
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

  static std::unique_ptr<Game> Deserialize(std::istream& in, int version = 5);
  bool TransferPlayerTo(Game& next_game);
  Difficulty GetDifficulty() const;
  bool IsAbilityUsedThisTurn() const;
  bool IsTurnStarted() const;

 private:
  Game(Map&& map, Difficulty difficulty);
  void EndMove();
  void EnemyMove();
  void CleanupDeadRobots();
  void CheckGameState();
  DifficultySettings difficulty_settings_;
  GameModifiers modifiers_;
  bool ability_used_this_turn_ = false;
  bool turn_started_ = false;
  std::mt19937 status_generator_{std::random_device{}()};
  Map map_;
  Robot* player_;
  GameState state_;
  int moves_count_;
  static constexpr int kEnemyEnergyRegenPerTurn = 5;
  Move move_;
  void ApplyRandomStatus();
  const ILogger* logger_ = nullptr;
};

#endif