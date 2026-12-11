// g++ -std=c++20 -Iutilities/headers -I. -Istatuses -Iabilities utilities/*.cpp
// statuses/*.cpp abilities/*.cpp main_test.cpp -o run_tests

#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "AbilityFactory.h"
#include "Cell.h"
#include "DifficultySettings.h"
#include "Game.h"
#include "GameSession.h"
#include "Inventory.h"
#include "Map.h"
#include "RandomLevelGenerator.h"
#include "RobotFactory.h"
#include "SaveSystem.h"
#include "StatusFactory.h"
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

  Move move;

  bool move_success =
      move.TryToMove(*robot, Direction::kRight, map) == MoveResult::kMoved;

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

TEST_CASE(TestStatusDeserialization) {
  StatusFactory factory;

  std::string saved =
      "Burning 3 5\n"
      "Overload\n"
      "Shield 15\n"
      "Slow 2\n";

  std::istringstream input(saved);
  std::ostringstream output;

  for (int i = 0; i < 4; ++i) {
    auto status = factory.Deserialize(input);

    REQUIRE(status != nullptr);

    status->Serialize(output);
  }

  REQUIRE(output.str() == saved);
}

TEST_CASE(TestInvalidStatusDeserialization) {
  StatusFactory factory;

  auto check_invalid = [&factory](const std::string& data) {
    std::istringstream input(data);
    bool exception_thrown = false;

    try {
      factory.Deserialize(input);
    } catch (const std::runtime_error&) {
      exception_thrown = true;
    }

    REQUIRE(exception_thrown);
  };

  check_invalid("Unknown");
  check_invalid("Burning 3 -5");
  check_invalid("Shield -10");
  check_invalid("Slow -2");
  check_invalid("Burning 3");
}

TEST_CASE(TestInventorySerialization) {
  Inventory original;

  original.AddAbility(std::make_unique<AoEAttack>());

  auto teleport = std::make_unique<Teleportation>();

  teleport->UpgradeAbility();
  teleport->UpgradeAbility();

  original.AddAbility(std::move(teleport));

  std::ostringstream saved;
  original.Serialize(saved);

  REQUIRE(saved.str() ==
          "2\n"
          "0 1 25\n"
          "3 5 10\n");

  Inventory restored;

  std::istringstream input(saved.str());
  restored.Deserialize(input);

  REQUIRE(restored.GetInventorySize() == 2);
  REQUIRE(restored.GetAbility(0)->GetId() == 0);
  REQUIRE(restored.GetAbility(1)->GetId() == 3);

  std::ostringstream result;
  restored.Serialize(result);

  REQUIRE(result.str() == saved.str());
}

TEST_CASE(TestInventoryInvalidLoad) {
  Inventory inventory;

  inventory.AddAbility(std::make_unique<Healing>());

  std::ostringstream before;
  inventory.Serialize(before);

  std::istringstream invalid(
      "2\n"
      "0 1 25\n"
      "99\n");

  bool exception_thrown = false;

  try {
    inventory.Deserialize(invalid);
  } catch (const std::runtime_error&) {
    exception_thrown = true;
  }

  REQUIRE(exception_thrown);

  std::ostringstream after;
  inventory.Serialize(after);

  REQUIRE(before.str() == after.str());
}

TEST_CASE(TestRobotSerialization) {
  Robot original(100, 100, 15, 2, Team::kPlayer, 4, 6);

  original.AddAbility(0);
  original.AddAbility(3);

  original.AddExperience(25);

  original.ProcessUpgrade(UpgradeChoice::kUpgradeAbility, 1);

  original.TakeDamage(25);
  original.ConsumeEnergy(50);
  original.UseMovePoints(1);

  original.AddStatus(std::make_unique<BurningStatus>(3, 5));

  original.AddStatus(std::make_unique<ShieldStatus>(15));

  std::ostringstream saved;
  original.Serialize(saved);

  std::istringstream input(saved.str());

  auto restored = Robot::Deserialize(input);

  REQUIRE(restored != nullptr);
  REQUIRE(restored->GetRank() == 3);
  REQUIRE(restored->GetCurrentExperience() == 25);
  REQUIRE(restored->GetMaxHealth() == 120);
  REQUIRE(restored->GetHealth() == 95);
  REQUIRE(restored->GetEnergy() == 70);
  REQUIRE(restored->GetAttack() == 17);
  REQUIRE(restored->GetMovePoints() == 1);
  REQUIRE(restored->GetPendingUpgrades() == 1);
  REQUIRE(restored->GetPosX() == 4);
  REQUIRE(restored->GetPosY() == 6);
  REQUIRE(restored->GetInventory().GetInventorySize() == 2);

  std::ostringstream result;
  restored->Serialize(result);

  REQUIRE(result.str() == saved.str());
}

TEST_CASE(TestCellSerialization) {
  Cell original(CellType::kFree, 2);

  original.SetDiscovered(true);
  original.SetVisible(false);

  original.AddTrapStatus(std::make_unique<SlowStatus>(1));

  original.AddTrapStatus(std::make_unique<BurningStatus>(3, 5));

  std::ostringstream saved;
  original.Serialize(saved);

  std::istringstream input(saved.str());

  Cell restored = Cell::Deserialize(input);

  REQUIRE(restored.GetCellType() == CellType::kFree);
  REQUIRE(restored.GetMoveCost() == 2);
  REQUIRE(restored.IsDiscovered());
  REQUIRE(!restored.IsVisible());
  REQUIRE(restored.HasTraps());

  std::ostringstream result;
  restored.Serialize(result);

  REQUIRE(result.str() == saved.str());
}

TEST_CASE(TestInvalidCellDeserialization) {
  auto check_invalid = [](const std::string& data) {
    std::istringstream input(data);

    bool exception_thrown = false;

    try {
      Cell::Deserialize(input);
    } catch (const std::runtime_error&) {
      exception_thrown = true;
    }

    REQUIRE(exception_thrown);
  };

  // Неизвестный тип клетки
  check_invalid("CELL\n99 1 0 0\n0\nEND_CELL\n");

  // Отрицательная стоимость перемещения
  check_invalid("CELL\n1 -5 0 0\n0\nEND_CELL\n");

  // Видимая, но неисследованная клетка
  check_invalid("CELL\n1 1 0 1\n0\nEND_CELL\n");

  // Отрицательное количество ловушек
  check_invalid("CELL\n1 1 0 0\n-1\nEND_CELL\n");

  // Неизвестный тип ловушки
  check_invalid("CELL\n1 1 0 0\n1\nUnknown\nEND_CELL\n");

  // Отсутствует маркер конца
  check_invalid("CELL\n1 1 0 0\n0\n");
}

