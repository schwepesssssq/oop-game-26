// g++ -std=c++20 -Iutilities/headers -I. -Istatuses -Iabilities utilities/*.cpp
// statuses/*.cpp abilities/*.cpp main_test.cpp -o run_tests

#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <random>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "AbilityFactory.h"
#include "ConfigurableVisualStyle.h"
#include "Controller.h"
#include "DifficultySettings.h"
#include "GameModifiers.h"
#include "GameSession.h"
#include "ILogger.h"
#include "InputConfig.h"
#include "InputSystem.h"
#include "Inventory.h"
#include "LogLevel.h"
#include "LogSettings.h"
#include "Logger.h"
#include "RandomLevelGenerator.h"
#include "RobotFactory.h"
#include "SaveSystem.h"
#include "SingleFileLogWriter.h"
#include "SplitFileLogWriter.h"
#include "StandardVisualStyle.h"
#include "StatusFactory.h"
#include "Visual.h"
#include "VisualColor.h"
#include "VisualConfig.h"
#include "VisualEntity.h"
#include "VisualMode.h"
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
  game.SetModifiers(GameModifiers{});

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
  game.SetModifiers(GameModifiers{});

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
  game.SetModifiers(GameModifiers{});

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

TEST_CASE(TestGameModifiers) {
  std::cout << "\nTesting Game Modifiers\n";

  GameModifiers modifiers;

  REQUIRE(modifiers.GetCount() == 0);

  REQUIRE(modifiers.AddModifier(GameModifier::kSingleAbilityPerTurn));

  REQUIRE(modifiers.HasModifier(GameModifier::kSingleAbilityPerTurn));

  REQUIRE(!modifiers.AddModifier(GameModifier::kSingleAbilityPerTurn));

  REQUIRE(modifiers.GetCount() == 1);

  REQUIRE(modifiers.AddModifier(GameModifier::kDisableAbilityUpgrade));

  REQUIRE(modifiers.GetCount() == 2);

  REQUIRE(!modifiers.HasModifier(GameModifier::kRandomStatusPerTurn));

  REQUIRE(!modifiers.AddModifier(static_cast<GameModifier>(100)));

  REQUIRE(modifiers.GetCount() == 2);
}

TEST_CASE(TestRandomGameModifiers) {
  std::cout << "\nTesting Random Game Modifiers\n";

  std::mt19937 generator(42);

  GameModifiers modifiers;

  for (int count = 0; count <= 4; ++count) {
    modifiers.GenerateRandom(count, generator);

    REQUIRE(modifiers.GetCount() == count);

    const auto& active = modifiers.GetModifiers();

    for (int i = 0; i < count; ++i) {
      for (int j = i + 1; j < count; ++j) {
        REQUIRE(active[i] != active[j]);
      }
    }
  }

  bool exception_thrown = false;

  try {
    modifiers.GenerateRandom(5, generator);
  } catch (const std::invalid_argument&) {
    exception_thrown = true;
  }

  REQUIRE(exception_thrown);
  REQUIRE(modifiers.GetCount() == 4);
}

TEST_CASE(TestDifficultyModifiers) {
  std::cout << "\nTesting Difficulty Modifiers\n";

  DifficultySettings easy(Difficulty::kEasy);
  DifficultySettings normal(Difficulty::kNormal);
  DifficultySettings hard(Difficulty::kHard);

  REQUIRE(easy.GetModifierCount() == 0);
  REQUIRE(normal.GetModifierCount() == 1);
  REQUIRE(hard.GetModifierCount() == 2);

  GameSession<FileLevelGenerator, 3> easy_session(Difficulty::kEasy);

  GameSession<FileLevelGenerator, 3> normal_session(Difficulty::kNormal);

  GameSession<FileLevelGenerator, 3> hard_session(Difficulty::kHard);

  easy_session.StartNewGame();
  normal_session.StartNewGame();
  hard_session.StartNewGame();

  REQUIRE(easy_session.GetModifiers().GetCount() == 0);
  REQUIRE(normal_session.GetModifiers().GetCount() == 1);
  REQUIRE(hard_session.GetModifiers().GetCount() == 2);
}

TEST_CASE(TestModifiersBetweenLevels) {
  std::cout << "\nTesting Modifiers Between Levels\n";

  GameSession<FileLevelGenerator, 3> session(Difficulty::kHard);
  session.StartNewGame();

  Game& game = session.GetGame();

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kSingleAbilityPerTurn));

  REQUIRE(modifiers.AddModifier(GameModifier::kKeepStatusesBetweenLevels));

  game.SetModifiers(modifiers);

  const auto modifiers_before = session.GetModifiers().GetModifiers();

  REQUIRE(modifiers_before.size() == 2);

  Robot* player = game.GetMap().GetRobots().front();

  REQUIRE(player->GetTeam() == Team::kPlayer);

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot != player) {
      robot->SetPosition(1, 0);
      robot->TakeDamage(robot->GetHealth() - 1);
    }
  }

  REQUIRE(game.PlayerUseAbility(0, AbilityTarget{}));
  REQUIRE(game.GetState() == GameState::kPlayerWon);

  REQUIRE(session.AdvanceLevel());
  REQUIRE(session.GetCurrentLevel() == 2);

  REQUIRE(session.GetModifiers().GetModifiers() == modifiers_before);
}

TEST_CASE(TestSingleAbilityPerTurn) {
  std::cout << "\nTesting Single Ability Per Turn\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));

  REQUIRE(game.AddAbilityToPlayer(2));
  REQUIRE(game.AddAbilityToPlayer(3));

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kSingleAbilityPerTurn));

  game.SetModifiers(modifiers);

  REQUIRE(!game.IsAbilityUsedThisTurn());

  REQUIRE(game.PlayerUseAbility(0, AbilityTarget{}));

  REQUIRE(game.IsAbilityUsedThisTurn());

  int energy = game.GetPlayer()->GetEnergy();

  REQUIRE(!game.PlayerUseAbility(0, AbilityTarget{}));

  REQUIRE(!game.PlayerUseAbility(1, AbilityTarget{2, 2}));

  REQUIRE(game.GetPlayer()->GetEnergy() == energy);

  REQUIRE(game.PlayerMove(Direction::kRight));

  REQUIRE(!game.IsAbilityUsedThisTurn());

  REQUIRE(game.PlayerUseAbility(0, AbilityTarget{}));

  REQUIRE(game.IsAbilityUsedThisTurn());
}

TEST_CASE(TestFailedAbilityDoesNotConsumeLimit) {
  std::cout << "\nTesting Failed Ability Limit\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));
  REQUIRE(game.AddAbilityToPlayer(3));

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kSingleAbilityPerTurn));

  game.SetModifiers(modifiers);

  int energy = game.GetPlayer()->GetEnergy();

  REQUIRE(!game.PlayerUseAbility(0, AbilityTarget{-1, -1}));

  REQUIRE(!game.IsAbilityUsedThisTurn());

  REQUIRE(game.GetPlayer()->GetEnergy() == energy);

  REQUIRE(game.PlayerUseAbility(0, AbilityTarget{2, 2}));

  REQUIRE(game.IsAbilityUsedThisTurn());

  REQUIRE(game.GetPlayer()->GetPosX() == 2);
  REQUIRE(game.GetPlayer()->GetPosY() == 2);
}

TEST_CASE(TestUnlimitedAbilitiesWithoutModifier) {
  std::cout << "\nTesting Unlimited Abilities Without Modifier\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));
  REQUIRE(game.AddAbilityToPlayer(2));

  REQUIRE(game.GetModifiers().GetCount() == 0);

  int move_count = game.GetMoveCount();

  REQUIRE(game.PlayerUseAbility(0, AbilityTarget{}));
  REQUIRE(game.PlayerUseAbility(0, AbilityTarget{}));
  REQUIRE(game.PlayerUseAbility(0, AbilityTarget{}));

  REQUIRE(game.GetPlayer()->GetEnergy() == 55);

  REQUIRE(game.GetMoveCount() == move_count);
}

TEST_CASE(TestRandomStatusFactory) {
  std::cout << "\nTesting Random Status Factory\n";

  StatusFactory factory;
  std::mt19937 generator(42);

  for (int i = 0; i < 100; ++i) {
    auto status = factory.CreateRandom(generator);

    REQUIRE(status != nullptr);

    std::string name = status->GetName();

    REQUIRE(name == "Slow" || name == "Burning" || name == "Shield" ||
            name == "Overload");

    REQUIRE(!status->IsExpired());
  }
}

TEST_CASE(TestRandomStatusPerTurn) {
  std::cout << "\nTesting Random Status Per Turn\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kRandomStatusPerTurn));

  game.SetModifiers(modifiers);

  std::ostringstream before;
  game.GetPlayer()->Serialize(before);

  game.ProcessStartTurn();

  std::ostringstream after;
  game.GetPlayer()->Serialize(after);

  REQUIRE(before.str() != after.str());

  std::string result = after.str();

  REQUIRE(result.find("Slow ") != std::string::npos ||
          result.find("Burning ") != std::string::npos ||
          result.find("Shield ") != std::string::npos ||
          result.find("Overload") != std::string::npos);
}

TEST_CASE(TestNoRandomStatusWithoutModifier) {
  std::cout << "\nTesting No Random Status Without Modifier\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));

  REQUIRE(!game.HasModifier(GameModifier::kRandomStatusPerTurn));

  std::ostringstream before;
  game.GetPlayer()->Serialize(before);

  for (int i = 0; i < 10; ++i) {
    game.ProcessStartTurn();
  }

  std::ostringstream after;
  game.GetPlayer()->Serialize(after);

  REQUIRE(before.str() == after.str());
}

TEST_CASE(TestKeepRobotStatuses) {
  std::cout << "\nTesting Keep Robot Statuses\n";

  Robot player(100, 100, 15, 2, Team::kPlayer, 0, 0);

  player.AddStatus(std::make_unique<SlowStatus>(2));

  player.AddStatus(std::make_unique<BurningStatus>(3, 5));

  player.AddStatus(std::make_unique<ShieldStatus>(20));

  player.AddStatus(std::make_unique<OverloadStatus>());

  REQUIRE(!player.CanMove());
  REQUIRE(!player.CanUseAbility());

  std::ostringstream before;
  player.Serialize(before);

  player.PrepareForNextLevel(true);

  std::ostringstream after;
  player.Serialize(after);

  REQUIRE(before.str() == after.str());

  REQUIRE(!player.CanMove());
  REQUIRE(!player.CanUseAbility());
}

TEST_CASE(TestClearRobotStatuses) {
  std::cout << "\nTesting Clear Robot Statuses\n";

  Robot player(100, 100, 15, 2, Team::kPlayer, 0, 0);

  player.AddStatus(std::make_unique<SlowStatus>(2));

  player.AddStatus(std::make_unique<OverloadStatus>());

  REQUIRE(!player.CanMove());
  REQUIRE(!player.CanUseAbility());

  player.PrepareForNextLevel();

  REQUIRE(player.CanMove());
  REQUIRE(player.CanUseAbility());
}

TEST_CASE(TestKeepStatusesBetweenLevels) {
  std::cout << "\nTesting Keep Statuses Between Levels\n";

  Game first_level(10, 10);
  Game second_level(10, 10);

  REQUIRE(first_level.AddPlayerRobot(0, 0));
  REQUIRE(first_level.AddEnemyRobot(1, 0));

  REQUIRE(second_level.AddPlayerRobot(5, 5));
  REQUIRE(second_level.AddEnemyRobot(8, 8));

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kKeepStatusesBetweenLevels));

  first_level.SetModifiers(modifiers);
  second_level.SetModifiers(modifiers);

  Robot* player = nullptr;
  Robot* enemy = nullptr;

  for (Robot* robot : first_level.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kPlayer) {
      player = robot;
    } else {
      enemy = robot;
    }
  }

  REQUIRE(player != nullptr);
  REQUIRE(enemy != nullptr);

  REQUIRE(first_level.AddAbilityToPlayer(0));

  enemy->TakeDamage(enemy->GetHealth() - 1);

  REQUIRE(first_level.PlayerUseAbility(0, AbilityTarget{}));

  REQUIRE(first_level.GetState() == GameState::kPlayerWon);

  player->AddStatus(std::make_unique<SlowStatus>(2));

  player->AddStatus(std::make_unique<BurningStatus>(3, 5));

  player->AddStatus(std::make_unique<ShieldStatus>(20));

  REQUIRE(!player->CanMove());
  REQUIRE(!player->CanUseAbility());

  REQUIRE(first_level.TransferPlayerTo(second_level));

  REQUIRE(second_level.GetPlayer() == player);

  REQUIRE(player->GetPosX() == 5);
  REQUIRE(player->GetPosY() == 5);

  REQUIRE(!player->CanMove());
  REQUIRE(!player->CanUseAbility());

  REQUIRE(player->GetEnergy() == player->GetMaxEnergy());

  REQUIRE(player->GetMovePoints() == player->GetSpeed());

  std::ostringstream out;
  player->Serialize(out);

  REQUIRE(out.str().find("Slow 2\n") != std::string::npos);

  REQUIRE(out.str().find("Burning 3 5\n") != std::string::npos);

  REQUIRE(out.str().find("Shield 20\n") != std::string::npos);

  REQUIRE(out.str().find("Overload\n") != std::string::npos);
}
TEST_CASE(TestDisableAbilityUpgrade) {
  std::cout << "\nTesting Disable Ability Upgrade\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));
  REQUIRE(game.AddAbilityToPlayer(0));

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kDisableAbilityUpgrade));

  game.SetModifiers(modifiers);

  Robot* player = nullptr;

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kPlayer) {
      player = robot;
      break;
    }
  }

  REQUIRE(player != nullptr);

  player->AddExperience(10);

  REQUIRE(player->GetRank() == 2);
  REQUIRE(player->GetMaxHealth() == 110);
  REQUIRE(player->GetPendingUpgrades() == 1);

  std::ostringstream before;
  player->Serialize(before);

  REQUIRE(!game.PlayerProcessUpgrade(UpgradeChoice::kUpgradeAbility, 0));

  REQUIRE(player->GetPendingUpgrades() == 1);

  std::ostringstream after;
  player->Serialize(after);

  REQUIRE(before.str() == after.str());
}

