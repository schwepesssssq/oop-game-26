#ifndef ROBOT_H
#define ROBOT_H
#include <istream>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "../../Inventory.h"
#include "../../statuses/Status.h"
#include "LogLevel.h"
#include "UpgradeChoice.h"

enum class Team {
  kPlayer,
  kEnemy,
};

class Map;
class Map;
class ILogger;

class Robot {
 public:
  Robot(int max_health, int max_energy, int attack, int speed, Team team, int x,
        int y);
  Robot();

  int GetHealth() const;
  int GetMaxHealth() const;
  int GetEnergy() const;
  int GetMaxEnergy() const;
  int GetAttack() const;
  int GetCurrentExperience() const;
  int GetExperienceToRankUp() const;
  int GetRank() const;
  int GetSpeed() const;
  Team GetTeam() const;
  int GetPosX() const;
  int GetPosY() const;
  int GetVisionRadius() const;
  int GetPendingUpgrades() const;
  Inventory& GetInventory() { return inventory_; }
  void SetLogger(const ILogger* logger);
  const ILogger* GetLogger() const;
  bool TakeDamage(int damage_points);
  bool Heal(int health_points);
  bool RestoreEnergy(int energy_points);
  bool ConsumeEnergy(int energy_points);
  bool AddExperience(int experience_points);
  void SetPosition(int x, int y);
  void SetVisionRadius(int radius);
  bool AddAbility(int spell_id);
  bool UseAbility(int slot_index, Map& map, const AbilityTarget& target);

  bool IsEnemyWith(const Robot& other) const;

  bool Interact(Robot& target);
  void PrepareForNextLevel(bool keep_statuses = false);
  int GetMovePoints() const;
  void ResetMovePoints();
  bool UseMovePoints(int amount);
  const Inventory& GetInventory() const { return inventory_; }
  bool UpgradeAbility(int slot_index);
  bool HasPendingUpgrade() const { return pending_upgrades_ > 0; }
  bool ProcessUpgrade(UpgradeChoice choice, int selection);

  void AddStatus(std::unique_ptr<Status> status);
  void ProcessStatusesStart();
  void ProcessStatusesEnd();

  bool CanMove() const;
  bool CanUseAbility() const;
  void RemoveStatus(const std::string& name);
  void ApplyDamage(int damage);
  void Serialize(std::ostream& out) const;

  static std::unique_ptr<Robot> Deserialize(std::istream& in);

 private:
  void CheckRankUp();
  std::vector<std::unique_ptr<Status>> statuses_;

  int max_health_;
  int health_;
  int max_energy_;
  int energy_;
  int attack_;
  int speed_;
  Team team_;
  int current_experience_;
  int experience_to_rank_up_;
  int rank_;
  int position_x_;
  int position_y_;
  int move_points_;
  int vision_radius_;
  Inventory inventory_;
  int pending_upgrades_ = 0;
  const ILogger* logger_ = nullptr;

  void Log(LogLevel level, const std::string& message) const;

  std::string GetRobotName() const;
};

#endif