TEST_CASE(TestRobotFactorySerialization) {
  std::istringstream input(
      "FACTORY\n"
      "6 4\n"
      "10 7\n"
      "END_FACTORY\n");

  auto factory = RobotFactory::Deserialize(input);

  REQUIRE(factory != nullptr);
  REQUIRE(factory->GetPosX() == 6);
  REQUIRE(factory->GetPosY() == 4);
  REQUIRE(factory->GetSpawnInterval() == 10);
  REQUIRE(factory->GetMoveCount() == 7);

  std::ostringstream saved;
  factory->Serialize(saved);

  REQUIRE(saved.str() ==
          "FACTORY\n"
          "6 4\n"
          "10 7\n"
          "END_FACTORY\n");
}

TEST_CASE(TestInvalidRobotFactoryDeserialization) {
  auto check_invalid = [](const std::string& data) {
    std::istringstream input(data);

    bool exception_thrown = false;

    try {
      RobotFactory::Deserialize(input);
    } catch (const std::runtime_error&) {
      exception_thrown = true;
    }

    REQUIRE(exception_thrown);
  };

  // Отрицательные координаты
  check_invalid("FACTORY\n-1 4\n10 7\nEND_FACTORY\n");

  // Нулевой интервал
  check_invalid("FACTORY\n6 4\n0 0\nEND_FACTORY\n");

  // Отрицательный счётчик
  check_invalid("FACTORY\n6 4\n10 -1\nEND_FACTORY\n");

  // Счётчик равен интервалу
  check_invalid("FACTORY\n6 4\n10 10\nEND_FACTORY\n");

  // Счётчик превышает интервал
  check_invalid("FACTORY\n6 4\n10 15\nEND_FACTORY\n");

  // Незавершённая запись
  check_invalid("FACTORY\n6 4\n10 7\n");
}

TEST_CASE(TestMapSerialization) {
  Map original(10, 10);

  original.GetCell(2, 3)->SetCellType(CellType::kWall);

  original.GetCell(4, 5)->SetMoveCost(2);

  original.GetCell(4, 5)->AddTrapStatus(std::make_unique<SlowStatus>(2));

  auto player = std::make_unique<Robot>(100, 100, 15, 2, Team::kPlayer, 0, 0);

  player->AddAbility(0);

  original.AddRobot(std::move(player));

  auto enemy = std::make_unique<Robot>(100, 100, 10, 1, Team::kEnemy, 8, 8);

  original.AddRobot(std::move(enemy));

  auto factory = std::make_unique<RobotFactory>(6, 6, 10);

  original.AddFactory(std::move(factory));

  for (int y = 6; y < 8; ++y) {
    for (int x = 6; x < 8; ++x) {
      original.GetCell(x, y)->SetCellType(CellType::kFactory);
    }
  }

  original.UpdateVisibility(0, 0, 5);

  std::ostringstream saved;
  original.Serialize(saved);

  std::istringstream input(saved.str());

  Map restored = Map::Deserialize(input);

  REQUIRE(restored.GetWidth() == 10);
  REQUIRE(restored.GetHeight() == 10);
  REQUIRE(restored.GetRobots().size() == 2);
  REQUIRE(restored.GetFactories().size() == 1);

  REQUIRE(restored.GetCell(2, 3)->GetCellType() == CellType::kWall);

  REQUIRE(restored.GetCell(4, 5)->GetMoveCost() == 2);
  REQUIRE(restored.GetCell(4, 5)->HasTraps());

  std::ostringstream result;
  restored.Serialize(result);

  REQUIRE(result.str() == saved.str());
}

TEST_CASE(TestGameSerialization) {
  Game original(10, 10);

  REQUIRE(original.AddPlayerRobot(0, 0));
  REQUIRE(original.AddEnemyRobot(8, 8));
  REQUIRE(original.AddFactory(5, 5, 10));

  REQUIRE(original.AddAbilityToPlayer(0));
  REQUIRE(original.AddAbilityToPlayer(3));

  original.PlayerMove(Direction::kRight);

  std::ostringstream saved;
  original.Serialize(saved);

  std::istringstream input(saved.str());

  auto restored = Game::Deserialize(input);

  REQUIRE(restored != nullptr);
  REQUIRE(restored->GetPlayer() != nullptr);

  REQUIRE(restored->GetState() == original.GetState());

  REQUIRE(restored->GetMoveCount() == original.GetMoveCount());

  REQUIRE(restored->GetPlayer()->GetHealth() ==
          original.GetPlayer()->GetHealth());

  REQUIRE(restored->GetPlayer()->GetEnergy() ==
          original.GetPlayer()->GetEnergy());

  REQUIRE(restored->GetPlayer()->GetPosX() == original.GetPlayer()->GetPosX());

  REQUIRE(restored->GetPlayer()->GetPosY() == original.GetPlayer()->GetPosY());

  REQUIRE(restored->GetMap().GetRobots().size() == 2);
  REQUIRE(restored->GetMap().GetFactories().size() == 1);

  std::ostringstream result;
  restored->Serialize(result);

  REQUIRE(result.str() == saved.str());
}

TEST_CASE(TestGamePlayerPointer) {
  Game original(10, 10);

  REQUIRE(original.AddPlayerRobot(0, 0));
  REQUIRE(original.AddEnemyRobot(8, 8));

  std::ostringstream saved;
  original.Serialize(saved);

  std::istringstream input(saved.str());

  auto restored = Game::Deserialize(input);

  const Robot* player = restored->GetPlayer();

  REQUIRE(player != nullptr);
  REQUIRE(player->GetTeam() == Team::kPlayer);

  bool player_found = false;

  for (const Robot* robot : restored->GetMap().GetRobots()) {
    if (robot == player) {
      player_found = true;
      break;
    }
  }

  REQUIRE(player_found);
}