TEST_CASE(TestLearnAbilityWithDisabledUpgrade) {
  std::cout << "\nTesting Learn Ability With Disabled Upgrade\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));
  REQUIRE(game.AddAbilityToPlayer(0));

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kDisableAbilityUpgrade));

  game.SetModifiers(modifiers);

  Robot* player = nullptr;

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kPlayer) {
      player = robot;
      break;
    }
  }

  REQUIRE(player != nullptr);

  player->AddExperience(10);

  REQUIRE(player->GetPendingUpgrades() == 1);

  REQUIRE(game.PlayerProcessUpgrade(UpgradeChoice::kLearnAbility, 1));

  REQUIRE(player->GetInventory().GetInventorySize() == 2);

  REQUIRE(player->GetInventory().GetAbility(1)->GetId() == 1);

  REQUIRE(player->GetPendingUpgrades() == 0);
}

TEST_CASE(TestUpgradeAbilityWithoutModifier) {
  std::cout << "\nTesting Upgrade Ability Without Modifier\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));
  REQUIRE(game.AddAbilityToPlayer(0));

  Robot* player = nullptr;

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kPlayer) {
      player = robot;
      break;
    }
  }

  REQUIRE(player != nullptr);

  player->AddExperience(10);

  REQUIRE(!game.HasModifier(GameModifier::kDisableAbilityUpgrade));

  REQUIRE(player->GetPendingUpgrades() == 1);

  REQUIRE(game.PlayerProcessUpgrade(UpgradeChoice::kUpgradeAbility, 0));

  REQUIRE(player->GetPendingUpgrades() == 0);

  std::ostringstream out;

  player->GetInventory().GetAbility(0)->Serialize(out);

  REQUIRE(out.str() == "0 2 25\n");
}

TEST_CASE(TestModifiersSerialization) {
  std::cout << "\nTesting Modifiers Serialization\n";

  GameModifiers original;

  REQUIRE(original.AddModifier(GameModifier::kSingleAbilityPerTurn));

  REQUIRE(original.AddModifier(GameModifier::kRandomStatusPerTurn));

  REQUIRE(original.AddModifier(GameModifier::kKeepStatusesBetweenLevels));

  REQUIRE(original.AddModifier(GameModifier::kDisableAbilityUpgrade));

  std::ostringstream saved;

  original.Serialize(saved);

  REQUIRE(saved.str() == "4 0 1 2 3\n");

  std::istringstream input(saved.str());

  GameModifiers restored;

  restored.Deserialize(input);

  REQUIRE(restored.GetCount() == 4);

  REQUIRE(restored.GetModifiers() == original.GetModifiers());
}

TEST_CASE(TestInvalidModifiersDeserialization) {
  std::cout << "\nTesting Invalid Modifiers\n";

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kSingleAbilityPerTurn));

  const std::vector<std::string> invalid_data = {
      "-1", "5 0 1 2 3 4", "2 0 0", "1 10", "1 -1", "2 0", "abc"};

  for (const std::string& data : invalid_data) {
    std::istringstream input(data);

    bool exception_thrown = false;

    try {
      modifiers.Deserialize(input);
    } catch (const std::runtime_error&) {
      exception_thrown = true;
    }

    REQUIRE(exception_thrown);

    REQUIRE(modifiers.GetCount() == 1);

    REQUIRE(modifiers.HasModifier(GameModifier::kSingleAbilityPerTurn));
  }
}

TEST_CASE(TestAbilityLimitSerialization) {
  std::cout << "\nTesting Ability Limit Serialization\n";

  Game original(10, 10);

  REQUIRE(original.AddPlayerRobot(0, 0));
  REQUIRE(original.AddEnemyRobot(9, 9));
  REQUIRE(original.AddAbilityToPlayer(2));

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kSingleAbilityPerTurn));

  original.SetModifiers(modifiers);

  REQUIRE(original.PlayerUseAbility(0, AbilityTarget{}));

  REQUIRE(original.IsAbilityUsedThisTurn());

  std::ostringstream saved;

  original.Serialize(saved);

  std::istringstream input(saved.str());

  auto restored = Game::Deserialize(input);

  REQUIRE(restored != nullptr);

  REQUIRE(restored->HasModifier(GameModifier::kSingleAbilityPerTurn));

  REQUIRE(restored->IsAbilityUsedThisTurn());

  int energy = restored->GetPlayer()->GetEnergy();

  REQUIRE(!restored->PlayerUseAbility(0, AbilityTarget{}));

  REQUIRE(restored->GetPlayer()->GetEnergy() == energy);

  REQUIRE(restored->PlayerMove(Direction::kRight));

  REQUIRE(!restored->IsAbilityUsedThisTurn());

  REQUIRE(restored->PlayerUseAbility(0, AbilityTarget{}));
}

TEST_CASE(TestSaveSystemModifiers) {
  std::cout << "\nTesting Save System Modifiers\n";

  const std::string filename = "test_modifiers_save.txt";

  SaveSystem save_system;

  GameSession<RandomLevelGenerator, 5> original(Difficulty::kHard);

  original.StartNewGame();

  REQUIRE(original.GetModifiers().GetCount() == 2);

  const auto modifiers_before = original.GetModifiers().GetModifiers();

  save_system.Save(original, filename);

  GameSession<RandomLevelGenerator, 5> restored;

  save_system.Load(restored, filename);

  REQUIRE(restored.GetDifficulty() == Difficulty::kHard);

  REQUIRE(restored.GetCurrentLevel() == 1);

  REQUIRE(restored.GetModifiers().GetCount() == 2);

  REQUIRE(restored.GetModifiers().GetModifiers() == modifiers_before);

  std::ostringstream before;
  std::ostringstream after;

  original.Serialize(before);
  restored.Serialize(after);

  REQUIRE(before.str() == after.str());

  std::filesystem::remove(filename);
}

TEST_CASE(TestLegacySaveVersion2) {
  std::cout << "\nTesting Legacy Save Version 2\n";

  const std::string filename = "test_legacy_save.txt";

  GameSession<RandomLevelGenerator, 5> original(Difficulty::kNormal);

  original.StartNewGame();

  std::ostringstream saved;

  original.Serialize(saved);

  std::string data = saved.str();

  const std::string end_marker = "END_MODIFIERS\n";

  auto begin = data.find("MODIFIERS\n");
  auto end = data.find(end_marker);

  REQUIRE(begin != std::string::npos);
  REQUIRE(end != std::string::npos);
  REQUIRE(end > begin);

  data.erase(begin, end + end_marker.size() - begin);

  {
    std::ofstream file(filename);

    REQUIRE(file.is_open());

    file << "ROBOT_GAME_SAVE\n";
    file << "2\n";
    file << data;

    file.close();

    REQUIRE(static_cast<bool>(file));
  }

  SaveSystem save_system;

  REQUIRE(save_system.ReadMode(filename) == GameMode::kRandom);

  GameSession<RandomLevelGenerator, 5> restored;

  save_system.Load(restored, filename);

  REQUIRE(restored.GetDifficulty() == Difficulty::kNormal);

  REQUIRE(restored.GetCurrentLevel() == 1);

  REQUIRE(restored.GetModifiers().GetCount() == 0);

  REQUIRE(!restored.GetGame().IsAbilityUsedThisTurn());

  REQUIRE(restored.GetGame().GetPlayer()->GetHealth() ==
          original.GetGame().GetPlayer()->GetHealth());

  std::filesystem::remove(filename);
}

TEST_CASE(TestEmptyModifiersSerialization) {
  std::cout << "\nTesting Empty Modifiers Serialization\n";

  Game original(10, 10);

  REQUIRE(original.AddPlayerRobot(0, 0));
  REQUIRE(original.AddEnemyRobot(9, 9));

  std::ostringstream saved;

  original.Serialize(saved);

  std::istringstream input(saved.str());

  auto restored = Game::Deserialize(input);

  REQUIRE(restored != nullptr);

  REQUIRE(restored->GetModifiers().GetCount() == 0);

  REQUIRE(!restored->IsAbilityUsedThisTurn());

  std::ostringstream result;

  restored->Serialize(result);

  REQUIRE(result.str() == saved.str());
}

TEST_CASE(TestSingleTurnStart) {
  std::cout << "\nTesting Single Turn Start\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kRandomStatusPerTurn));

  game.SetModifiers(modifiers);

  REQUIRE(!game.IsTurnStarted());

  game.ProcessStartTurn();

  REQUIRE(game.IsTurnStarted());

  std::ostringstream before;

  game.GetPlayer()->Serialize(before);

  for (int i = 0; i < 10; ++i) {
    game.ProcessStartTurn();
  }

  std::ostringstream after;

  game.GetPlayer()->Serialize(after);

  REQUIRE(before.str() == after.str());

  int move_count = game.GetMoveCount();

  game.PlayerMove(Direction::kRight);

  REQUIRE(game.GetMoveCount() == move_count + 1);
  REQUIRE(!game.IsTurnStarted());

  game.ProcessStartTurn();

  REQUIRE(game.IsTurnStarted());
}

TEST_CASE(TestAbilityStartsTurn) {
  std::cout << "\nTesting Ability Starts Turn\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));
  REQUIRE(game.AddAbilityToPlayer(2));

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kRandomStatusPerTurn));

  game.SetModifiers(modifiers);

  REQUIRE(!game.IsTurnStarted());

  int move_count = game.GetMoveCount();

  game.PlayerUseAbility(0, AbilityTarget{});

  REQUIRE(game.IsTurnStarted());

  REQUIRE(game.GetMoveCount() == move_count);

  std::ostringstream before;

  game.GetPlayer()->Serialize(before);

  game.ProcessStartTurn();

  std::ostringstream after;

  game.GetPlayer()->Serialize(after);

  REQUIRE(before.str() == after.str());
}

TEST_CASE(TestTurnStartSerialization) {
  std::cout << "\nTesting Turn Start Serialization\n";

  Game original(10, 10);

  REQUIRE(original.AddPlayerRobot(0, 0));
  REQUIRE(original.AddEnemyRobot(9, 9));

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kRandomStatusPerTurn));

  original.SetModifiers(modifiers);

  original.ProcessStartTurn();

  REQUIRE(original.IsTurnStarted());

  std::ostringstream saved;

  original.Serialize(saved);

  std::istringstream input(saved.str());

  auto restored = Game::Deserialize(input);

  REQUIRE(restored != nullptr);
  REQUIRE(restored->IsTurnStarted());

  REQUIRE(restored->HasModifier(GameModifier::kRandomStatusPerTurn));

  std::ostringstream before;

  restored->GetPlayer()->Serialize(before);

  restored->ProcessStartTurn();

  std::ostringstream after;

  restored->GetPlayer()->Serialize(after);

  REQUIRE(before.str() == after.str());

  std::ostringstream result;

  restored->Serialize(result);

  REQUIRE(result.str() == saved.str());
}

TEST_CASE(TestCombinedTurnModifiers) {
  std::cout << "\nTesting Combined Turn Modifiers\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));
  REQUIRE(game.AddAbilityToPlayer(2));

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kRandomStatusPerTurn));

  REQUIRE(modifiers.AddModifier(GameModifier::kSingleAbilityPerTurn));

  game.SetModifiers(modifiers);

  REQUIRE(!game.IsTurnStarted());
  REQUIRE(!game.IsAbilityUsedThisTurn());

  bool success = game.PlayerUseAbility(0, AbilityTarget{});

  REQUIRE(game.IsTurnStarted());

  if (!success) {
    // Overload может заблокировать первую попытку.
    REQUIRE(!game.IsAbilityUsedThisTurn());

    success = game.PlayerUseAbility(0, AbilityTarget{});
  }

  REQUIRE(success);
  REQUIRE(game.IsAbilityUsedThisTurn());

  std::ostringstream before;

  game.GetPlayer()->Serialize(before);

  REQUIRE(!game.PlayerUseAbility(0, AbilityTarget{}));

  std::ostringstream after;

  game.GetPlayer()->Serialize(after);

  REQUIRE(before.str() == after.str());

  game.PlayerMove(Direction::kRight);

  REQUIRE(!game.IsTurnStarted());
  REQUIRE(!game.IsAbilityUsedThisTurn());
}

