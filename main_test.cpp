// g++ -std=c++20 -Iutilities/headers -I. -Istatuses -Iabilities utilities/*.cpp
// statuses/*.cpp abilities/*.cpp main_test.cpp -o run_tests

#include <cassert>
#include <iostream>
#include <memory>
#include <sstream>
#include <utility>
#include <vector>

#include "AbilityFactory.h"
#include "Inventory.h"
#include "abilities/AoEAttack.h"
#include "abilities/Healing.h"
#include "abilities/RangeAttack.h"
#include "abilities/Teleportation.h"
#include "statuses/BurningStatus.h"
#include "statuses/OverloadStatus.h"
#include "statuses/ShieldStatus.h"
#include "statuses/SlowStatus.h"
#include "utilities/headers/Cell.h"
#include "utilities/headers/Game.h"
#include "utilities/headers/Map.h"
#include "utilities/headers/Move.h"
#include "utilities/headers/Robot.h"
#include "utilities/headers/RobotFactory.h"

#define TEST_CASE(name) void name()
#define REQUIRE(condition)                                                  \
  if (!(condition)) {                                                       \
    std::cerr << "FAIL: " << #condition << " at line " << __LINE__ << "\n"; \
    std::exit(1);                                                           \
  } else {                                                                  \
    std::cout << "PASS: " << #condition << "\n";                            \
  }

TEST_CASE(TestClassRobot) {
  std::cout << "\nTesting Class: Robot\n";

  Robot player(100, 100, 20, 2, Team::kPlayer, 0, 0);
  Robot enemy(30, 50, 10, 1, Team::kEnemy, 1, 0);

  player.TakeDamage(40);
  REQUIRE(player.GetHealth() == 60);

  player.Heal(100);
  REQUIRE(player.GetHealth() == 100);

  REQUIRE(player.IsEnemyWith(enemy) == true);

  bool action_result = player.Interact(enemy);
  REQUIRE(action_result == true);
  REQUIRE(enemy.GetHealth() == 10);

  player.AddExperience(15);
  REQUIRE(player.GetRank() == 2);
  REQUIRE(player.GetMaxHealth() == 110);
}

TEST_CASE(TestClassCell) {
  std::cout << "\nTesting Class: Cell\n";

  Cell cell(CellType::kFree, 1);

  REQUIRE(cell.IsVisible() == false);

  cell.SetVisible(true);
  REQUIRE(cell.IsVisible() == true);

  cell.SetVisible(false);
  REQUIRE(cell.IsVisible() == false);

  cell.SetDiscovered(true);
  REQUIRE(cell.IsDiscovered() == true);

  REQUIRE(cell.HasTraps() == false);
  cell.AddTrapStatus(std::make_unique<SlowStatus>(1));
  REQUIRE(cell.HasTraps() == true);

  auto trap = cell.PopRandomTrapStatus();
  REQUIRE(trap != nullptr);
  REQUIRE(trap->GetName() == "Slow");
  REQUIRE(cell.HasTraps() == false);
}

TEST_CASE(TestClassMap) {
  std::cout << "\nTesting Class: Map\n";

  Map map(10, 10);

  REQUIRE(map.GetWidth() == 10);
  REQUIRE(map.GetHeight() == 10);

  REQUIRE(map.IsValidPosition(0, 0) == true);
  REQUIRE(map.IsValidPosition(9, 9) == true);
  REQUIRE(map.IsValidPosition(-1, 5) == false);
  REQUIRE(map.IsValidPosition(10, 10) == false);

  Cell* cell_near = map.GetCell(5, 5);
  Cell* cell_far = map.GetCell(0, 0);

  REQUIRE(cell_near->IsVisible() == false);

  map.UpdateVisibility(5, 5, 2);

  REQUIRE(cell_near->IsVisible() == true);
  REQUIRE(cell_far->IsVisible() == false);

  auto test_robot =
      std::make_unique<Robot>(100, 100, 10, 1, Team::kPlayer, 3, 3);

  map.AddRobot(std::move(test_robot));

  REQUIRE(map.IsCellWalkable(3, 3) == false);
}