TEST_CASE(TestInvalidGameDeserialization) {
  auto check_invalid = [](const std::string& data) {
    std::istringstream input(data);

    bool exception_thrown = false;

    try {
      Game::Deserialize(input);
    } catch (const std::runtime_error&) {
      exception_thrown = true;
    }

    REQUIRE(exception_thrown);
  };

  // Неизвестное состояние игры
  check_invalid("GAME\n99 1 1\n");

  // Отрицательное количество ходов
  check_invalid("GAME\n0 -5 1\n");

  // Нулевой номер хода
  check_invalid("GAME\n0 0 1\n");

  // Отсутствует карта
  check_invalid("GAME\n0 1 1\nEND_GAME\n");

  // Незавершённое сохранение
  check_invalid("GAME\n0 1 1\nMAP\n");

  // Отрицательный идентификатор сложности
  check_invalid("GAME\n0 1 -1\n");

  // Неизвестная сложность
  check_invalid("GAME\n0 1 3\n");

  // Некорректный тип сложности
  check_invalid("GAME\n0 1 abc\n");

  // Отсутствует сложность
  check_invalid("GAME\n0 1\n");
}

TEST_CASE(TestGameSessionModes) {
  GameSession<FileLevelGenerator, 3> fixed;
  GameSession<RandomLevelGenerator, 5> random;
  GameSession<RandomLevelGenerator, 0> infinite;

  REQUIRE(fixed.GetMode() == GameMode::kFixed);
  REQUIRE(random.GetMode() == GameMode::kRandom);
  REQUIRE(infinite.GetMode() == GameMode::kInfinite);

  REQUIRE(fixed.GetModeName() == "FIXED");
  REQUIRE(random.GetModeName() == "RANDOM");
  REQUIRE(infinite.GetModeName() == "INFINITE");

  REQUIRE(infinite.IsInfinite());
}

TEST_CASE(TestGameSessionSerialization) {
  GameSession<RandomLevelGenerator, 5> original;

  original.StartNewGame();

  std::ostringstream saved;
  original.Serialize(saved);

  GameSession<RandomLevelGenerator, 5> restored;

  std::istringstream input(saved.str());

  restored.Deserialize(input);

  REQUIRE(restored.GetCurrentLevel() == 1);
  REQUIRE(restored.GetLevelCount() == 5);
  REQUIRE(restored.GetMode() == GameMode::kRandom);

  std::ostringstream result;
  restored.Serialize(result);

  REQUIRE(result.str() == saved.str());
}

TEST_CASE(TestGameSessionInvalidLoad) {
  GameSession<RandomLevelGenerator, 5> session;

  session.StartNewGame();

  std::ostringstream before;
  session.Serialize(before);

  std::istringstream input(
      "SESSION\n"
      "RANDOM 2 5\n"
      "GAME\n"
      "0 1 2\n"
      "MAP\n");

  bool exception_thrown = false;

  try {
    session.Deserialize(input);
  } catch (const std::runtime_error&) {
    exception_thrown = true;
  }

  REQUIRE(exception_thrown);

  std::ostringstream after;
  session.Serialize(after);

  REQUIRE(before.str() == after.str());
}

TEST_CASE(TestSaveSystem) {
  std::cout << "\nTesting SaveSystem\n";

  const std::string filename = "test_save.txt";

  SaveSystem save_system;

  GameSession<RandomLevelGenerator, 5> original;
  original.StartNewGame();

  save_system.Save(original, filename);

  REQUIRE(std::filesystem::exists(filename));

  REQUIRE(save_system.ReadMode(filename) == GameMode::kRandom);

  GameSession<RandomLevelGenerator, 5> restored;

  save_system.Load(restored, filename);

  std::ostringstream before;
  original.Serialize(before);

  std::ostringstream after;
  restored.Serialize(after);

  REQUIRE(before.str() == after.str());

  std::filesystem::remove(filename);
}

TEST_CASE(TestSaveSystemInvalidFile) {
  std::cout << "\nTesting Invalid Save File\n";

  const std::string filename = "test_invalid_save.txt";

  SaveSystem save_system;

  GameSession<RandomLevelGenerator, 5> session;
  session.StartNewGame();

  std::ostringstream before;
  session.Serialize(before);

  {
    std::ofstream file(filename);

    file << "ROBOT_GAME_SAVE\n"
         << "2\n"
         << "SESSION\n"
         << "RANDOM 2 5\n"
         << "GAME\n"
         << "0 1 2\n"
         << "MAP\n";
  }

  bool exception_thrown = false;

  try {
    save_system.Load(session, filename);
  } catch (const std::runtime_error&) {
    exception_thrown = true;
  }

  REQUIRE(exception_thrown);

  std::ostringstream after;
  session.Serialize(after);

  REQUIRE(before.str() == after.str());

  std::filesystem::remove(filename);
}

TEST_CASE(TestSaveSystemMissingFile) {
  std::cout << "\nTesting Missing Save File\n";

  const std::string filename = "test_missing_save.txt";

  std::filesystem::remove(filename);

  SaveSystem save_system;

  GameSession<RandomLevelGenerator, 5> session;
  session.StartNewGame();

  std::ostringstream before;
  session.Serialize(before);

  bool exception_thrown = false;

  try {
    save_system.Load(session, filename);
  } catch (const std::runtime_error&) {
    exception_thrown = true;
  }

  REQUIRE(exception_thrown);

  std::ostringstream after;
  session.Serialize(after);

  REQUIRE(before.str() == after.str());
}

TEST_CASE(TestTeleportationUpgradeLimit) {
  std::cout << "\nTesting Teleportation Upgrade Limit\n";

  Robot player(100, 100, 15, 2, Team::kPlayer, 0, 0);

  REQUIRE(player.AddAbility(3));

  player.AddExperience(40);

  REQUIRE(player.GetPendingUpgrades() == 4);

  REQUIRE(player.ProcessUpgrade(UpgradeChoice::kUpgradeAbility, 0));

  REQUIRE(player.ProcessUpgrade(UpgradeChoice::kUpgradeAbility, 0));

  REQUIRE(player.ProcessUpgrade(UpgradeChoice::kUpgradeAbility, 0));

  REQUIRE(player.GetPendingUpgrades() == 1);

  std::ostringstream before;
  player.GetInventory().GetAbility(0)->Serialize(before);

  REQUIRE(before.str() == "3 5 5\n");

  REQUIRE(!player.ProcessUpgrade(UpgradeChoice::kUpgradeAbility, 0));

  REQUIRE(player.GetPendingUpgrades() == 1);

  std::ostringstream after;
  player.GetInventory().GetAbility(0)->Serialize(after);

  REQUIRE(before.str() == after.str());
}