TEST_CASE(TestLegacySaveVersion3) {
  std::cout << "\nTesting Legacy Save Version 3\n";

  const std::string filename = "test_legacy_v3_save.txt";

  GameSession<FileLevelGenerator, 3> original(Difficulty::kNormal);

  original.StartNewGame();

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kSingleAbilityPerTurn));

  original.GetGame().SetModifiers(modifiers);

  REQUIRE(original.GetGame().PlayerUseAbility(0, AbilityTarget{}));

  std::ostringstream saved;

  original.Serialize(saved);

  std::string data = saved.str();

  const std::string new_flags = "\n1 0\nEND_MODIFIERS\n";

  const std::string old_flags = "\n1\nEND_MODIFIERS\n";

  auto position = data.find(new_flags);

  REQUIRE(position != std::string::npos);

  data.replace(position, new_flags.size(), old_flags);

  {
    std::ofstream file(filename);

    REQUIRE(file.is_open());

    file << "ROBOT_GAME_SAVE\n";
    file << "3\n";
    file << data;

    file.close();

    REQUIRE(static_cast<bool>(file));
  }

  SaveSystem save_system;

  GameSession<FileLevelGenerator, 3> restored;

  save_system.Load(restored, filename);

  REQUIRE(restored.GetDifficulty() == Difficulty::kNormal);

  REQUIRE(restored.GetGame().HasModifier(GameModifier::kSingleAbilityPerTurn));

  REQUIRE(restored.GetGame().IsAbilityUsedThisTurn());

  REQUIRE(!restored.GetGame().IsTurnStarted());

  REQUIRE(!restored.GetGame().PlayerUseAbility(0, AbilityTarget{}));

  std::filesystem::remove(filename);
}

TEST_CASE(TestInvalidTurnFlags) {
  std::cout << "\nTesting Invalid Turn Flags\n";

  Game game(10, 10);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));

  std::ostringstream saved;

  game.Serialize(saved);

  const std::string marker = "\n0 0\nEND_MODIFIERS\n";

  const std::vector<std::string> invalid_flags = {
      "\n2 0\nEND_MODIFIERS\n", "\n0 2\nEND_MODIFIERS\n",
      "\n0 -1\nEND_MODIFIERS\n", "\n0 abc\nEND_MODIFIERS\n",
      "\n0\nEND_MODIFIERS\n"};

  for (const std::string& flags : invalid_flags) {
    std::string data = saved.str();

    auto position = data.find(marker);

    REQUIRE(position != std::string::npos);

    data.replace(position, marker.size(), flags);

    std::istringstream input(data);

    bool exception_thrown = false;

    try {
      auto restored = Game::Deserialize(input);
    } catch (const std::runtime_error&) {
      exception_thrown = true;
    }

    REQUIRE(exception_thrown);
  }
}

TEST_CASE(TestStandardVisualStyle) {
  StandardVisualStyle style;

  auto player = style.GetSymbol(VisualEntity::kPlayer, VisualMode::kStandard);

  REQUIRE(player.symbol == 'P');
  REQUIRE(player.color == VisualColor::kBlue);

  auto enemy = style.GetSymbol(VisualEntity::kEnemy, VisualMode::kStandard);

  REQUIRE(enemy.symbol == 'E');
  REQUIRE(enemy.color == VisualColor::kRed);

  auto wall = style.GetSymbol(VisualEntity::kWall, VisualMode::kStandard);

  REQUIRE(wall.symbol == '#');
  REQUIRE(wall.color == VisualColor::kYellow);

  auto factory = style.GetSymbol(VisualEntity::kFactory, VisualMode::kStandard);

  REQUIRE(factory.symbol == 'F');
  REQUIRE(factory.color == VisualColor::kMagenta);

  auto free_cell = style.GetSymbol(VisualEntity::kFree, VisualMode::kStandard);

  REQUIRE(free_cell.symbol == ' ');
  REQUIRE(free_cell.color == VisualColor::kDefault);

  auto unknown = style.GetSymbol(VisualEntity::kUnknown, VisualMode::kStandard);

  REQUIRE(unknown.symbol == '?');
  REQUIRE(unknown.color == VisualColor::kGray);
}

TEST_CASE(TestVisualHighlightEnemies) {
  StandardVisualStyle style;

  auto enemy =
      style.GetSymbol(VisualEntity::kEnemy, VisualMode::kHighlightEnemies);

  REQUIRE(enemy.symbol == 'E');
  REQUIRE(enemy.color == VisualColor::kBrightRed);

  auto player =
      style.GetSymbol(VisualEntity::kPlayer, VisualMode::kHighlightEnemies);

  REQUIRE(player.symbol == 'P');
  REQUIRE(player.color == VisualColor::kBlue);
}

TEST_CASE(TestVisualHighlightWalls) {
  StandardVisualStyle style;

  auto wall = style.GetSymbol(VisualEntity::kWall, VisualMode::kHighlightWalls);

  REQUIRE(wall.symbol == '#');
  REQUIRE(wall.color == VisualColor::kBrightYellow);

  auto discovered_wall = style.GetSymbol(VisualEntity::kDiscoveredWall,
                                         VisualMode::kHighlightWalls);

  REQUIRE(discovered_wall.symbol == '#');
  REQUIRE(discovered_wall.color == VisualColor::kGray);
}

TEST_CASE(TestVisualHighlightTraps) {
  StandardVisualStyle style;

  auto standard = style.GetSymbol(VisualEntity::kTrap, VisualMode::kStandard);

  REQUIRE(standard.symbol == ' ');

  auto highlighted =
      style.GetSymbol(VisualEntity::kTrap, VisualMode::kHighlightTraps);

  REQUIRE(highlighted.symbol == 'T');
  REQUIRE(highlighted.color == VisualColor::kBrightGreen);
}

TEST_CASE(TestVisualModeSwitching) {
  Visual<StandardVisualStyle> visual;

  REQUIRE(visual.GetMode() == VisualMode::kStandard);
  REQUIRE(visual.GetModeName() == "Standard");

  visual.SwitchMode();

  REQUIRE(visual.GetMode() == VisualMode::kHighlightEnemies);

  REQUIRE(visual.GetModeName() == "Highlight enemies");

  visual.SwitchMode();

  REQUIRE(visual.GetMode() == VisualMode::kHighlightWalls);

  REQUIRE(visual.GetModeName() == "Highlight walls");

  visual.SwitchMode();

  REQUIRE(visual.GetMode() == VisualMode::kHighlightTraps);

  REQUIRE(visual.GetModeName() == "Highlight traps");

  visual.SwitchMode();

  REQUIRE(visual.GetMode() == VisualMode::kStandard);

  visual.SetMode(VisualMode::kHighlightWalls);

  REQUIRE(visual.GetMode() == VisualMode::kHighlightWalls);
}

TEST_CASE(TestVisualConfigLoad) {
  const std::string filename = "test_visual_load.cfg";

  {
    std::ofstream file(filename);

    REQUIRE(file.is_open());

    file << "[standard]\n";
    file << "player=@ cyan\n";
    file << "enemy=X red\n";
    file << "wall=W green\n";
    file << "free=SPACE default\n";
    file << "\n";
    file << "[highlight_enemies]\n";
    file << "enemy=Z bright_red\n";
  }

  VisualConfig config;

  REQUIRE(config.Load(filename));

  auto player = config.GetSymbol(VisualEntity::kPlayer, VisualMode::kStandard);

  REQUIRE(player.symbol == '@');
  REQUIRE(player.color == VisualColor::kCyan);

  auto wall = config.GetSymbol(VisualEntity::kWall, VisualMode::kStandard);

  REQUIRE(wall.symbol == 'W');
  REQUIRE(wall.color == VisualColor::kGreen);

  auto enemy =
      config.GetSymbol(VisualEntity::kEnemy, VisualMode::kHighlightEnemies);

  REQUIRE(enemy.symbol == 'Z');
  REQUIRE(enemy.color == VisualColor::kBrightRed);

  auto free_cell = config.GetSymbol(VisualEntity::kFree, VisualMode::kStandard);

  REQUIRE(free_cell.symbol == ' ');

  std::filesystem::remove(filename);
}

TEST_CASE(TestVisualConfigInvalid) {
  const std::string filename = "test_visual_invalid.cfg";

  const std::vector<std::string> invalid_configs = {
      "",
      "[unknown_mode]\nplayer=P blue\n",
      "[standard\nplayer=P blue\n",
      "[standard]\nunknown_entity=P blue\n",
      "[standard]\nplayer=P unknown_color\n",
      "[standard]\nplayer=PLAYER blue\n",
      "[standard]\nplayer=P\n",
      "[standard]\nplayer=P blue extra\n",
      "[standard]\nplayer P blue\n",
      "[standard]\nplayer=P blue\nplayer=X red\n"};

  VisualConfig config;

  for (const auto& content : invalid_configs) {
    {
      std::ofstream file(filename);

      REQUIRE(file.is_open());

      file << content;
    }

    REQUIRE(!config.Load(filename));
  }

  std::filesystem::remove(filename);
}

TEST_CASE(TestVisualConfigMissing) {
  const std::string filename = "test_missing_visual_config.cfg";

  std::filesystem::remove(filename);

  VisualConfig config;

  REQUIRE(!config.Load(filename));

  auto player = config.GetSymbol(VisualEntity::kPlayer, VisualMode::kStandard);

  REQUIRE(player.symbol == 'P');
  REQUIRE(player.color == VisualColor::kBlue);
}

TEST_CASE(TestVisualConfigInheritance) {
  const std::string filename = "test_visual_inheritance.cfg";

  {
    std::ofstream file(filename);

    REQUIRE(file.is_open());

    file << "[standard]\n";
    file << "player=@ cyan\n";
    file << "enemy=X white\n";
    file << "wall=W green\n";
  }

  VisualConfig config;

  REQUIRE(config.Load(filename));

  auto player =
      config.GetSymbol(VisualEntity::kPlayer, VisualMode::kHighlightEnemies);

  REQUIRE(player.symbol == '@');
  REQUIRE(player.color == VisualColor::kCyan);

  auto enemy =
      config.GetSymbol(VisualEntity::kEnemy, VisualMode::kHighlightEnemies);

  REQUIRE(enemy.symbol == 'X');
  REQUIRE(enemy.color == VisualColor::kBrightRed);

  auto wall =
      config.GetSymbol(VisualEntity::kWall, VisualMode::kHighlightWalls);

  REQUIRE(wall.symbol == 'W');
  REQUIRE(wall.color == VisualColor::kBrightYellow);

  auto factory =
      config.GetSymbol(VisualEntity::kFactory, VisualMode::kStandard);

  REQUIRE(factory.symbol == 'F');
  REQUIRE(factory.color == VisualColor::kMagenta);

  std::filesystem::remove(filename);
}

TEST_CASE(TestVisualConfigReload) {
  const std::string filename = "test_visual_reload.cfg";

  {
    std::ofstream file(filename);

    REQUIRE(file.is_open());

    file << "[standard]\n";
    file << "player=@ cyan\n";
  }

  VisualConfig config;

  REQUIRE(config.Load(filename));

  {
    std::ofstream file(filename);

    REQUIRE(file.is_open());

    file << "[standard]\n";
    file << "player=X invalid_color\n";
  }

  REQUIRE(!config.Load(filename));

  auto player = config.GetSymbol(VisualEntity::kPlayer, VisualMode::kStandard);

  REQUIRE(player.symbol == '@');
  REQUIRE(player.color == VisualColor::kCyan);

  {
    std::ofstream file(filename);

    REQUIRE(file.is_open());

    file << "[standard]\n";
    file << "player=R green\n";
  }

  REQUIRE(config.Load(filename));

  player = config.GetSymbol(VisualEntity::kPlayer, VisualMode::kStandard);

  REQUIRE(player.symbol == 'R');
  REQUIRE(player.color == VisualColor::kGreen);

  std::filesystem::remove(filename);
}

TEST_CASE(TestConfigurableVisualStyle) {
  const std::string filename = "test_configurable_style.cfg";

  {
    std::ofstream file(filename);

    REQUIRE(file.is_open());

    file << "[standard]\n";
    file << "player=@ cyan\n";
    file << "[highlight_traps]\n";
    file << "trap=! bright_green\n";
  }

  ConfigurableVisualStyle style(filename);

  REQUIRE(style.IsConfigLoaded());

  auto player = style.GetSymbol(VisualEntity::kPlayer, VisualMode::kStandard);

  REQUIRE(player.symbol == '@');
  REQUIRE(player.color == VisualColor::kCyan);

  auto trap = style.GetSymbol(VisualEntity::kTrap, VisualMode::kHighlightTraps);

  REQUIRE(trap.symbol == '!');
  REQUIRE(trap.color == VisualColor::kBrightGreen);

  std::filesystem::remove(filename);

  REQUIRE(!style.Load(filename));

  REQUIRE(style.IsConfigLoaded());

  player = style.GetSymbol(VisualEntity::kPlayer, VisualMode::kStandard);

  REQUIRE(player.symbol == '@');

  ConfigurableVisualStyle missing_style(filename);

  REQUIRE(!missing_style.IsConfigLoaded());

  player =
      missing_style.GetSymbol(VisualEntity::kPlayer, VisualMode::kStandard);

  REQUIRE(player.symbol == 'P');
}