TEST_CASE(TestExtractRobot) {
  Map map(10, 10);

  auto owned_robot =
      std::make_unique<Robot>(100, 100, 10, 2, Team::kPlayer, 3, 3);

  Robot* robot = owned_robot.get();

  map.AddRobot(std::move(owned_robot));

  REQUIRE(map.GetRobots().size() == 1);

  robot->TakeDamage(30);
  robot->AddExperience(5);
  robot->AddAbility(0);

  auto extracted = map.ExtractRobot(robot);

  REQUIRE(extracted != nullptr);
  REQUIRE(extracted.get() == robot);

  REQUIRE(map.GetRobots().empty());
  REQUIRE(map.IsCellWalkable(3, 3) == true);

  REQUIRE(extracted->GetHealth() == 70);
  REQUIRE(extracted->GetCurrentExperience() == 5);
  REQUIRE(extracted->GetInventory().GetInventorySize() == 1);

  Map next_map(10, 10);

  extracted->SetPosition(0, 0);

  next_map.AddRobot(std::move(extracted));

  REQUIRE(next_map.GetRobots().size() == 1);
  REQUIRE(next_map.GetRobots().front() == robot);
  REQUIRE(robot->GetHealth() == 70);
}

TEST_CASE(TestClassRobotFactory) {
  std::cout << "\nTesting Class: RobotFactory\n";

  Game game(15, 15);
  RobotFactory factory(8, 8, 2);

  REQUIRE((game.GetMap().GetRobots().size()) == 0);

  factory.UpdateAndTrySpawn(game);
  REQUIRE((game.GetMap().GetRobots().size()) == 0);

  factory.UpdateAndTrySpawn(game);
  REQUIRE((game.GetMap().GetRobots().size()) == 1);
}

TEST_CASE(TestClassMove) {
  std::cout << "\nTesting Class: Move\n";

  Map map(10, 10);

  auto owned_robot =
      std::make_unique<Robot>(100, 100, 10, 2, Team::kPlayer, 0, 0);

  Robot* robot = owned_robot.get();

  map.AddRobot(std::move(owned_robot));

  Cell* target_cell = map.GetCell(1, 0);

  target_cell->SetCellType(CellType::kFree);
  target_cell->SetMoveCost(1);

  robot->ResetMovePoints();

  bool move_success = Move::TryToMove(*robot, Direction::kRight, map);

  REQUIRE(move_success == true);
  REQUIRE(robot->GetPosX() == 1);
  REQUIRE(robot->GetPosY() == 0);
  REQUIRE(map.IsCellWalkable(1, 0) == false);
}

TEST_CASE(TestClassGame) {
  std::cout << "\nTesting Class: Game\n";

  Game game(10, 10);

  REQUIRE(game.GetState() == GameState::kInProgress);

  game.AddPlayerRobot(0, 0);
  game.AddEnemyRobot(1, 0);

  REQUIRE(game.GetPlayer() != nullptr);
  REQUIRE((game.GetMap().GetRobots().size() - 1) == 1);
}

// ==========================================
// Тесты для л/р №2
// ==========================================

TEST_CASE(TestInventoryAndAbilities) {
  std::cout << "\nTesting Class: Inventory & Abilities\n";

  Robot player(100, 100, 10, 2, Team::kPlayer, 0, 0);

  REQUIRE(player.GetInventory().GetInventorySize() == 0);

  player.AddAbility(0);
  REQUIRE(player.GetInventory().GetInventorySize() == 1);
  REQUIRE(player.GetInventory().GetAbility(0)->GetName() == "AoE Attack");

  player.AddAbility(0);
  REQUIRE(player.GetInventory().GetInventorySize() == 1);

  player.AddAbility(1);
  player.AddAbility(2);
  player.AddAbility(3);
  REQUIRE(player.GetInventory().GetInventorySize() == 4);

  player.AddAbility(4);
  REQUIRE(player.GetInventory().GetInventorySize() == 4);
}

TEST_CASE(TestAbilityUpgrade) {
  std::cout << "\nTesting Ability Upgrade\n";

  Robot player(100, 100, 10, 2, Team::kPlayer, 0, 0);
  player.AddAbility(2);

  player.UpgradeAbility(0);

  player.AddExperience(15);
  REQUIRE(player.GetRank() == 2);
  REQUIRE(player.HasPendingUpgrade() == true);
}

TEST_CASE(TestStatuses) {
  std::cout << "\nTesting Statuses\n";

  Robot player(100, 100, 10, 2, Team::kPlayer, 0, 0);

  // 1. Щит
  player.AddStatus(std::make_unique<ShieldStatus>(20));
  player.ApplyDamage(15);
  REQUIRE(player.GetHealth() == 100);

  player.ApplyDamage(10);
  REQUIRE(player.GetHealth() == 95);

  // 2. Замедление
  player.AddStatus(std::make_unique<SlowStatus>(1));
  REQUIRE(player.CanMove() == false);

  // 3. Перегрузка
  player.AddStatus(std::make_unique<OverloadStatus>());
  REQUIRE(player.CanUseAbility() == false);

  // 4. Горение (наносит урон в начале хода)
  player.AddStatus(std::make_unique<BurningStatus>(2, 5));
  player.ProcessStatusesStart();  // Должно снять 5 HP
  REQUIRE(player.GetHealth() == 90);
}