TEST_CASE(TestPlayerDeathFromBurning) {
  std::cout << "\nTesting Player Death From Burning\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(8, 8));

  Robot* player = game.GetMap().GetRobots().front();

  player->TakeDamage(95);

  player->AddStatus(std::make_unique<BurningStatus>(3, 10));

  REQUIRE(player->GetHealth() == 5);

  REQUIRE(!game.PlayerMove(Direction::kRight));

  REQUIRE(player->GetHealth() == 0);

  REQUIRE(game.GetState() == GameState::kPlayerLost);
}

TEST_CASE(TestVictoryAfterAbility) {
  std::cout << "\nTesting Victory After Ability\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(1, 0));
  REQUIRE(game.AddAbilityToPlayer(0));

  Robot* enemy = game.GetMap().GetRobots().back();

  enemy->TakeDamage(enemy->GetHealth() - 1);

  REQUIRE(enemy->GetHealth() == 1);

  REQUIRE(game.PlayerUseAbility(0, AbilityTarget{}));

  REQUIRE(game.GetMap().GetRobots().size() == 1);

  REQUIRE(game.GetState() == GameState::kPlayerWon);
}

TEST_CASE(TestSwapRobot) {
  std::cout << "\nTesting Robot Swap\n";

  Map map(10, 10);

  auto original = std::make_unique<Robot>(100, 100, 15, 2, Team::kPlayer, 0, 0);

  Robot* original_ptr = original.get();

  map.AddRobot(std::move(original));

  auto replacement =
      std::make_unique<Robot>(120, 120, 17, 2, Team::kPlayer, 0, 0);

  Robot* replacement_ptr = replacement.get();

  REQUIRE(map.GetRobots().size() == 1);

  REQUIRE(map.SwapRobot(original_ptr, replacement));

  REQUIRE(map.GetRobots().size() == 1);

  REQUIRE(map.GetRobots().front() == replacement_ptr);

  REQUIRE(replacement.get() == original_ptr);

  REQUIRE(replacement->GetHealth() == 100);

  REQUIRE(replacement_ptr->GetHealth() == 120);

  REQUIRE(!map.SwapRobot(original_ptr, replacement));

  REQUIRE(replacement.get() == original_ptr);

  REQUIRE(map.GetRobots().front() == replacement_ptr);
}

TEST_CASE(TestSwapRobotsBetweenMaps) {
  std::cout << "\nTesting Robot Swap Between Maps\n";

  Map first_map(10, 10);
  Map second_map(10, 10);

  auto first_robot =
      std::make_unique<Robot>(100, 100, 15, 2, Team::kPlayer, 0, 0);

  auto second_robot =
      std::make_unique<Robot>(120, 120, 17, 2, Team::kPlayer, 0, 0);

  Robot* first_ptr = first_robot.get();
  Robot* second_ptr = second_robot.get();

  first_map.AddRobot(std::move(first_robot));
  second_map.AddRobot(std::move(second_robot));

  REQUIRE(first_map.SwapRobot(first_ptr, second_map, second_ptr));

  REQUIRE(first_map.GetRobots().size() == 1);
  REQUIRE(second_map.GetRobots().size() == 1);

  REQUIRE(first_map.GetRobots().front() == second_ptr);
  REQUIRE(second_map.GetRobots().front() == first_ptr);

  REQUIRE(!first_map.SwapRobot(first_ptr, second_map, second_ptr));

  REQUIRE(first_map.GetRobots().front() == second_ptr);
  REQUIRE(second_map.GetRobots().front() == first_ptr);
}

TEST_CASE(TestSuccessfulPlayerTransfer) {
  std::cout << "\nTesting Successful Player Transfer\n";

  Game first_level(10, 10);
  Game second_level(10, 10);

  REQUIRE(first_level.AddPlayerRobot(0, 0));
  REQUIRE(first_level.AddEnemyRobot(1, 0));

  REQUIRE(second_level.AddPlayerRobot(5, 5));
  REQUIRE(second_level.AddEnemyRobot(8, 8));

  Robot* player = first_level.GetMap().GetRobots().front();
  Robot* enemy = first_level.GetMap().GetRobots().back();

  const Robot* temporary_player = second_level.GetPlayer();

  REQUIRE(player->AddAbility(0));
  REQUIRE(player->AddAbility(3));

  enemy->TakeDamage(enemy->GetHealth() - 1);

  REQUIRE(first_level.PlayerUseAbility(0, AbilityTarget{}));
  REQUIRE(first_level.GetState() == GameState::kPlayerWon);

  player->AddExperience(25);
  REQUIRE(player->UpgradeAbility(0));

  player->TakeDamage(25);
  player->ConsumeEnergy(30);
  player->UseMovePoints(1);

  player->AddStatus(std::make_unique<SlowStatus>(3));
  player->AddStatus(std::make_unique<OverloadStatus>());
  player->AddStatus(std::make_unique<BurningStatus>(3, 5));

  REQUIRE(!player->CanMove());
  REQUIRE(!player->CanUseAbility());

  int health = player->GetHealth();
  int rank = player->GetRank();
  int experience = player->GetCurrentExperience();
  int pending_upgrades = player->GetPendingUpgrades();

  std::ostringstream inventory_before;
  player->GetInventory().Serialize(inventory_before);

  REQUIRE(first_level.TransferPlayerTo(second_level));

  REQUIRE(second_level.GetPlayer() == player);
  REQUIRE(first_level.GetPlayer() == temporary_player);

  REQUIRE(player->GetHealth() == health);
  REQUIRE(player->GetRank() == rank);
  REQUIRE(player->GetCurrentExperience() == experience);
  REQUIRE(player->GetPendingUpgrades() == pending_upgrades);

  REQUIRE(player->GetEnergy() == player->GetMaxEnergy());
  REQUIRE(player->GetMovePoints() == player->GetSpeed());

  REQUIRE(player->GetPosX() == 5);
  REQUIRE(player->GetPosY() == 5);

  REQUIRE(player->CanMove());
  REQUIRE(player->CanUseAbility());

  player->ProcessStatusesStart();
  REQUIRE(player->GetHealth() == health);

  std::ostringstream inventory_after;
  player->GetInventory().Serialize(inventory_after);

  REQUIRE(inventory_before.str() == inventory_after.str());

  REQUIRE(first_level.GetMap().GetRobots().size() == 1);
  REQUIRE(second_level.GetMap().GetRobots().size() == 2);

  REQUIRE(second_level.GetState() == GameState::kInProgress);
  REQUIRE(second_level.GetMap().GetCell(5, 5)->IsVisible());
}