TEST_CASE(TestVisualTemplate) {
  Visual<StandardVisualStyle> standard;
  Visual<ConfigurableVisualStyle> configurable;

  REQUIRE(standard.GetMode() == VisualMode::kStandard);

  REQUIRE(configurable.GetMode() == VisualMode::kStandard);

  standard.SwitchMode();

  REQUIRE(standard.GetMode() == VisualMode::kHighlightEnemies);

  REQUIRE(configurable.GetMode() == VisualMode::kStandard);

  configurable.SetMode(VisualMode::kHighlightTraps);

  REQUIRE(configurable.GetMode() == VisualMode::kHighlightTraps);

  REQUIRE(standard.GetMode() == VisualMode::kHighlightEnemies);
}

TEST_CASE(TestVisualModePersistence) {
  Visual<StandardVisualStyle> visual;

  Game first_game(10, 10, Difficulty::kEasy);

  REQUIRE(first_game.AddPlayerRobot(0, 0));
  REQUIRE(first_game.AddEnemyRobot(5, 5));

  {
    Controller<StandardVisualStyle> controller(first_game, visual, 1, 3);

    visual.SetMode(VisualMode::kHighlightWalls);
  }

  REQUIRE(visual.GetMode() == VisualMode::kHighlightWalls);

  Game second_game(10, 10, Difficulty::kEasy);

  REQUIRE(second_game.AddPlayerRobot(0, 0));
  REQUIRE(second_game.AddEnemyRobot(5, 5));

  {
    Controller<StandardVisualStyle> controller(second_game, visual, 2, 3);

    REQUIRE(visual.GetMode() == VisualMode::kHighlightWalls);
  }

  REQUIRE(visual.GetMode() == VisualMode::kHighlightWalls);
}

TEST_CASE(TestVisualControlConfig) {
  const std::string filename = "test_visual_controls.cfg";

  {
    std::ofstream file(filename);

    REQUIRE(file.is_open());

    file << "move_up=w\n";
    file << "move_down=s\n";
    file << "move_left=a\n";
    file << "move_right=d\n";
    file << "ability_1=1\n";
    file << "ability_2=2\n";
    file << "ability_3=3\n";
    file << "ability_4=4\n";
    file << "learn_ability=l\n";
    file << "upgrade_ability=u\n";
    file << "save=p\n";
    file << "load=o\n";
    file << "exit=q\n";
  }

  InputConfig config;

  // Old configuration without visual mode.
  REQUIRE(config.Load(filename));

  REQUIRE(config.GetKey("switch_visual_mode") == 'v');

  {
    std::ofstream file(filename, std::ios::app);

    REQUIRE(file.is_open());

    file << "switch_visual_mode=z\n";
  }

  // New configuration with a custom key.
  REQUIRE(config.Load(filename));

  REQUIRE(config.GetKey("switch_visual_mode") == 'z');
  REQUIRE(config.GetKey("move_up") == 'w');

  {
    std::ofstream file(filename, std::ios::app);

    REQUIRE(file.is_open());

    file << "switch_visual_mode=v\n";
  }

  // Duplicate action must be rejected.
  REQUIRE(!config.Load(filename));

  REQUIRE(config.GetKey("switch_visual_mode") == 'v');

  std::filesystem::remove(filename);
}

TEST_CASE(TestVisualSwitchCommand) {
  InputConfig input_config;
  InputSystem input_system(input_config);

  std::istringstream input(
      "v\n"
      "V\n"
      "v 1\n"
      "q\n");

  auto* old_buffer = std::cin.rdbuf(input.rdbuf());

  GameCommand first = input_system.ReadCommand();
  GameCommand second = input_system.ReadCommand();
  GameCommand invalid = input_system.ReadCommand();
  GameCommand exit = input_system.ReadCommand();

  std::cin.rdbuf(old_buffer);
  std::cin.clear();

  REQUIRE(first.type == CommandType::kSwitchVisualMode);

  REQUIRE(second.type == CommandType::kSwitchVisualMode);

  REQUIRE(invalid.type == CommandType::kNone);

  REQUIRE(exit.type == CommandType::kExit);
}

TEST_CASE(TestVisualSwitchDoesNotChangeGame) {
  Game game(10, 10, Difficulty::kEasy);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(5, 5));

  Visual<StandardVisualStyle> visual;

  Controller<StandardVisualStyle> controller(game, visual, 1, 3);

  std::ostringstream before;
  game.Serialize(before);

  std::istringstream input("v\nv\nq\n");
  std::ostringstream output;

  auto* old_input = std::cin.rdbuf(input.rdbuf());
  auto* old_output = std::cout.rdbuf(output.rdbuf());

  CommandType result = controller.Run();

  std::cin.rdbuf(old_input);
  std::cout.rdbuf(old_output);
  std::cin.clear();

  std::ostringstream after;
  game.Serialize(after);

  REQUIRE(result == CommandType::kExit);

  REQUIRE(visual.GetMode() == VisualMode::kHighlightWalls);

  REQUIRE(before.str() == after.str());
}

TEST_CASE(TestLogSettings) {
  LogSettings settings;

  REQUIRE(settings.IsEmpty());

  settings.Enable(LogLevel::kProgramInfo);

  REQUIRE(settings.IsEnabled(LogLevel::kProgramInfo));
  REQUIRE(!settings.IsEnabled(LogLevel::kGameInfo));
  REQUIRE(!settings.IsEnabled(LogLevel::kProgramError));
  REQUIRE(!settings.IsEnabled(LogLevel::kGameError));

  settings.Enable(LogLevel::kGameError);

  REQUIRE(settings.IsEnabled(LogLevel::kGameError));

  settings.Disable(LogLevel::kProgramInfo);

  REQUIRE(!settings.IsEnabled(LogLevel::kProgramInfo));
  REQUIRE(settings.IsEnabled(LogLevel::kGameError));

  settings.EnableAll();

  REQUIRE(settings.IsEnabled(LogLevel::kProgramInfo));
  REQUIRE(settings.IsEnabled(LogLevel::kGameInfo));
  REQUIRE(settings.IsEnabled(LogLevel::kProgramError));
  REQUIRE(settings.IsEnabled(LogLevel::kGameError));

  settings.DisableAll();

  REQUIRE(settings.IsEmpty());
}

TEST_CASE(TestLogSettingsAllCombinations) {
  const LogLevel levels[] = {LogLevel::kProgramInfo, LogLevel::kGameInfo,
                             LogLevel::kProgramError, LogLevel::kGameError};

  for (int mask = 0; mask < 16; ++mask) {
    LogSettings settings;

    for (int i = 0; i < 4; ++i) {
      if ((mask & (1 << i)) != 0) {
        settings.Enable(levels[i]);
      }
    }

    for (int i = 0; i < 4; ++i) {
      bool expected = (mask & (1 << i)) != 0;

      REQUIRE(settings.IsEnabled(levels[i]) == expected);
    }

    REQUIRE(settings.IsEmpty() == (mask == 0));
  }
}

TEST_CASE(TestLoggerSingleFile) {
  const std::string filename = "test_single_logger.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  REQUIRE(logger.Log(LogLevel::kProgramInfo, "Start"));
  REQUIRE(logger.Log(LogLevel::kGameInfo, "Move"));
  REQUIRE(logger.Log(LogLevel::kProgramError, "Load error"));
  REQUIRE(logger.Log(LogLevel::kGameError, "Invalid target"));

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[PROGRAM_INFO] Start\n"
          "[GAME_INFO] Move\n"
          "[PROGRAM_ERROR] Load error\n"
          "[GAME_ERROR] Invalid target\n");

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestLoggerSplitFiles) {
  const std::string info_filename = "test_logger_info.log";
  const std::string error_filename = "test_logger_errors.log";

  std::filesystem::remove(info_filename);
  std::filesystem::remove(error_filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SplitFileLogWriter> logger(
      settings, SplitFileLogWriter(info_filename, error_filename));

  REQUIRE(logger.Log(LogLevel::kProgramInfo, "Start"));
  REQUIRE(logger.Log(LogLevel::kGameInfo, "Move"));
  REQUIRE(logger.Log(LogLevel::kProgramError, "Load error"));
  REQUIRE(logger.Log(LogLevel::kGameError, "Invalid target"));

  std::ifstream info_file(info_filename);
  std::ifstream error_file(error_filename);

  REQUIRE(info_file.is_open());
  REQUIRE(error_file.is_open());

  std::ostringstream info_content;
  std::ostringstream error_content;

  info_content << info_file.rdbuf();
  error_content << error_file.rdbuf();

  REQUIRE(info_content.str() ==
          "[PROGRAM_INFO] Start\n"
          "[GAME_INFO] Move\n");

  REQUIRE(error_content.str() ==
          "[PROGRAM_ERROR] Load error\n"
          "[GAME_ERROR] Invalid target\n");

  info_file.close();
  error_file.close();

  std::filesystem::remove(info_filename);
  std::filesystem::remove(error_filename);
}

TEST_CASE(TestLoggerFiltering) {
  const std::string filename = "test_logger_filter.log";

  std::filesystem::remove(filename);

  LogSettings settings;

  settings.Enable(LogLevel::kProgramInfo);
  settings.Enable(LogLevel::kGameError);

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  REQUIRE(logger.Log(LogLevel::kProgramInfo, "Start"));
  REQUIRE(logger.Log(LogLevel::kGameInfo, "Move"));
  REQUIRE(logger.Log(LogLevel::kProgramError, "Load error"));
  REQUIRE(logger.Log(LogLevel::kGameError, "Invalid target"));

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[PROGRAM_INFO] Start\n"
          "[GAME_ERROR] Invalid target\n");

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestLoggerDisabled) {
  const std::string filename = "test_logger_disabled.log";

  std::filesystem::remove(filename);

  LogSettings settings;

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  REQUIRE(logger.Log(LogLevel::kProgramInfo, "Start"));
  REQUIRE(logger.Log(LogLevel::kGameInfo, "Move"));
  REQUIRE(logger.Log(LogLevel::kProgramError, "Error"));
  REQUIRE(logger.Log(LogLevel::kGameError, "Invalid target"));

  REQUIRE(!std::filesystem::exists(filename));
}

TEST_CASE(TestLoggerInterface) {
  const std::string filename = "test_logger_interface.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.Enable(LogLevel::kGameInfo);

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  ILogger& interface = logger;

  REQUIRE(interface.IsEnabled(LogLevel::kGameInfo));
  REQUIRE(!interface.IsEnabled(LogLevel::kProgramInfo));

  REQUIRE(interface.Log(LogLevel::kGameInfo, "Move"));

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() == "[GAME_INFO] Move\n");

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestLoggerChangeSettings) {
  const std::string filename = "test_logger_settings.log";

  std::filesystem::remove(filename);

  Logger<SingleFileLogWriter> logger(LogSettings{},
                                     SingleFileLogWriter(filename));

  REQUIRE(logger.GetSettings().IsEmpty());

  REQUIRE(logger.Log(LogLevel::kGameInfo, "Ignored"));

  REQUIRE(!std::filesystem::exists(filename));

  LogSettings settings;
  settings.Enable(LogLevel::kGameInfo);

  logger.SetSettings(settings);

  REQUIRE(logger.IsEnabled(LogLevel::kGameInfo));

  REQUIRE(logger.Log(LogLevel::kGameInfo, "Recorded"));

  settings.DisableAll();

  logger.SetSettings(settings);

  REQUIRE(logger.Log(LogLevel::kGameInfo, "Ignored again"));

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() == "[GAME_INFO] Recorded\n");

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestGameLogger) {
  Logger<SingleFileLogWriter> logger;

  Game game(10, 10);

  REQUIRE(game.GetLogger() == nullptr);

  game.SetLogger(&logger);

  REQUIRE(game.GetLogger() == &logger);

  game.SetLogger(nullptr);

  REQUIRE(game.GetLogger() == nullptr);
}

TEST_CASE(TestGameSessionLogger) {
  Logger<SingleFileLogWriter> logger;

  GameSession<FileLevelGenerator, 3> session(Difficulty::kEasy);

  REQUIRE(session.GetLogger() == nullptr);

  session.SetLogger(&logger);

  REQUIRE(session.GetLogger() == &logger);

  session.StartNewGame();

  REQUIRE(session.GetGame().GetLogger() == &logger);

  session.SetLogger(nullptr);

  REQUIRE(session.GetLogger() == nullptr);

  REQUIRE(session.GetGame().GetLogger() == nullptr);

  session.SetLogger(&logger);

  REQUIRE(session.GetGame().GetLogger() == &logger);
}

TEST_CASE(TestLoggerDoesNotChangeSerialization) {
  Logger<SingleFileLogWriter> logger;

  GameSession<FileLevelGenerator, 3> session(Difficulty::kEasy);

  session.StartNewGame();

  std::ostringstream before;

  session.Serialize(before);

  session.SetLogger(&logger);

  std::ostringstream after;

  session.Serialize(after);

  REQUIRE(before.str() == after.str());
}

TEST_CASE(TestLoggerAfterLoad) {
  const std::string filename = "test_logger_save.txt";

  std::filesystem::remove(filename);

  Logger<SingleFileLogWriter> logger;

  GameSession<FileLevelGenerator, 3> session(Difficulty::kEasy);

  session.SetLogger(&logger);

  session.StartNewGame();

  SaveSystem save_system;

  save_system.Save(session, filename);

  save_system.Load(session, filename);

  REQUIRE(session.GetLogger() == &logger);

  REQUIRE(session.GetGame().GetLogger() == &logger);

  std::filesystem::remove(filename);
}