int main() {
  std::cout << "RUNNING ALL CLASSES UNIT TESTS\n";

  TestClassRobot();
  TestClassCell();
  TestClassMap();
  TestClassRobotFactory();
  TestClassMove();
  TestClassGame();

  TestInventoryAndAbilities();
  TestAbilityUpgrade();
  TestStatuses();

  std::cout << "\nALL UNIT TESTS PASSED SUCCESSFULLY!\n";
  return 0;
}

TEST_CASE(TestPlayerLevelTransition) {
  Game first_level(10, 10);
  Game second_level(15, 15);

  REQUIRE(first_level.AddPlayerRobot(0, 0));
  REQUIRE(second_level.AddPlayerRobot(5, 5));

  auto player = first_level.ExtractPlayer();

  REQUIRE(player != nullptr);
  REQUIRE(first_level.GetPlayer() == nullptr);
  REQUIRE(first_level.GetMap().GetRobots().empty());

  player->AddExperience(25);
  player->TakeDamage(30);
  player->ConsumeEnergy(40);

  REQUIRE(player->AddAbility(0));
  REQUIRE(player->AddAbility(1));
  REQUIRE(player->UpgradeAbility(0));

  player->UseMovePoints(1);

  int health = player->GetHealth();
  int rank = player->GetRank();
  int experience = player->GetCurrentExperience();
  int pending_upgrades = player->GetPendingUpgrades();

  Robot* original_player = player.get();

  REQUIRE(second_level.ReplacePlayer(player));

  REQUIRE(player == nullptr);

  const Robot* transferred_player = second_level.GetPlayer();

  REQUIRE(transferred_player == original_player);

  REQUIRE(transferred_player->GetHealth() == health);
  REQUIRE(transferred_player->GetRank() == rank);

  REQUIRE(transferred_player->GetCurrentExperience() == experience);

  REQUIRE(transferred_player->GetPendingUpgrades() == pending_upgrades);

  REQUIRE(transferred_player->GetEnergy() ==
          transferred_player->GetMaxEnergy());

  REQUIRE(transferred_player->GetMovePoints() ==
          transferred_player->GetSpeed());

  REQUIRE(transferred_player->GetPosX() == 5);
  REQUIRE(transferred_player->GetPosY() == 5);

  REQUIRE(transferred_player->GetInventory().GetInventorySize() == 2);

  REQUIRE(second_level.GetMap().GetRobots().size() == 1);
}

TEST_CASE(TestAbilitySerialization) {
  std::ostringstream out;

  AoEAttack aoe;
  aoe.UpgradeAbility();
  aoe.Serialize(out);

  RangeAttack range;
  range.UpgradeAbility();
  range.Serialize(out);

  Healing healing;
  healing.UpgradeAbility();
  healing.Serialize(out);

  Teleportation teleport;
  teleport.UpgradeAbility();
  teleport.Serialize(out);

  REQUIRE(out.str() ==
          "0 2 25\n"
          "1 3 30\n"
          "2 35\n"
          "3 5 15\n");
}

TEST_CASE(TestStatusSerialization) {
  std::ostringstream out;

  BurningStatus burning(3, 5);
  burning.Serialize(out);

  OverloadStatus overload;
  overload.Serialize(out);

  ShieldStatus shield(20);
  shield.ModifyDamage(5);
  shield.Serialize(out);

  SlowStatus slow(2);
  slow.Serialize(out);

  REQUIRE(out.str() ==
          "Burning 3 5\n"
          "Overload\n"
          "Shield 15\n"
          "Slow 2\n");
}

TEST_CASE(TestAbilityDeserialization) {
  AbilityFactory factory;

  Teleportation original;

  original.UpgradeAbility();
  original.UpgradeAbility();

  std::ostringstream saved;
  original.Serialize(saved);

  REQUIRE(saved.str() == "3 5 10\n");

  std::istringstream input(saved.str());

  auto restored = factory.Deserialize(input);

  REQUIRE(restored != nullptr);
  REQUIRE(restored->GetId() == 3);

  std::ostringstream result;
  restored->Serialize(result);

  REQUIRE(result.str() == saved.str());
}