TEST_CASE(TestFailedPlayerTransfer) {
  std::cout << "\nTesting Failed Player Transfer\n";

  Game first_level(10, 10);
  Game second_level(10, 10);

  REQUIRE(first_level.AddPlayerRobot(0, 0));
  REQUIRE(first_level.AddEnemyRobot(8, 8));

  REQUIRE(second_level.AddPlayerRobot(5, 5));
  REQUIRE(second_level.AddEnemyRobot(9, 9));

  const Robot* first_player = first_level.GetPlayer();
  const Robot* second_player = second_level.GetPlayer();

  std::ostringstream first_before;
  std::ostringstream second_before;

  first_level.Serialize(first_before);
  second_level.Serialize(second_before);

  REQUIRE(!first_level.TransferPlayerTo(second_level));

  REQUIRE(!first_level.TransferPlayerTo(first_level));

  REQUIRE(first_level.GetPlayer() == first_player);
  REQUIRE(second_level.GetPlayer() == second_player);

  std::ostringstream first_after;
  std::ostringstream second_after;

  first_level.Serialize(first_after);
  second_level.Serialize(second_after);

  REQUIRE(first_before.str() == first_after.str());
  REQUIRE(second_before.str() == second_after.str());
}

TEST_CASE(TestGameSessionAdvanceLevel) {
  std::cout << "\nTesting Game Session Advance Level\n";

  GameSession<FileLevelGenerator, 3> session;

  session.StartNewGame();

  REQUIRE(session.GetCurrentLevel() == 1);

  Game& game = session.GetGame();

  const Robot* original_player = game.GetPlayer();

  REQUIRE(original_player != nullptr);
  REQUIRE(!session.AdvanceLevel());
  REQUIRE(session.GetCurrentLevel() == 1);
  REQUIRE(session.GetGame().GetPlayer() == original_player);

  Robot* player = nullptr;

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kPlayer) {
      player = robot;
    } else {
      robot->TakeDamage(robot->GetHealth());
    }
  }

  REQUIRE(player != nullptr);

  player->AddExperience(25);

  REQUIRE(player->AddAbility(3));
  REQUIRE(player->UpgradeAbility(0));

  player->TakeDamage(20);

  REQUIRE(game.PlayerUseAbility(0, AbilityTarget{}));
  REQUIRE(game.GetState() == GameState::kPlayerWon);

  int health = player->GetHealth();
  int rank = player->GetRank();
  int experience = player->GetCurrentExperience();

  std::ostringstream inventory_before;
  player->GetInventory().Serialize(inventory_before);

  REQUIRE(session.AdvanceLevel());

  REQUIRE(session.GetCurrentLevel() == 2);
  REQUIRE(session.GetGame().GetPlayer() == original_player);

  REQUIRE(player->GetHealth() == health);
  REQUIRE(player->GetRank() == rank);
  REQUIRE(player->GetCurrentExperience() == experience);
  REQUIRE(player->GetEnergy() == player->GetMaxEnergy());

  REQUIRE(session.GetGame().GetState() == GameState::kInProgress);

  std::ostringstream inventory_after;
  player->GetInventory().Serialize(inventory_after);

  REQUIRE(inventory_before.str() == inventory_after.str());

  REQUIRE(!session.AdvanceLevel());
  REQUIRE(session.GetCurrentLevel() == 2);
}

TEST_CASE(TestDifficultySettings) {
  std::cout << "\nTesting Difficulty Settings\n";

  DifficultySettings easy(Difficulty::kEasy);
  DifficultySettings normal(Difficulty::kNormal);
  DifficultySettings hard(Difficulty::kHard);

  REQUIRE(easy.GetDifficulty() == Difficulty::kEasy);
  REQUIRE(normal.GetDifficulty() == Difficulty::kNormal);
  REQUIRE(hard.GetDifficulty() == Difficulty::kHard);

  REQUIRE(easy.ModifyEnemyHealth(100) == 75);
  REQUIRE(normal.ModifyEnemyHealth(100) == 100);
  REQUIRE(hard.ModifyEnemyHealth(100) == 150);

  REQUIRE(easy.ModifyEnemyAttack(20) == 15);
  REQUIRE(normal.ModifyEnemyAttack(20) == 20);
  REQUIRE(hard.ModifyEnemyAttack(20) == 30);

  REQUIRE(easy.ModifyFactoryInterval(12) == 18);
  REQUIRE(normal.ModifyFactoryInterval(12) == 12);
  REQUIRE(hard.ModifyFactoryInterval(12) == 9);

  REQUIRE(easy.GetEnergyRegen() == 10);
  REQUIRE(normal.GetEnergyRegen() == 5);
  REQUIRE(hard.GetEnergyRegen() == 3);

  REQUIRE(easy.ModifyEnemyHealth(1) == 1);
  REQUIRE(easy.ModifyEnemyAttack(1) == 1);
  REQUIRE(hard.ModifyFactoryInterval(1) == 1);
}

TEST_CASE(TestGameDifficulty) {
  std::cout << "\nTesting Game Difficulty\n";

  Game easy(10, 10, Difficulty::kEasy);
  Game normal(10, 10, Difficulty::kNormal);
  Game hard(10, 10, Difficulty::kHard);

  REQUIRE(easy.GetDifficulty() == Difficulty::kEasy);
  REQUIRE(normal.GetDifficulty() == Difficulty::kNormal);
  REQUIRE(hard.GetDifficulty() == Difficulty::kHard);

  REQUIRE(easy.AddEnemyRobot(8, 8));
  REQUIRE(normal.AddEnemyRobot(8, 8));
  REQUIRE(hard.AddEnemyRobot(8, 8));

  const Robot* easy_enemy = easy.GetMap().GetRobots().front();

  const Robot* normal_enemy = normal.GetMap().GetRobots().front();

  const Robot* hard_enemy = hard.GetMap().GetRobots().front();

  REQUIRE(easy_enemy->GetMaxHealth() == 75);
  REQUIRE(normal_enemy->GetMaxHealth() == 100);
  REQUIRE(hard_enemy->GetMaxHealth() == 150);

  REQUIRE(easy_enemy->GetHealth() == 75);
  REQUIRE(normal_enemy->GetHealth() == 100);
  REQUIRE(hard_enemy->GetHealth() == 150);

  REQUIRE(easy_enemy->GetAttack() == 11);
  REQUIRE(normal_enemy->GetAttack() == 15);
  REQUIRE(hard_enemy->GetAttack() == 23);

  REQUIRE(easy.AddFactory(3, 3, 10));
  REQUIRE(normal.AddFactory(3, 3, 10));
  REQUIRE(hard.AddFactory(3, 3, 10));

  REQUIRE(easy.GetMap().GetFactories().front()->GetSpawnInterval() == 15);

  REQUIRE(normal.GetMap().GetFactories().front()->GetSpawnInterval() == 10);

  REQUIRE(hard.GetMap().GetFactories().front()->GetSpawnInterval() == 8);
}