TEST_CASE(TestLoggerAfterDeserialize) {
  Logger<SingleFileLogWriter> logger;

  GameSession<FileLevelGenerator, 3> original(Difficulty::kEasy);

  original.StartNewGame();

  std::ostringstream output;

  original.Serialize(output);

  GameSession<FileLevelGenerator, 3> loaded;

  loaded.SetLogger(&logger);

  std::istringstream input(output.str());

  loaded.Deserialize(input);

  REQUIRE(loaded.GetLogger() == &logger);

  REQUIRE(loaded.GetGame().GetLogger() == &logger);
}

TEST_CASE(TestMoveLoggerSuccess) {
  const std::string filename = "test_move_success.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Map map(10, 10);

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  Move move;
  move.SetLogger(&logger);

  REQUIRE(move.TryToMove(robot, Direction::kRight, map) == MoveResult::kMoved);

  REQUIRE(robot.GetPosX() == 1);
  REQUIRE(robot.GetPosY() == 0);
  REQUIRE(robot.GetEnergy() == 94);
  REQUIRE(robot.GetMovePoints() == 1);

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() == "[GAME_INFO] Player moved from (0, 0) to (1, 0)\n");

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestMoveLoggerWall) {
  const std::string filename = "test_move_wall.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Map map(10, 10);

  map.GetCell(1, 0)->SetCellType(CellType::kWall);

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  Move move;
  move.SetLogger(&logger);

  REQUIRE(move.TryToMove(robot, Direction::kRight, map) ==
          MoveResult::kBlocked);

  REQUIRE(robot.GetPosX() == 0);
  REQUIRE(robot.GetPosY() == 0);
  REQUIRE(robot.GetEnergy() == 100);
  REQUIRE(robot.GetMovePoints() == 2);

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() == "[GAME_ERROR] Player cannot move: wall at (1, 0)\n");

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestMoveLoggerOutOfBounds) {
  const std::string filename = "test_move_bounds.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Map map(10, 10);

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  Move move;
  move.SetLogger(&logger);

  REQUIRE(move.TryToMove(robot, Direction::kLeft, map) == MoveResult::kBlocked);

  REQUIRE(robot.GetPosX() == 0);
  REQUIRE(robot.GetEnergy() == 100);

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_ERROR] Player cannot move: "
          "out of map bounds (-1, 0)\n");

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestMoveLoggerEnergy) {
  const std::string filename = "test_move_energy.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Map map(10, 10);

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  robot.ConsumeEnergy(95);

  Move move;
  move.SetLogger(&logger);

  REQUIRE(robot.GetEnergy() == 5);

  REQUIRE(move.TryToMove(robot, Direction::kRight, map) ==
          MoveResult::kBlocked);

  REQUIRE(robot.GetEnergy() == 5);
  REQUIRE(robot.GetPosX() == 0);

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_ERROR] Player cannot move: "
          "insufficient energy\n");

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestMoveLoggerEnemy) {
  const std::string filename = "test_move_enemy.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Map map(10, 10);

  Robot enemy(100, 100, 15, 2, Team::kEnemy, 5, 5);

  Move move;
  move.SetLogger(&logger);

  REQUIRE(move.TryToMove(enemy, Direction::kLeft, map) == MoveResult::kMoved);

  REQUIRE(enemy.GetPosX() == 4);
  REQUIRE(enemy.GetPosY() == 5);

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() == "[GAME_INFO] Enemy moved from (5, 5) to (4, 5)\n");

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestMoveLoggerFiltering) {
  const std::string filename = "test_move_filter.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.Enable(LogLevel::kGameError);

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Map map(10, 10);

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  Move move;
  move.SetLogger(&logger);

  REQUIRE(move.TryToMove(robot, Direction::kRight, map) == MoveResult::kMoved);

  REQUIRE(!std::filesystem::exists(filename));

  map.GetCell(2, 0)->SetCellType(CellType::kWall);

  REQUIRE(move.TryToMove(robot, Direction::kRight, map) ==
          MoveResult::kBlocked);

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() == "[GAME_ERROR] Player cannot move: wall at (2, 0)\n");

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestGameMoveLoggerIntegration) {
  const std::string filename = "test_game_move.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kEasy);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));

  game.SetLogger(&logger);

  REQUIRE(game.PlayerMove(Direction::kRight));

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(
      content.str().find("[GAME_INFO] Player moved from (0, 0) to (1, 0)") !=
      std::string::npos);

  REQUIRE(content.str().find("[GAME_INFO] Enemy moved from") !=
          std::string::npos);

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestRobotLogger) {
  Logger<SingleFileLogWriter> logger;

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  REQUIRE(robot.GetLogger() == nullptr);

  robot.SetLogger(&logger);

  REQUIRE(robot.GetLogger() == &logger);

  robot.SetLogger(nullptr);

  REQUIRE(robot.GetLogger() == nullptr);
}

TEST_CASE(TestRobotExperienceLogger) {
  const std::string filename = "test_robot_experience.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  robot.SetLogger(&logger);

  REQUIRE(robot.AddExperience(5));

  REQUIRE(robot.GetCurrentExperience() == 5);
  REQUIRE(robot.GetRank() == 1);

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_INFO] Player gained 5 experience. Total: 5\n");

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestRobotRankLogger) {
  const std::string filename = "test_robot_rank.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  robot.SetLogger(&logger);

  REQUIRE(robot.AddExperience(10));

  REQUIRE(robot.GetRank() == 2);
  REQUIRE(robot.GetMaxHealth() == 110);
  REQUIRE(robot.GetHealth() == 110);
  REQUIRE(robot.GetMaxEnergy() == 110);
  REQUIRE(robot.GetEnergy() == 110);
  REQUIRE(robot.GetAttack() == 16);
  REQUIRE(robot.GetPendingUpgrades() == 1);

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str().find("[GAME_INFO] Player gained 10 experience") !=
          std::string::npos);

  REQUIRE(content.str().find("[GAME_INFO] Player rank increased from 1 to 2") !=
          std::string::npos);

  REQUIRE(content.str().find("max health = 110") != std::string::npos);

  REQUIRE(content.str().find("pending upgrades = 1") != std::string::npos);

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestRobotMultipleRankLogger) {
  const std::string filename = "test_robot_multiple_rank.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  robot.SetLogger(&logger);

  REQUIRE(robot.AddExperience(30));

  REQUIRE(robot.GetRank() == 4);
  REQUIRE(robot.GetMaxHealth() == 130);
  REQUIRE(robot.GetMaxEnergy() == 130);
  REQUIRE(robot.GetAttack() == 18);
  REQUIRE(robot.GetPendingUpgrades() == 3);

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str().find("rank increased from 1 to 2") !=
          std::string::npos);

  REQUIRE(content.str().find("rank increased from 2 to 3") !=
          std::string::npos);

  REQUIRE(content.str().find("rank increased from 3 to 4") !=
          std::string::npos);

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestRobotLearnAbilityLogger) {
  const std::string filename = "test_robot_learn.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  robot.SetLogger(&logger);

  REQUIRE(robot.AddExperience(10));

  REQUIRE(robot.ProcessUpgrade(UpgradeChoice::kLearnAbility, 0));

  REQUIRE(robot.GetInventory().GetInventorySize() == 1);
  REQUIRE(robot.GetPendingUpgrades() == 0);

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(
      content.str().find("[GAME_INFO] Player learned ability: AoE Attack") !=
      std::string::npos);

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestRobotUpgradeAbilityLogger) {
  const std::string filename = "test_robot_upgrade.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  robot.SetLogger(&logger);

  REQUIRE(robot.AddAbility(0));
  REQUIRE(robot.AddExperience(10));

  REQUIRE(robot.ProcessUpgrade(UpgradeChoice::kUpgradeAbility, 0));

  REQUIRE(robot.GetPendingUpgrades() == 0);

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(
      content.str().find("[GAME_INFO] Player upgraded ability: AoE Attack") !=
      std::string::npos);

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestRobotUpgradeErrorLogger) {
  const std::string filename = "test_robot_upgrade_error.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  robot.SetLogger(&logger);

  REQUIRE(!robot.ProcessUpgrade(UpgradeChoice::kLearnAbility, 0));

  REQUIRE(robot.GetPendingUpgrades() == 0);
  REQUIRE(robot.GetInventory().GetInventorySize() == 0);

  std::ifstream file(filename);

  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_ERROR] Player cannot process upgrade: "
          "no pending upgrades\n");

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestGameExistingRobotsLogger) {
  Logger<SingleFileLogWriter> logger;

  Game game(10, 10, Difficulty::kEasy);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(5, 5));
  REQUIRE(game.AddEnemyRobot(9, 9));

  for (Robot* robot : game.GetMap().GetRobots()) {
    REQUIRE(robot->GetLogger() == nullptr);
  }

  game.SetLogger(&logger);

  for (Robot* robot : game.GetMap().GetRobots()) {
    REQUIRE(robot->GetLogger() == &logger);
  }

  game.SetLogger(nullptr);

  for (Robot* robot : game.GetMap().GetRobots()) {
    REQUIRE(robot->GetLogger() == nullptr);
  }
}

TEST_CASE(TestGameNewRobotsLogger) {
  Logger<SingleFileLogWriter> logger;

  Game game(10, 10, Difficulty::kEasy);

  game.SetLogger(&logger);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(5, 5));
  REQUIRE(game.AddEnemyRobot(9, 9));

  for (Robot* robot : game.GetMap().GetRobots()) {
    REQUIRE(robot->GetLogger() == &logger);
  }
}

TEST_CASE(TestRobotLoggerReplacement) {
  Logger<SingleFileLogWriter> first_logger;
  Logger<SingleFileLogWriter> second_logger;

  Game first_game(10, 10, Difficulty::kEasy);
  Game second_game(10, 10, Difficulty::kEasy);

  first_game.SetLogger(&first_logger);
  second_game.SetLogger(&second_logger);

  REQUIRE(first_game.AddPlayerRobot(0, 0));
  REQUIRE(second_game.AddPlayerRobot(2, 2));

  auto player = first_game.ExtractPlayer();

  REQUIRE(player != nullptr);
  REQUIRE(player->GetLogger() == nullptr);

  REQUIRE(second_game.ReplacePlayer(player));

  REQUIRE(second_game.GetPlayer()->GetLogger() == &second_logger);

  REQUIRE(second_game.GetPlayer()->GetPosX() == 2);
  REQUIRE(second_game.GetPlayer()->GetPosY() == 2);
}

TEST_CASE(TestRobotLoggerSerialization) {
  Logger<SingleFileLogWriter> logger;

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  std::ostringstream before;
  robot.Serialize(before);

  robot.SetLogger(&logger);

  std::ostringstream after;
  robot.Serialize(after);

  REQUIRE(before.str() == after.str());

  std::istringstream input(after.str());

  auto loaded = Robot::Deserialize(input);

  REQUIRE(loaded != nullptr);
  REQUIRE(loaded->GetLogger() == nullptr);
}