TEST_CASE(TestDifficultyEnergyRegen) {
  std::cout << "\nTesting Difficulty Energy Regen\n";

  Game easy(10, 10, Difficulty::kEasy);
  Game normal(10, 10, Difficulty::kNormal);
  Game hard(10, 10, Difficulty::kHard);

  Game* games[] = {&easy, &normal, &hard};
  int expected_regen[] = {10, 5, 3};

  for (int i = 0; i < 3; ++i) {
    Game& game = *games[i];

    REQUIRE(game.AddPlayerRobot(0, 0));
    REQUIRE(game.AddEnemyRobot(9, 9));

    Robot* player = game.GetMap().GetRobots().front();

    player->ConsumeEnergy(50);

    player->AddStatus(std::make_unique<SlowStatus>(1));

    int energy_before = player->GetEnergy();
    int moves_before = game.GetMoveCount();

    REQUIRE(!game.PlayerMove(Direction::kRight));

    REQUIRE(game.GetMoveCount() == moves_before + 1);

    REQUIRE(player->GetEnergy() == energy_before + expected_regen[i]);

    REQUIRE(game.GetState() == GameState::kInProgress);
  }
}

TEST_CASE(TestGeneratorDifficulty) {
  std::cout << "\nTesting Generator Difficulty\n";

  FileLevelGenerator file_generator;
  RandomLevelGenerator random_generator;

  auto fixed_game = file_generator.Generate(1, Difficulty::kHard);

  auto random_game = random_generator.Generate(1, Difficulty::kEasy);

  REQUIRE(fixed_game != nullptr);
  REQUIRE(random_game != nullptr);

  REQUIRE(fixed_game->GetDifficulty() == Difficulty::kHard);

  REQUIRE(random_game->GetDifficulty() == Difficulty::kEasy);

  int fixed_enemy_count = 0;

  for (const Robot* robot : fixed_game->GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      REQUIRE(robot->GetMaxHealth() == 150);
      REQUIRE(robot->GetAttack() == 23);

      ++fixed_enemy_count;
    }
  }

  REQUIRE(fixed_enemy_count > 0);

  int random_enemy_count = 0;

  for (const Robot* robot : random_game->GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      REQUIRE(robot->GetMaxHealth() == 75);
      REQUIRE(robot->GetAttack() == 11);

      ++random_enemy_count;
    }
  }

  REQUIRE(random_enemy_count == 3);

  REQUIRE(random_game->GetMap().GetFactories().size() == 1);

  REQUIRE(random_game->GetMap().GetFactories().front()->GetSpawnInterval() ==
          15);

  REQUIRE(fixed_game->GetPlayer()->GetMaxHealth() == 100);
  REQUIRE(random_game->GetPlayer()->GetMaxHealth() == 100);
}

TEST_CASE(TestGameSessionDifficulty) {
  std::cout << "\nTesting Game Session Difficulty\n";

  GameSession<FileLevelGenerator, 3> session(Difficulty::kHard);

  REQUIRE(session.GetDifficulty() == Difficulty::kHard);

  session.StartNewGame();

  REQUIRE(session.GetCurrentLevel() == 1);

  REQUIRE(session.GetGame().GetDifficulty() == Difficulty::kHard);

  Game& game = session.GetGame();

  const Robot* original_player = game.GetPlayer();

  REQUIRE(original_player != nullptr);

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      REQUIRE(robot->GetMaxHealth() == 150);
      REQUIRE(robot->GetAttack() == 23);

      robot->TakeDamage(robot->GetHealth());
    }
  }

  REQUIRE(game.PlayerUseAbility(0, AbilityTarget{}));

  REQUIRE(game.GetState() == GameState::kPlayerWon);

  REQUIRE(session.AdvanceLevel());

  REQUIRE(session.GetCurrentLevel() == 2);

  REQUIRE(session.GetDifficulty() == Difficulty::kHard);

  REQUIRE(session.GetGame().GetDifficulty() == Difficulty::kHard);

  REQUIRE(session.GetGame().GetPlayer() == original_player);

  int enemy_count = 0;

  for (const Robot* robot : session.GetGame().GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      REQUIRE(robot->GetMaxHealth() == 150);
      REQUIRE(robot->GetAttack() == 23);

      ++enemy_count;
    }
  }

  REQUIRE(enemy_count > 0);
}

TEST_CASE(TestGameDifficultySerialization) {
  std::cout << "\nTesting Game Difficulty Serialization\n";

  Game original(10, 10, Difficulty::kHard);

  REQUIRE(original.AddPlayerRobot(0, 0));
  REQUIRE(original.AddEnemyRobot(8, 8));
  REQUIRE(original.AddFactory(3, 3, 10));

  std::ostringstream saved;
  original.Serialize(saved);

  std::istringstream input(saved.str());

  auto restored = Game::Deserialize(input);

  REQUIRE(restored != nullptr);

  REQUIRE(restored->GetDifficulty() == Difficulty::kHard);

  int enemy_count = 0;

  for (const Robot* robot : restored->GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      REQUIRE(robot->GetMaxHealth() == 150);
      REQUIRE(robot->GetHealth() == 150);
      REQUIRE(robot->GetAttack() == 23);

      ++enemy_count;
    }
  }

  REQUIRE(enemy_count == 1);

  REQUIRE(restored->GetMap().GetFactories().size() == 1);

  REQUIRE(restored->GetMap().GetFactories().front()->GetSpawnInterval() == 8);

  std::ostringstream result;
  restored->Serialize(result);

  REQUIRE(result.str() == saved.str());

  // Проверяем создание нового противника после загрузки.
  REQUIRE(restored->AddEnemyRobot(9, 9));

  const Robot* new_enemy = restored->GetMap().GetRobots().back();

  REQUIRE(new_enemy->GetMaxHealth() == 150);
  REQUIRE(new_enemy->GetAttack() == 23);
}

TEST_CASE(TestSaveSystemDifficulty) {
  std::cout << "\nTesting Save System Difficulty\n";

  const std::string filename = "test_difficulty_save.txt";

  SaveSystem save_system;

  GameSession<FileLevelGenerator, 3> original(Difficulty::kHard);

  original.StartNewGame();

  save_system.Save(original, filename);

  GameSession<FileLevelGenerator, 3> restored(Difficulty::kEasy);

  restored.StartNewGame();

  REQUIRE(restored.GetDifficulty() == Difficulty::kEasy);

  save_system.Load(restored, filename);

  REQUIRE(restored.GetDifficulty() == Difficulty::kHard);

  REQUIRE(restored.GetGame().GetDifficulty() == Difficulty::kHard);

  REQUIRE(restored.GetCurrentLevel() == 1);

  std::ostringstream before;
  std::ostringstream after;

  original.Serialize(before);
  restored.Serialize(after);

  REQUIRE(before.str() == after.str());

  Game& game = restored.GetGame();

  const Robot* player = game.GetPlayer();

  REQUIRE(player != nullptr);

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      robot->TakeDamage(robot->GetHealth());
    }
  }

  REQUIRE(game.PlayerUseAbility(0, AbilityTarget{}));

  REQUIRE(game.GetState() == GameState::kPlayerWon);

  REQUIRE(restored.AdvanceLevel());

  REQUIRE(restored.GetCurrentLevel() == 2);

  REQUIRE(restored.GetDifficulty() == Difficulty::kHard);

  REQUIRE(restored.GetGame().GetDifficulty() == Difficulty::kHard);

  REQUIRE(restored.GetGame().GetPlayer() == player);

  int enemy_count = 0;

  for (const Robot* robot : restored.GetGame().GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      REQUIRE(robot->GetMaxHealth() == 150);
      REQUIRE(robot->GetAttack() == 23);

      ++enemy_count;
    }
  }

  REQUIRE(enemy_count > 0);

  std::filesystem::remove(filename);
}

TEST_CASE(TestShieldAbsorbsAttack) {
  std::cout << "\nTesting Shield Absorption\n";

  Robot attacker(100, 100, 15, 2, Team::kEnemy, 0, 0);

  Robot defender(100, 100, 15, 2, Team::kPlayer, 1, 0);

  defender.AddStatus(std::make_unique<ShieldStatus>(20));

  REQUIRE(attacker.Interact(defender));
  REQUIRE(defender.GetHealth() == 100);

  REQUIRE(attacker.Interact(defender));
  REQUIRE(defender.GetHealth() == 90);

  REQUIRE(attacker.Interact(defender));
  REQUIRE(defender.GetHealth() == 75);
}

TEST_CASE(TestEnergyConsumptionValidation) {
  std::cout << "\nTesting Energy Consumption\n";

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  REQUIRE(robot.GetEnergy() == 100);

  REQUIRE(robot.ConsumeEnergy(30));
  REQUIRE(robot.GetEnergy() == 70);

  REQUIRE(!robot.ConsumeEnergy(71));
  REQUIRE(robot.GetEnergy() == 70);

  REQUIRE(!robot.ConsumeEnergy(-10));
  REQUIRE(robot.GetEnergy() == 70);

  REQUIRE(!robot.ConsumeEnergy(0));
  REQUIRE(robot.GetEnergy() == 70);

  REQUIRE(robot.ConsumeEnergy(70));
  REQUIRE(robot.GetEnergy() == 0);

  REQUIRE(!robot.ConsumeEnergy(1));
  REQUIRE(robot.GetEnergy() == 0);
}

TEST_CASE(TestMoveResults) {
  std::cout << "\nTesting Move Results\n";

  Map map(10, 10);

  auto player = std::make_unique<Robot>(100, 100, 15, 2, Team::kPlayer, 0, 0);

  auto enemy = std::make_unique<Robot>(100, 100, 15, 2, Team::kEnemy, 2, 0);

  Robot* player_ptr = player.get();
  Robot* enemy_ptr = enemy.get();

  map.AddRobot(std::move(player));
  map.AddRobot(std::move(enemy));

  Move move;

  REQUIRE(move.TryToMove(*player_ptr, Direction::kLeft, map) ==
          MoveResult::kBlocked);

  REQUIRE(player_ptr->GetPosX() == 0);
  REQUIRE(player_ptr->GetEnergy() == 100);
  REQUIRE(player_ptr->GetMovePoints() == 2);

  REQUIRE(move.TryToMove(*player_ptr, Direction::kRight, map) ==
          MoveResult::kMoved);

  REQUIRE(player_ptr->GetPosX() == 1);
  REQUIRE(player_ptr->GetEnergy() == 94);
  REQUIRE(player_ptr->GetMovePoints() == 1);

  REQUIRE(move.TryToMove(*player_ptr, Direction::kRight, map) ==
          MoveResult::kInteracted);

  REQUIRE(player_ptr->GetPosX() == 1);
  REQUIRE(enemy_ptr->GetHealth() == 85);
  REQUIRE(player_ptr->GetEnergy() == 88);
  REQUIRE(player_ptr->GetMovePoints() == 0);
}

TEST_CASE(TestEnemyBurning) {
  std::cout << "\nTesting Enemy Burning\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));

  Robot* enemy = game.GetMap().GetRobots().back();

  enemy->AddStatus(std::make_unique<BurningStatus>(2, 5));

  REQUIRE(enemy->GetHealth() == 100);

  REQUIRE(game.PlayerMove(Direction::kRight));
  REQUIRE(enemy->GetHealth() == 95);

  REQUIRE(game.PlayerMove(Direction::kRight));
  REQUIRE(enemy->GetHealth() == 90);

  REQUIRE(game.PlayerMove(Direction::kRight));
  REQUIRE(enemy->GetHealth() == 90);
}