TEST_CASE(TestAoEAttackLogger) {
  const std::string filename = "test_aoe_logger.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kNormal);

  REQUIRE(game.AddPlayerRobot(2, 2));
  REQUIRE(game.AddEnemyRobot(3, 2));
  REQUIRE(game.AddEnemyRobot(1, 3));
  REQUIRE(game.AddEnemyRobot(8, 8));

  REQUIRE(game.AddAbilityToPlayer(0));

  game.SetLogger(&logger);

  REQUIRE(game.PlayerUseAbility(0, {}));

  REQUIRE(game.GetPlayer()->GetEnergy() == 80);
  REQUIRE(!game.GetPlayer()->CanUseAbility());

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      if (robot->GetPosX() == 8 && robot->GetPosY() == 8) {
        REQUIRE(robot->GetHealth() == 100);
      } else {
        REQUIRE(robot->GetHealth() == 75);
      }
    }
  }

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str().find("Player used AoE Attack at (2, 2)") !=
          std::string::npos);

  REQUIRE(content.str().find("AoE Attack hit Enemy at (3, 2)") !=
          std::string::npos);

  REQUIRE(content.str().find("AoE Attack hit Enemy at (1, 3)") !=
          std::string::npos);

  REQUIRE(content.str().find("affected robots = 2, total damage = 50") !=
          std::string::npos);

  REQUIRE(content.str().find("Player received Overload status") !=
          std::string::npos);

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestAoEAttackShieldLogger) {
  const std::string filename = "test_aoe_shield_logger.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kNormal);

  REQUIRE(game.AddPlayerRobot(2, 2));
  REQUIRE(game.AddEnemyRobot(3, 2));

  REQUIRE(game.AddAbilityToPlayer(0));

  game.SetLogger(&logger);

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      robot->AddStatus(std::make_unique<ShieldStatus>(10));
    }
  }

  REQUIRE(game.PlayerUseAbility(0, {}));

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      REQUIRE(robot->GetHealth() == 85);
    }
  }

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str().find("actual damage: 15, health: 100 -> 85") !=
          std::string::npos);

  REQUIRE(content.str().find("affected robots = 1, total damage = 15") !=
          std::string::npos);

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestRangeAttackLogger) {
  const std::string filename = "test_range_logger.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kNormal);

  REQUIRE(game.AddPlayerRobot(2, 2));
  REQUIRE(game.AddEnemyRobot(4, 3));

  REQUIRE(game.AddAbilityToPlayer(1));

  game.SetLogger(&logger);

  REQUIRE(game.PlayerUseAbility(0, {4, 3}));

  REQUIRE(game.GetPlayer()->GetEnergy() == 90);

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      REQUIRE(robot->GetHealth() == 80);
    }
  }

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str().find("Player used RangeAttack from (2, 2)") !=
          std::string::npos);

  REQUIRE(content.str().find("on Enemy at (4, 3)") != std::string::npos);

  REQUIRE(content.str().find("actual damage: 20, health: 100 -> 80") !=
          std::string::npos);

  REQUIRE(content.str().find("Enemy at (4, 3) received Burning status") !=
          std::string::npos);

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestHealingLogger) {
  const std::string filename = "test_healing_logger.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Map map(10, 10);

  Robot robot(100, 100, 15, 2, Team::kPlayer, 2, 2);

  robot.SetLogger(&logger);

  REQUIRE(robot.TakeDamage(40));
  REQUIRE(robot.GetHealth() == 60);

  Healing healing;

  REQUIRE(healing.UseAbility(robot, map, {}));

  REQUIRE(robot.GetHealth() == 85);
  REQUIRE(robot.GetEnergy() == 85);

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_INFO] Player used Healing: restored 25 "
          "health, health: 60 -> 85, energy spent: 15\n");

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestHealingShieldLogger) {
  const std::string filename = "test_healing_shield.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Map map(10, 10);

  Robot robot(100, 100, 15, 2, Team::kPlayer, 2, 2);

  robot.SetLogger(&logger);

  REQUIRE(robot.TakeDamage(15));

  Healing healing;

  REQUIRE(healing.UseAbility(robot, map, {}));

  REQUIRE(robot.GetHealth() == 100);
  REQUIRE(robot.GetEnergy() == 85);

  REQUIRE(robot.TakeDamage(10));
  REQUIRE(robot.GetHealth() == 100);

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str().find("restored 15 health, health: 85 -> 100") !=
          std::string::npos);

  REQUIRE(content.str().find("Player received Shield status "
                             "from excess healing: 10") != std::string::npos);

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestTeleportationLogger) {
  const std::string filename = "test_teleport_logger.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Map map(10, 10);

  Robot robot(100, 100, 15, 2, Team::kPlayer, 2, 2);

  robot.SetLogger(&logger);

  Teleportation teleportation;

  REQUIRE(teleportation.UseAbility(robot, map, {6, 4}));

  REQUIRE(robot.GetPosX() == 6);
  REQUIRE(robot.GetPosY() == 4);
  REQUIRE(robot.GetEnergy() == 80);

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_INFO] Player used Teleportation "
          "from (2, 2) to (6, 4), energy spent: 20\n");

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestUpgradedTeleportationLogger) {
  const std::string filename = "test_upgraded_teleport.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Map map(10, 10);

  Robot robot(100, 100, 15, 2, Team::kPlayer, 2, 2);

  robot.SetLogger(&logger);

  Teleportation teleportation;

  REQUIRE(teleportation.UpgradeAbility());

  REQUIRE(teleportation.UseAbility(robot, map, {6, 4}));

  REQUIRE(robot.GetEnergy() == 85);

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_INFO] Player used Teleportation "
          "from (2, 2) to (6, 4), energy spent: 15\n");

  file.close();

  std::filesystem::remove(filename);
}

TEST_CASE(TestAbilityLoggerFiltering) {
  const std::string filename = "test_ability_filtering.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.Enable(LogLevel::kGameError);

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Map map(10, 10);

  Robot robot(100, 100, 15, 2, Team::kPlayer, 2, 2);

  robot.SetLogger(&logger);

  Healing healing;
  Teleportation teleportation;

  REQUIRE(robot.TakeDamage(30));

  REQUIRE(healing.UseAbility(robot, map, {}));

  REQUIRE(teleportation.UseAbility(robot, map, {4, 4}));

  REQUIRE(robot.GetHealth() == 95);
  REQUIRE(robot.GetEnergy() == 65);
  REQUIRE(robot.GetPosX() == 4);
  REQUIRE(robot.GetPosY() == 4);

  REQUIRE(!std::filesystem::exists(filename));
}

TEST_CASE(TestFailedAbilityNoSuccessLog) {
  const std::string filename = "test_failed_ability_logger.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.Enable(LogLevel::kGameInfo);

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Map map(10, 10);

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  robot.SetLogger(&logger);

  Teleportation teleportation;
  RangeAttack range_attack;
  Healing healing;
  AoEAttack aoe_attack;

  REQUIRE(!teleportation.UseAbility(robot, map, {9, 9}));

  REQUIRE(!range_attack.UseAbility(robot, map, {1, 1}));

  REQUIRE(robot.ConsumeEnergy(95));

  REQUIRE(!healing.UseAbility(robot, map, {}));

  REQUIRE(!aoe_attack.UseAbility(robot, map, {}));

  REQUIRE(robot.GetEnergy() == 5);
  REQUIRE(robot.GetPosX() == 0);
  REQUIRE(robot.GetPosY() == 0);

  REQUIRE(!std::filesystem::exists(filename));
}

TEST_CASE(TestAbilityLoggerInsufficientEnergy) {
  const std::string filename = "test_ability_energy.log";
  std::filesystem::remove(filename);

  LogSettings settings;
  settings.Enable(LogLevel::kGameError);

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);
  Map map(10, 10);

  robot.SetLogger(&logger);

  AoEAttack aoe;
  RangeAttack range;
  Healing healing;
  Teleportation teleportation;

  REQUIRE(robot.ConsumeEnergy(95));

  REQUIRE(!aoe.UseAbility(robot, map, {}));
  REQUIRE(!range.UseAbility(robot, map, {1, 1}));
  REQUIRE(!healing.UseAbility(robot, map, {}));
  REQUIRE(!teleportation.UseAbility(robot, map, {1, 1}));

  REQUIRE(robot.GetEnergy() == 5);
  REQUIRE(robot.GetHealth() == 100);
  REQUIRE(robot.GetPosX() == 0);
  REQUIRE(robot.GetPosY() == 0);

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_ERROR] Player cannot use AoE Attack: "
          "insufficient energy\n"
          "[GAME_ERROR] Player cannot use RangeAttack: "
          "insufficient energy\n"
          "[GAME_ERROR] Player cannot use Healing: "
          "insufficient energy\n"
          "[GAME_ERROR] Player cannot use Teleportation: "
          "insufficient energy\n");

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestAbilityLoggerInvalidSlot) {
  const std::string filename = "test_ability_slot.log";
  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);
  Map map(10, 10);

  robot.SetLogger(&logger);

  REQUIRE(!robot.UseAbility(0, map, {}));
  REQUIRE(robot.GetEnergy() == 100);

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_ERROR] Player cannot use ability: "
          "invalid slot\n");

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestAbilityLoggerOverload) {
  const std::string filename = "test_ability_overload.log";
  std::filesystem::remove(filename);

  LogSettings settings;
  settings.Enable(LogLevel::kGameError);

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);
  Map map(10, 10);

  robot.SetLogger(&logger);

  REQUIRE(robot.AddAbility(2));

  robot.AddStatus(std::make_unique<OverloadStatus>());

  REQUIRE(!robot.CanUseAbility());
  REQUIRE(!robot.UseAbility(0, map, {}));

  REQUIRE(robot.CanUseAbility());
  REQUIRE(robot.GetEnergy() == 100);

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_ERROR] Player cannot use ability: "
          "Overload status\n");

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestRangeAttackLoggerErrors) {
  const std::string filename = "test_range_errors.log";
  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kNormal);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));
  REQUIRE(game.AddAbilityToPlayer(1));

  game.SetLogger(&logger);

  REQUIRE(!game.PlayerUseAbility(0, {-1, 0}));
  REQUIRE(!game.PlayerUseAbility(0, {0, 0}));
  REQUIRE(!game.PlayerUseAbility(0, {9, 9}));
  REQUIRE(!game.PlayerUseAbility(0, {1, 1}));

  REQUIRE(game.GetPlayer()->GetEnergy() == 100);
  REQUIRE(!game.IsAbilityUsedThisTurn());

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_ERROR] Player cannot use RangeAttack: "
          "target is out of map bounds\n"
          "[GAME_ERROR] Player cannot use RangeAttack: "
          "cannot attack itself\n"
          "[GAME_ERROR] Player cannot use RangeAttack: "
          "target is out of range\n"
          "[GAME_ERROR] Player cannot use RangeAttack: "
          "no robot at target position\n");

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestTeleportationLoggerErrors) {
  const std::string filename = "test_teleport_errors.log";
  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kNormal);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(2, 0));
  REQUIRE(game.AddFactory(3, 3, 10));
  REQUIRE(game.AddAbilityToPlayer(3));

  game.GetMap().GetCell(1, 0)->SetCellType(CellType::kWall);

  game.SetLogger(&logger);

  REQUIRE(!game.PlayerUseAbility(0, {-1, 0}));
  REQUIRE(!game.PlayerUseAbility(0, {1, 0}));
  REQUIRE(!game.PlayerUseAbility(0, {2, 0}));
  REQUIRE(!game.PlayerUseAbility(0, {3, 3}));
  REQUIRE(!game.PlayerUseAbility(0, {9, 9}));

  REQUIRE(game.GetPlayer()->GetPosX() == 0);
  REQUIRE(game.GetPlayer()->GetPosY() == 0);
  REQUIRE(game.GetPlayer()->GetEnergy() == 100);

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_ERROR] Player cannot use Teleportation: "
          "out of map bounds\n"
          "[GAME_ERROR] Player cannot use Teleportation: "
          "destination is a wall\n"
          "[GAME_ERROR] Player cannot use Teleportation: "
          "destination is occupied\n"
          "[GAME_ERROR] Player cannot use Teleportation: "
          "destination is a factory\n"
          "[GAME_ERROR] Player cannot use Teleportation: "
          "destination is out of range\n");

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestSingleAbilityModifierLogger) {
  const std::string filename = "test_single_ability_log.log";
  std::filesystem::remove(filename);

  LogSettings settings;
  settings.Enable(LogLevel::kGameError);

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kNormal);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));
  REQUIRE(game.AddAbilityToPlayer(2));

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kSingleAbilityPerTurn));

  game.SetModifiers(modifiers);
  game.SetLogger(&logger);

  REQUIRE(game.PlayerUseAbility(0, {}));
  REQUIRE(game.IsAbilityUsedThisTurn());

  REQUIRE(!game.PlayerUseAbility(0, {}));
  REQUIRE(game.GetPlayer()->GetEnergy() == 85);

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_ERROR] Player cannot use ability: "
          "only one ability per turn is allowed\n");

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestDisableUpgradeModifierLogger) {
  const std::string filename = "test_disable_upgrade_log.log";
  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kNormal);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));
  REQUIRE(game.AddAbilityToPlayer(0));

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kDisableAbilityUpgrade));

  game.SetModifiers(modifiers);

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kPlayer) {
      REQUIRE(robot->AddExperience(10));
    }
  }

  game.SetLogger(&logger);

  REQUIRE(game.GetPlayerPendingUpgrades() == 1);

  REQUIRE(!game.PlayerProcessUpgrade(UpgradeChoice::kUpgradeAbility, 0));

  REQUIRE(game.GetPlayerPendingUpgrades() == 1);

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_ERROR] Player cannot upgrade ability: "
          "disabled by modifier\n");

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestFactorySpawnLogger) {
  const std::string filename = "test_factory_spawn.log";
  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kNormal);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddFactory(5, 5, 2));

  game.SetLogger(&logger);

  RobotFactory* factory = game.GetMap().GetFactories().front();

  REQUIRE(!factory->UpdateAndTrySpawn(game));
  REQUIRE(!std::filesystem::exists(filename));

  REQUIRE(factory->UpdateAndTrySpawn(game));

  REQUIRE(game.GetMap().GetRobots().size() == 2);
  REQUIRE(factory->GetMoveCount() == 0);

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      REQUIRE(robot->GetPosX() == 4);
      REQUIRE(robot->GetPosY() == 4);
      REQUIRE(robot->GetLogger() == &logger);
    }
  }

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_INFO] Factory at (5, 5) "
          "spawned Enemy at (4, 4)\n");

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestFactoryBlockedLogger) {
  const std::string filename = "test_factory_blocked.log";
  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kNormal);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddFactory(5, 5, 1));

  for (int x = 4; x <= 7; ++x) {
    for (int y = 4; y <= 7; ++y) {
      if (x >= 5 && x <= 6 && y >= 5 && y <= 6) {
        continue;
      }

      game.GetMap().GetCell(x, y)->SetCellType(CellType::kWall);
    }
  }

  game.SetLogger(&logger);

  RobotFactory* factory = game.GetMap().GetFactories().front();

  REQUIRE(!factory->UpdateAndTrySpawn(game));
  REQUIRE(game.GetMap().GetRobots().size() == 1);
  REQUIRE(factory->GetMoveCount() == 0);

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_ERROR] Factory at (5, 5) "
          "cannot spawn: no free cells\n");

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestSessionModifiersLogger) {
  const std::string filename = "test_session_modifiers.log";

  for (Difficulty difficulty :
       {Difficulty::kEasy, Difficulty::kNormal, Difficulty::kHard}) {
    std::filesystem::remove(filename);

    LogSettings settings;
    settings.Enable(LogLevel::kGameInfo);

    Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

    GameSession<FileLevelGenerator, 3> session(difficulty);

    session.SetLogger(&logger);
    session.StartNewGame();

    const GameModifiers& modifiers = session.GetModifiers();

    DifficultySettings difficulty_settings(difficulty);

    REQUIRE(modifiers.GetCount() == difficulty_settings.GetModifierCount());

    std::string expected;

    if (modifiers.GetCount() == 0) {
      expected = "[GAME_INFO] Active modifiers: None\n";
    } else {
      for (GameModifier modifier : modifiers.GetModifiers()) {
        expected += "[GAME_INFO] Active modifier: " +
                    modifiers.GetModifierName(modifier) + "\n";
      }
    }

    std::ifstream file(filename);
    REQUIRE(file.is_open());

    std::ostringstream content;
    content << file.rdbuf();

    REQUIRE(content.str() == expected);

    file.close();
    std::filesystem::remove(filename);
  }
}