TEST_CASE(TestEnemyDeathFromBurning) {
  std::cout << "\nTesting Enemy Death From Burning\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));

  Robot* enemy = game.GetMap().GetRobots().back();

  enemy->TakeDamage(95);

  enemy->AddStatus(std::make_unique<BurningStatus>(2, 10));

  REQUIRE(enemy->GetHealth() == 5);

  REQUIRE(game.PlayerMove(Direction::kRight));

  REQUIRE(game.GetMap().GetRobots().size() == 1);

  REQUIRE(game.GetState() == GameState::kPlayerWon);
}

TEST_CASE(TestSaveSystemOverwrite) {
  std::cout << "\nTesting Save Overwrite\n";

  const std::string filename = "test_overwrite_save.txt";

  SaveSystem save_system;

  GameSession<RandomLevelGenerator, 5> original;

  original.StartNewGame();

  save_system.Save(original, filename);

  std::ostringstream before;
  original.Serialize(before);

  Robot* player = original.GetGame().GetMap().GetRobots().front();

  player->TakeDamage(20);

  save_system.Save(original, filename);

  REQUIRE(std::filesystem::exists(filename));

  REQUIRE(!std::filesystem::exists(filename + ".tmp"));

  GameSession<RandomLevelGenerator, 5> restored;

  save_system.Load(restored, filename);

  std::ostringstream expected;
  std::ostringstream actual;

  original.Serialize(expected);
  restored.Serialize(actual);

  REQUIRE(before.str() != expected.str());
  REQUIRE(expected.str() == actual.str());

  REQUIRE(restored.GetGame().GetPlayer()->GetHealth() == 80);

  std::filesystem::remove(filename);
}

TEST_CASE(TestSaveFailurePreservesPreviousSave) {
  std::cout << "\nTesting Save Failure Protection\n";

  const std::string filename = "test_preserved_save.txt";

  SaveSystem save_system;

  GameSession<RandomLevelGenerator, 5> original;

  original.StartNewGame();

  save_system.Save(original, filename);

  std::ostringstream before;
  original.Serialize(before);

  GameSession<RandomLevelGenerator, 5> invalid;

  bool exception_thrown = false;

  try {
    save_system.Save(invalid, filename);
  } catch (const std::exception&) {
    exception_thrown = true;
  }

  REQUIRE(exception_thrown);

  GameSession<RandomLevelGenerator, 5> restored;

  save_system.Load(restored, filename);

  std::ostringstream after;
  restored.Serialize(after);

  REQUIRE(before.str() == after.str());

  REQUIRE(!std::filesystem::exists(filename + ".tmp"));

  std::filesystem::remove(filename);
}

TEST_CASE(TestSaveWriteFailure) {
  std::cout << "\nTesting Save Write Failure\n";

  const std::string filename = "test_write_failure_save.txt";

  const std::string temporary = filename + ".tmp";

  SaveSystem save_system;

  GameSession<RandomLevelGenerator, 5> session;
  session.StartNewGame();

  save_system.Save(session, filename);

  std::ostringstream before;
  session.Serialize(before);

  // Создаём непустую директорию вместо временного файла.
  REQUIRE(std::filesystem::create_directory(temporary));

  {
    std::ofstream blocker(temporary + "/blocker");
    blocker << "test";
    REQUIRE(static_cast<bool>(blocker));
  }

  Robot* player = session.GetGame().GetMap().GetRobots().front();

  player->TakeDamage(20);

  bool exception_thrown = false;

  try {
    save_system.Save(session, filename);
  } catch (const std::exception&) {
    exception_thrown = true;
  }

  REQUIRE(exception_thrown);

  GameSession<RandomLevelGenerator, 5> restored;

  save_system.Load(restored, filename);

  std::ostringstream after;
  restored.Serialize(after);

  REQUIRE(before.str() == after.str());
  REQUIRE(restored.GetGame().GetPlayer()->GetHealth() == 100);
  REQUIRE(player->GetHealth() == 80);

  std::filesystem::remove(temporary + "/blocker");
  std::filesystem::remove(temporary);
  std::filesystem::remove(filename);
}

int main() {
  std::cout << "RUNNING ALL CLASSES UNIT TESTS\n";

  // Basic class tests
  TestClassRobot();
  TestClassCell();
  TestClassMap();
  TestExtractRobot();
  TestClassRobotFactory();
  TestClassMove();
  TestClassGame();
  TestInventoryAndAbilities();
  TestAbilityUpgrade();
  TestStatuses();

  // Level transition
  TestPlayerLevelTransition();

  // Abilities
  TestAbilitySerialization();
  TestAbilityDeserialization();

  // Statuses
  TestStatusSerialization();
  TestStatusDeserialization();
  TestInvalidStatusDeserialization();

  // Inventory
  TestInventorySerialization();
  TestInventoryInvalidLoad();

  // Robot
  TestRobotSerialization();

  // Cell
  TestCellSerialization();
  TestInvalidCellDeserialization();

  // Robot factory
  TestRobotFactorySerialization();
  TestInvalidRobotFactoryDeserialization();

  // Map
  TestMapSerialization();

  // Game
  TestGameSerialization();
  TestGamePlayerPointer();
  TestInvalidGameDeserialization();

  // Game session
  TestGameSessionModes();
  TestGameSessionSerialization();
  TestGameSessionInvalidLoad();

  // Save system
  TestSaveSystem();
  TestSaveSystemInvalidFile();
  TestSaveSystemMissingFile();

  TestTeleportationUpgradeLimit();

  TestPlayerDeathFromBurning();
  TestVictoryAfterAbility();

  TestSwapRobot();
  TestSwapRobotsBetweenMaps();

  TestSuccessfulPlayerTransfer();
  TestFailedPlayerTransfer();
  TestGameSessionAdvanceLevel();
  TestDifficultySettings();

  TestDifficultyEnergyRegen();
  TestGameDifficulty();
  TestGeneratorDifficulty();
  TestGameSessionDifficulty();

  TestGameDifficultySerialization();
  TestSaveSystemDifficulty();

  // Regression tests
  TestShieldAbsorbsAttack();
  TestEnergyConsumptionValidation();
  TestMoveResults();
  TestEnemyBurning();
  TestEnemyDeathFromBurning();
  TestSaveSystemOverwrite();
  TestSaveFailurePreservesPreviousSave();

  TestSaveWriteFailure();

  std::cout << "\nALL UNIT TESTS PASSED SUCCESSFULLY!\n";

  return 0;
}