TEST_CASE(TestRandomStatusLogger) {
  const std::string filename = "test_random_status.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.Enable(LogLevel::kGameInfo);

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kNormal);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kRandomStatusPerTurn));

  game.SetModifiers(modifiers);
  game.SetLogger(&logger);

  game.ProcessStartTurn();

  REQUIRE(game.IsTurnStarted());

  game.ProcessStartTurn();
  game.ProcessStartTurn();

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::string line;

  REQUIRE(static_cast<bool>(std::getline(file, line)));

  REQUIRE(line == "[GAME_INFO] Turn 1: Player received random status Slow" ||
          line == "[GAME_INFO] Turn 1: Player received random status Burning" ||
          line == "[GAME_INFO] Turn 1: Player received random status Shield" ||
          line == "[GAME_INFO] Turn 1: Player received random status Overload");

  REQUIRE(!std::getline(file, line));

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestEnemyDestroyedLogger) {
  const std::string filename = "test_enemy_destroyed.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.Enable(LogLevel::kGameInfo);

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kNormal);

  REQUIRE(game.AddPlayerRobot(2, 2));
  REQUIRE(game.AddEnemyRobot(3, 2));
  REQUIRE(game.AddAbilityToPlayer(0));

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      robot->TakeDamage(90);
      REQUIRE(robot->GetHealth() == 10);
    }
  }

  game.SetLogger(&logger);

  REQUIRE(game.PlayerUseAbility(0, {}));

  REQUIRE(game.GetMap().GetRobots().size() == 1);
  REQUIRE(game.GetState() == GameState::kPlayerWon);

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str().find("[GAME_INFO] Enemy at (3, 2) destroyed\n") !=
          std::string::npos);

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestPreservedStatusesLogger) {
  const std::string filename = "test_preserved_statuses.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  robot.SetLogger(&logger);

  robot.AddStatus(std::make_unique<OverloadStatus>());
  robot.AddStatus(std::make_unique<SlowStatus>(2));

  REQUIRE(robot.ConsumeEnergy(40));
  REQUIRE(!robot.CanUseAbility());
  REQUIRE(!robot.CanMove());

  robot.PrepareForNextLevel(true);

  REQUIRE(robot.GetEnergy() == 100);
  REQUIRE(!robot.CanUseAbility());
  REQUIRE(!robot.CanMove());

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_INFO] Player statuses "
          "preserved between levels: 2\n");

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestClearedStatusesLogger) {
  const std::string filename = "test_cleared_statuses.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  robot.SetLogger(&logger);

  robot.AddStatus(std::make_unique<OverloadStatus>());
  robot.AddStatus(std::make_unique<SlowStatus>(2));

  REQUIRE(robot.ConsumeEnergy(40));
  REQUIRE(!robot.CanUseAbility());
  REQUIRE(!robot.CanMove());

  robot.PrepareForNextLevel(false);

  REQUIRE(robot.GetEnergy() == 100);
  REQUIRE(robot.CanUseAbility());
  REQUIRE(robot.CanMove());

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_INFO] Player statuses "
          "cleared between levels: 2\n");

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestFactoryLoggerFiltering) {
  const std::string filename = "test_factory_filtering.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.Enable(LogLevel::kGameError);

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kNormal);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddFactory(5, 5, 1));

  game.SetLogger(&logger);

  RobotFactory* factory = game.GetMap().GetFactories().front();

  REQUIRE(factory->UpdateAndTrySpawn(game));
  REQUIRE(game.GetMap().GetRobots().size() == 2);

  REQUIRE(!std::filesystem::exists(filename));
}

TEST_CASE(TestLoggerAfterLevelTransition) {
  const std::string filename = "test_level_logger.log";
  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  GameSession<FileLevelGenerator, 3> session(Difficulty::kEasy);

  session.SetLogger(&logger);
  session.StartNewGame();

  Game& game = session.GetGame();

  REQUIRE(game.GetLogger() == &logger);

  const Robot* old_player = game.GetPlayer();

  REQUIRE(old_player != nullptr);
  REQUIRE(old_player->GetLogger() == &logger);

  REQUIRE(game.AddAbilityToPlayer(2));

  // Уничтожаем противников для проверки перехода.
  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      robot->TakeDamage(robot->GetHealth());
    }
  }

  // Применение способности запускает очистку
  // уничтоженных противников и проверку победы.
  REQUIRE(game.PlayerUseAbility(1, {}));

  REQUIRE(game.GetState() == GameState::kPlayerWon);
  REQUIRE(session.AdvanceLevel());
  REQUIRE(session.GetCurrentLevel() == 2);

  Game& next_game = session.GetGame();

  REQUIRE(next_game.GetLogger() == &logger);
  REQUIRE(next_game.GetPlayer() == old_player);
  REQUIRE(next_game.GetState() == GameState::kInProgress);

  for (Robot* robot : next_game.GetMap().GetRobots()) {
    REQUIRE(robot->GetLogger() == &logger);
  }

  REQUIRE(next_game.PlayerUseAbility(1, {}));

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str().find("Player statuses cleared between levels") !=
          std::string::npos);

  REQUIRE(content.str().find("Player used Healing") != std::string::npos);

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestLoggerTransitionWithStatuses) {
  const std::string filename = "test_transition_statuses.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  GameSession<FileLevelGenerator, 3> session(Difficulty::kEasy);

  session.SetLogger(&logger);
  session.StartNewGame();

  Game& game = session.GetGame();

  GameModifiers modifiers;

  REQUIRE(modifiers.AddModifier(GameModifier::kKeepStatusesBetweenLevels));

  game.SetModifiers(modifiers);

  REQUIRE(game.AddAbilityToPlayer(2));

  Robot* player = nullptr;

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kPlayer) {
      player = robot;
    } else {
      robot->TakeDamage(robot->GetHealth());
    }
  }

  REQUIRE(player != nullptr);
  REQUIRE(game.PlayerUseAbility(1, {}));
  REQUIRE(game.GetState() == GameState::kPlayerWon);

  player->AddStatus(std::make_unique<OverloadStatus>());
  player->AddStatus(std::make_unique<SlowStatus>(2));

  REQUIRE(!player->CanUseAbility());
  REQUIRE(!player->CanMove());

  REQUIRE(session.AdvanceLevel());

  Game& next_game = session.GetGame();

  REQUIRE(next_game.GetPlayer() == player);
  REQUIRE(player->GetLogger() == &logger);
  REQUIRE(!player->CanUseAbility());
  REQUIRE(!player->CanMove());

  REQUIRE(next_game.HasModifier(GameModifier::kKeepStatusesBetweenLevels));

  REQUIRE(!next_game.PlayerUseAbility(0, {}));
  REQUIRE(player->CanUseAbility());

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str().find("Player statuses preserved between levels") !=
          std::string::npos);

  REQUIRE(content.str().find("[GAME_ERROR] Player cannot use ability: "
                             "Overload status") != std::string::npos);

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestLoggingAfterSaveLoadIntegration) {
  const std::string filename = "test_loaded_game_logger.log";

  const std::string save_filename = "test_loaded_game_logger.save";

  std::filesystem::remove(filename);
  std::filesystem::remove(save_filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  GameSession<FileLevelGenerator, 3> session(Difficulty::kEasy);

  session.SetLogger(&logger);
  session.StartNewGame();

  SaveSystem save_system;

  save_system.Save(session, save_filename);

  REQUIRE(std::filesystem::exists(save_filename));

  save_system.Load(session, save_filename);

  REQUIRE(session.GetLogger() == &logger);
  REQUIRE(session.GetCurrentLevel() == 1);

  Game& game = session.GetGame();

  REQUIRE(game.GetLogger() == &logger);

  for (Robot* robot : game.GetMap().GetRobots()) {
    REQUIRE(robot->GetLogger() == &logger);
  }

  // Удаляем старый лог, чтобы проверить именно
  // события после загрузки.
  std::filesystem::remove(filename);

  REQUIRE(!game.PlayerUseAbility(99, {}));
  REQUIRE(game.PlayerUseAbility(0, {}));

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str().find("[GAME_ERROR] Player cannot use ability: "
                             "invalid slot") != std::string::npos);

  REQUIRE(content.str().find("[GAME_INFO] Player used AoE Attack") !=
          std::string::npos);

  file.close();

  std::filesystem::remove(filename);
  std::filesystem::remove(save_filename);
}

TEST_CASE(TestLoggerAfterFailedLoad) {
  const std::string filename = "test_failed_load_logger.log";

  const std::string save_filename = "test_failed_load_logger.save";

  std::filesystem::remove(filename);
  std::filesystem::remove(save_filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  GameSession<FileLevelGenerator, 3> session(Difficulty::kEasy);

  session.SetLogger(&logger);
  session.StartNewGame();

  const Game* old_game = &session.GetGame();
  const Robot* old_player = old_game->GetPlayer();

  std::ostringstream before;
  session.Serialize(before);

  {
    std::ofstream file(save_filename);
    file << "INVALID SAVE FILE\n";
  }

  SaveSystem save_system;

  bool exception_caught = false;

  try {
    save_system.Load(session, save_filename);
  } catch (const std::exception&) {
    exception_caught = true;
  }

  REQUIRE(exception_caught);
  REQUIRE(&session.GetGame() == old_game);
  REQUIRE(session.GetGame().GetPlayer() == old_player);
  REQUIRE(session.GetLogger() == &logger);
  REQUIRE(session.GetGame().GetLogger() == &logger);
  REQUIRE(old_player->GetLogger() == &logger);

  std::ostringstream after;
  session.Serialize(after);

  REQUIRE(before.str() == after.str());

  std::filesystem::remove(filename);

  REQUIRE(!session.GetGame().PlayerUseAbility(99, {}));

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_ERROR] Player cannot use ability: "
          "invalid slot\n");

  file.close();

  std::filesystem::remove(filename);
  std::filesystem::remove(save_filename);
}

TEST_CASE(TestDisabledLoggerAfterLoad) {
  const std::string filename = "test_disabled_loaded_logger.log";

  const std::string save_filename = "test_disabled_loaded_logger.save";

  std::filesystem::remove(filename);
  std::filesystem::remove(save_filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  GameSession<FileLevelGenerator, 3> session(Difficulty::kEasy);

  session.SetLogger(&logger);
  session.StartNewGame();

  SaveSystem save_system;

  save_system.Save(session, save_filename);

  settings.DisableAll();
  logger.SetSettings(settings);

  std::filesystem::remove(filename);

  save_system.Load(session, save_filename);

  Game& game = session.GetGame();

  REQUIRE(game.GetLogger() == &logger);
  REQUIRE(logger.GetSettings().IsEmpty());

  REQUIRE(!game.PlayerUseAbility(99, {}));
  REQUIRE(game.PlayerUseAbility(0, {}));

  REQUIRE(game.GetPlayer()->GetEnergy() == 80);
  REQUIRE(!std::filesystem::exists(filename));

  std::filesystem::remove(save_filename);
}

TEST_CASE(TestDifferentLoggersAfterPlayerTransfer) {
  const std::string first_filename = "test_transfer_first.log";

  const std::string second_filename = "test_transfer_second.log";

  std::filesystem::remove(first_filename);
  std::filesystem::remove(second_filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> first_logger(settings,
                                           SingleFileLogWriter(first_filename));

  Logger<SingleFileLogWriter> second_logger(
      settings, SingleFileLogWriter(second_filename));

  Game first_game(10, 10, Difficulty::kEasy);
  Game second_game(10, 10, Difficulty::kEasy);

  REQUIRE(first_game.AddPlayerRobot(0, 0));
  REQUIRE(first_game.AddEnemyRobot(1, 0));
  REQUIRE(first_game.AddAbilityToPlayer(0));

  REQUIRE(second_game.AddPlayerRobot(2, 2));
  REQUIRE(second_game.AddEnemyRobot(9, 9));

  first_game.SetLogger(&first_logger);
  second_game.SetLogger(&second_logger);

  for (Robot* robot : first_game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      robot->TakeDamage(robot->GetHealth());
    }
  }

  REQUIRE(first_game.PlayerUseAbility(0, {}));
  REQUIRE(first_game.GetState() == GameState::kPlayerWon);

  const Robot* original_player = first_game.GetPlayer();

  REQUIRE(first_game.TransferPlayerTo(second_game));

  REQUIRE(second_game.GetPlayer() == original_player);

  REQUIRE(second_game.GetPlayer()->GetLogger() == &second_logger);

  REQUIRE(first_game.GetPlayer()->GetLogger() == &first_logger);

  REQUIRE(second_game.GetPlayer()->GetPosX() == 2);
  REQUIRE(second_game.GetPlayer()->GetPosY() == 2);

  std::filesystem::remove(first_filename);

  REQUIRE(!second_game.PlayerUseAbility(99, {}));

  REQUIRE(!std::filesystem::exists(first_filename));

  std::ifstream file(second_filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str().find("Player statuses cleared between levels") !=
          std::string::npos);

  REQUIRE(content.str().find("[GAME_ERROR] Player cannot use ability: "
                             "invalid slot") != std::string::npos);

  file.close();

  std::filesystem::remove(first_filename);
  std::filesystem::remove(second_filename);
}

TEST_CASE(TestLoggerWriteFailure) {
  const std::string directory = "test_logger_missing_directory";

  std::filesystem::remove_all(directory);

  const std::string filename = directory + "/game.log";

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  REQUIRE(!logger.Log(LogLevel::kGameInfo, "Test message"));

  REQUIRE(!std::filesystem::exists(filename));

  settings.DisableAll();
  logger.SetSettings(settings);

  REQUIRE(logger.Log(LogLevel::kGameInfo, "Disabled message"));

  REQUIRE(!std::filesystem::exists(filename));
}

TEST_CASE(TestGameWithUnavailableLogger) {
  const std::string directory = "test_game_missing_log_directory";

  std::filesystem::remove_all(directory);

  const std::string filename = directory + "/game.log";

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kEasy);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));
  REQUIRE(game.AddAbilityToPlayer(0));

  game.SetLogger(&logger);

  REQUIRE(game.PlayerUseAbility(0, {}));

  REQUIRE(game.GetPlayer()->GetEnergy() == 80);
  REQUIRE(!game.GetPlayer()->CanUseAbility());

  REQUIRE(game.GetState() == GameState::kInProgress);

  REQUIRE(!std::filesystem::exists(filename));
}

TEST_CASE(TestDeadRobotAbilityLogger) {
  const std::string filename = "test_dead_robot_ability.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Robot robot(100, 100, 15, 2, Team::kPlayer, 0, 0);

  Map map(10, 10);

  robot.TakeDamage(100);

  REQUIRE(robot.GetHealth() == 0);

  robot.SetLogger(&logger);

  AoEAttack aoe;
  RangeAttack range;
  Healing healing;
  Teleportation teleportation;

  REQUIRE(!aoe.UseAbility(robot, map, {}));
  REQUIRE(!range.UseAbility(robot, map, {1, 1}));
  REQUIRE(!healing.UseAbility(robot, map, {}));
  REQUIRE(!teleportation.UseAbility(robot, map, {1, 1}));

  REQUIRE(robot.GetHealth() == 0);
  REQUIRE(robot.GetEnergy() == 100);

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_ERROR] Player cannot use AoE Attack: "
          "robot is dead\n"
          "[GAME_ERROR] Player cannot use RangeAttack: "
          "robot is dead\n"
          "[GAME_ERROR] Player cannot use Healing: "
          "robot is dead\n"
          "[GAME_ERROR] Player cannot use Teleportation: "
          "robot is dead\n");

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestFinishedGameAbilityLogger) {
  const std::string filename = "test_finished_game.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kEasy);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(1, 0));
  REQUIRE(game.AddAbilityToPlayer(0));

  for (Robot* robot : game.GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      robot->TakeDamage(robot->GetHealth());
    }
  }

  REQUIRE(game.PlayerUseAbility(0, {}));

  REQUIRE(game.GetState() == GameState::kPlayerWon);

  game.SetLogger(&logger);

  int energy = game.GetPlayer()->GetEnergy();

  REQUIRE(!game.PlayerUseAbility(0, {}));

  REQUIRE(game.GetPlayer()->GetEnergy() == energy);

  REQUIRE(game.GetState() == GameState::kPlayerWon);

  std::ifstream file(filename);
  REQUIRE(file.is_open());

  std::ostringstream content;
  content << file.rdbuf();

  REQUIRE(content.str() ==
          "[GAME_ERROR] Player cannot use ability: "
          "game is finished\n");

  file.close();
  std::filesystem::remove(filename);
}

TEST_CASE(TestGameLoggerDetachment) {
  const std::string filename = "test_detached_logger.log";

  std::filesystem::remove(filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SingleFileLogWriter> logger(settings, SingleFileLogWriter(filename));

  Game game(10, 10, Difficulty::kEasy);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));
  REQUIRE(game.AddAbilityToPlayer(0));

  game.SetLogger(&logger);

  REQUIRE(game.GetLogger() == &logger);

  game.SetLogger(nullptr);

  REQUIRE(game.GetLogger() == nullptr);

  for (Robot* robot : game.GetMap().GetRobots()) {
    REQUIRE(robot->GetLogger() == nullptr);
  }

  REQUIRE(!game.PlayerUseAbility(99, {}));
  REQUIRE(game.PlayerUseAbility(0, {}));

  REQUIRE(game.GetPlayer()->GetEnergy() == 80);

  REQUIRE(!std::filesystem::exists(filename));

  game.PlayerMove(Direction::kRight);

  REQUIRE(!std::filesystem::exists(filename));
}

TEST_CASE(TestSplitGameLoggerIntegration) {
  const std::string info_filename = "test_split_game_info.log";

  const std::string error_filename = "test_split_game_errors.log";

  std::filesystem::remove(info_filename);
  std::filesystem::remove(error_filename);

  LogSettings settings;
  settings.EnableAll();

  Logger<SplitFileLogWriter> logger(
      settings, SplitFileLogWriter(info_filename, error_filename));

  Game game(10, 10, Difficulty::kEasy);

  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddEnemyRobot(9, 9));
  REQUIRE(game.AddAbilityToPlayer(0));

  game.SetLogger(&logger);

  REQUIRE(!game.PlayerUseAbility(99, {}));
  REQUIRE(game.PlayerUseAbility(0, {}));
  REQUIRE(!game.PlayerUseAbility(0, {}));

  std::ifstream info_file(info_filename);
  std::ifstream error_file(error_filename);

  REQUIRE(info_file.is_open());
  REQUIRE(error_file.is_open());

  std::ostringstream info;
  std::ostringstream errors;

  info << info_file.rdbuf();
  errors << error_file.rdbuf();

  REQUIRE(info.str().find("[GAME_INFO] Player used AoE Attack") !=
          std::string::npos);

  REQUIRE(info.str().find("[GAME_ERROR]") == std::string::npos);

  REQUIRE(errors.str().find("[GAME_INFO]") == std::string::npos);

  REQUIRE(errors.str() ==
          "[GAME_ERROR] Player cannot use ability: "
          "invalid slot\n"
          "[GAME_ERROR] Player cannot use ability: "
          "Overload status\n");

  info_file.close();
  error_file.close();

  std::filesystem::remove(info_filename);
  std::filesystem::remove(error_filename);
}

TEST_CASE(TestFixedEnemyAbilities) {
  FileLevelGenerator generator;
  for (int level = 1; level <= 3; ++level) {
    auto first = generator.Generate(level);
    auto second = generator.Generate(level);
    std::ostringstream a, b;
    first->Serialize(a);
    second->Serialize(b);
    REQUIRE(a.str() == b.str());
    for (auto* factory : first->GetMap().GetFactories()) {
      REQUIRE(factory->GetAbilityId() == 2);
    }
  }
  Game game(10, 10);
  REQUIRE(game.AddPlayerRobot(0, 0));
  REQUIRE(game.AddFactory(5, 5, 1, 3));
  std::ostringstream saved;
  game.Serialize(saved);
  std::istringstream input(saved.str());
  auto restored = Game::Deserialize(input);
  auto* factory = restored->GetMap().GetFactories().front();
  REQUIRE(factory->GetAbilityId() == 3);
  REQUIRE(factory->UpdateAndTrySpawn(*restored));
  for (auto* robot : restored->GetMap().GetRobots()) {
    if (robot->GetTeam() == Team::kEnemy) {
      REQUIRE(robot->GetInventory().GetAbility(0)->GetId() == 3);
    }
  }
  REQUIRE(!game.AddEnemyRobot(1, 1, 99));
}

int main() {
  TestFixedEnemyAbilities();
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

  TestGameModifiers();
  TestRandomGameModifiers();
  TestDifficultyModifiers();
  TestModifiersBetweenLevels();

  TestSingleAbilityPerTurn();
  TestFailedAbilityDoesNotConsumeLimit();
  TestUnlimitedAbilitiesWithoutModifier();

  TestRandomStatusFactory();
  TestRandomStatusPerTurn();
  TestNoRandomStatusWithoutModifier();

  TestKeepRobotStatuses();
  TestClearRobotStatuses();
  TestKeepStatusesBetweenLevels();

  TestDisableAbilityUpgrade();
  TestLearnAbilityWithDisabledUpgrade();
  TestUpgradeAbilityWithoutModifier();

  TestModifiersSerialization();
  TestInvalidModifiersDeserialization();
  TestAbilityLimitSerialization();
  TestEmptyModifiersSerialization();
  TestSaveSystemModifiers();
  TestLegacySaveVersion2();

  TestSingleTurnStart();
  TestAbilityStartsTurn();
  TestTurnStartSerialization();
  TestCombinedTurnModifiers();
  TestLegacySaveVersion3();
  TestInvalidTurnFlags();

  // Visual style tests
  TestStandardVisualStyle();
  TestVisualHighlightEnemies();
  TestVisualHighlightWalls();
  TestVisualHighlightTraps();
  TestVisualModeSwitching();

  // Visual configuration tests
  TestVisualConfigLoad();
  TestVisualConfigInvalid();
  TestVisualConfigMissing();
  TestVisualConfigInheritance();
  TestVisualConfigReload();
  TestConfigurableVisualStyle();

  // Template and controller tests
  TestVisualTemplate();
  TestVisualModePersistence();

  // Input and regression tests
  TestVisualControlConfig();
  TestVisualSwitchCommand();
  TestVisualSwitchDoesNotChangeGame();

  TestLogSettings();
  TestLogSettingsAllCombinations();
  TestLoggerSingleFile();
  TestLoggerSplitFiles();
  TestLoggerFiltering();
  TestLoggerDisabled();
  TestLoggerInterface();
  TestLoggerChangeSettings();

  TestGameLogger();
  TestGameSessionLogger();
  TestLoggerDoesNotChangeSerialization();
  TestLoggerAfterLoad();
  TestLoggerAfterDeserialize();

  TestMoveLoggerSuccess();
  TestMoveLoggerWall();
  TestMoveLoggerOutOfBounds();
  TestMoveLoggerEnergy();
  TestMoveLoggerEnemy();
  TestMoveLoggerFiltering();
  TestGameMoveLoggerIntegration();

  TestRobotLogger();
  TestRobotExperienceLogger();
  TestRobotRankLogger();
  TestRobotMultipleRankLogger();
  TestRobotLearnAbilityLogger();
  TestRobotUpgradeAbilityLogger();
  TestRobotUpgradeErrorLogger();
  TestGameExistingRobotsLogger();
  TestGameNewRobotsLogger();
  TestRobotLoggerReplacement();
  TestRobotLoggerSerialization();

  TestAoEAttackLogger();
  TestAoEAttackShieldLogger();
  TestRangeAttackLogger();
  TestHealingLogger();
  TestHealingShieldLogger();
  TestTeleportationLogger();
  TestUpgradedTeleportationLogger();
  TestAbilityLoggerFiltering();
  TestFailedAbilityNoSuccessLog();

  TestAbilityLoggerInsufficientEnergy();
  TestAbilityLoggerInvalidSlot();
  TestAbilityLoggerOverload();
  TestRangeAttackLoggerErrors();
  TestTeleportationLoggerErrors();
  TestSingleAbilityModifierLogger();
  TestDisableUpgradeModifierLogger();

  TestFactorySpawnLogger();
  TestFactoryBlockedLogger();
  TestSessionModifiersLogger();
  TestRandomStatusLogger();
  TestEnemyDestroyedLogger();
  TestPreservedStatusesLogger();
  TestClearedStatusesLogger();
  TestFactoryLoggerFiltering();

  TestLoggerAfterLevelTransition();
  TestLoggerTransitionWithStatuses();
  TestLoggingAfterSaveLoadIntegration();
  TestLoggerAfterFailedLoad();
  TestDisabledLoggerAfterLoad();
  TestDifferentLoggersAfterPlayerTransfer();

  TestLoggerWriteFailure();
  TestGameWithUnavailableLogger();
  TestDeadRobotAbilityLogger();
  TestFinishedGameAbilityLogger();
  TestGameLoggerDetachment();
  TestSplitGameLoggerIntegration();

  std::cout << "\nALL UNIT TESTS PASSED SUCCESSFULLY!\n";

  return 0;
}