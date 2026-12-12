#include <cstdlib>
#include <format>
#include <iostream>

#include "../../abilities/Ability.h"
#include "Cell.h"
#include "Game.h"
#include "InputSystem.h"
#include "Map.h"
#include "Robot.h"

template <typename Style>
void Visual<Style>::Render(const Game& game, const InputSystem& input_system,
                           const std::string& message, int current_level,
                           int level_count) const {
  std::system("clear");

  RenderLevel(game, current_level, level_count);
  RenderModifiers(game);

  std::cout << "Visual mode: " << GetModeName() << "\n\n";

  RenderPlayer(game);
  RenderMap(game);
  RenderControls(input_system);
  RenderUpgrades(game, input_system);

  if (!message.empty()) {
    std::cout << '\n' << message << '\n';
  }

  if (game.GetState() == GameState::kInProgress) {
    std::cout << "\nEnter command: ";
  }
}

template <typename Style>
void Visual<Style>::RenderPlayer(const Game& game) const {
  const Robot* player = game.GetPlayer();

  if (!player) {
    return;
  }

  auto robots = game.GetMap().GetRobots();

  std::cout << std::format(
      "[Move: {}] Player [Rank: {} | Health: {}/{} | "
      "Energy: {}/{} | Exp: {}/{} | Speed: {} | Enemies: {}]\n\n",
      game.GetMoveCount(), player->GetRank(), player->GetHealth(),
      player->GetMaxHealth(), player->GetEnergy(), player->GetMaxEnergy(),
      player->GetCurrentExperience(), player->GetExperienceToRankUp(),
      player->GetSpeed(), robots.empty() ? 0 : robots.size() - 1);

  std::cout << "Inventory: ";

  const auto& inventory = player->GetInventory();

  if (inventory.GetInventorySize() == 0) {
    std::cout << "[Empty]";
  } else {
    for (int i = 0; i < inventory.GetInventorySize(); ++i) {
      const Ability* ability = inventory.GetAbility(i);

      if (ability) {
        std::cout << i + 1 << ": " << ability->GetName() << "  ";
      }
    }
  }

  std::cout << "\n\n";
}

template <typename Style>
void Visual<Style>::RenderMap(const Game& game) const {
  const Map& map = game.GetMap();
  const Robot* player = game.GetPlayer();

  auto robots = map.GetRobots();

  for (int y = 0; y < map.GetHeight(); ++y) {
    for (int x = 0; x < map.GetWidth(); ++x) {
      const Cell* cell = map.GetCell(x, y);

      if (cell->IsVisible()) {
        bool robot_found = false;

        for (const auto* robot : robots) {
          if (x == robot->GetPosX() && y == robot->GetPosY()) {
            if (robot == player) {
              RenderEntity(VisualEntity::kPlayer);
            } else {
              RenderEntity(VisualEntity::kEnemy);
            }

            robot_found = true;
            break;
          }
        }

        if (robot_found) {
          continue;
        }

        switch (cell->GetCellType()) {
          case CellType::kWall:
            RenderEntity(VisualEntity::kWall);
            break;

          case CellType::kFactory:
            RenderEntity(VisualEntity::kFactory);
            break;

          case CellType::kFree:
            if (mode_ == VisualMode::kHighlightTraps && cell->HasTraps()) {
              RenderEntity(VisualEntity::kTrap);
            } else if (cell->GetMoveCost() == 1) {
              RenderEntity(VisualEntity::kFree);
            } else {
              RenderEntity(VisualEntity::kDifficultTerrain);
            }
            break;
        }

      } else if (cell->IsDiscovered()) {
        switch (cell->GetCellType()) {
          case CellType::kWall:
            RenderEntity(VisualEntity::kDiscoveredWall);
            break;

          case CellType::kFactory:
            RenderEntity(VisualEntity::kDiscoveredFactory);
            break;

          default:
            RenderEntity(VisualEntity::kUnknown);
            break;
        }

      } else {
        RenderEntity(VisualEntity::kUnknown);
      }
    }

    std::cout << '\n';
  }
}

template <typename Style>
void Visual<Style>::RenderControls(const InputSystem& input_system) const {
  std::cout << "\nControls:\n";

  std::cout << "Movement: " << input_system.GetKey("move_up") << '/'
            << input_system.GetKey("move_down") << '/'
            << input_system.GetKey("move_left") << '/'
            << input_system.GetKey("move_right") << '\n';

  std::cout << "Abilities: ";

  for (int i = 1; i <= 4; ++i) {
    std::cout << input_system.GetKey("ability_" + std::to_string(i)) << ' ';
  }

  std::cout << '\n';

  std::cout << "Switch visual mode: "
            << input_system.GetKey("switch_visual_mode") << '\n';

  std::cout << "Save: " << input_system.GetKey("save")
            << " | Load: " << input_system.GetKey("load")
            << " | Menu: " << input_system.GetKey("exit") << '\n';
}

template <typename Style>
void Visual<Style>::RenderUpgrades(const Game& game,
                                   const InputSystem& input_system) const {
  int pending_upgrades = game.GetPlayerPendingUpgrades();

  if (pending_upgrades <= 0) {
    return;
  }

  const Robot* player = game.GetPlayer();

  if (!player) {
    return;
  }

  const auto& inventory = player->GetInventory();

  bool can_learn = inventory.GetInventorySize() < inventory.GetInventoryLimit();

  bool can_upgrade = !game.HasModifier(GameModifier::kDisableAbilityUpgrade) &&
                     inventory.GetInventorySize() > 0;

  std::cout << "\nAvailable upgrades: " << pending_upgrades << '\n';

  if (can_learn) {
    char learn_key = input_system.GetKey("learn_ability");

    std::cout << "Learn ability: " << learn_key << "0-" << learn_key << "3\n";
  } else {
    std::cout << "Learn ability: inventory is full.\n";
  }

  if (can_upgrade) {
    char upgrade_key = input_system.GetKey("upgrade_ability");

    std::cout << "Upgrade ability: " << upgrade_key << "1-" << upgrade_key
              << inventory.GetInventorySize() << '\n';
  } else if (game.HasModifier(GameModifier::kDisableAbilityUpgrade)) {
    std::cout << "Ability upgrades are disabled.\n";
  } else {
    std::cout << "No abilities to upgrade.\n";
  }

  if (!can_learn && !can_upgrade) {
    std::cout << "No available upgrade actions.\n";
  }
}

template <typename Style>
void Visual<Style>::RenderGameResult(const Game& game) const {
  if (game.GetState() == GameState::kPlayerWon) {
    std::cout << "\nYou win!\n";
  } else if (game.GetState() == GameState::kPlayerLost) {
    std::cout << "\nYou lose!\n";
  }
}

template <typename Style>
void Visual<Style>::RenderLevel(const Game& game, int current_level,
                                int level_count) const {
  std::cout << "========== LEVEL " << current_level;

  if (level_count > 0) {
    std::cout << '/' << level_count;
  }

  std::cout << " ==========\n";

  std::cout << "Difficulty: ";

  switch (game.GetDifficulty()) {
    case Difficulty::kEasy:
      std::cout << "Easy";
      break;

    case Difficulty::kNormal:
      std::cout << "Normal";
      break;

    case Difficulty::kHard:
      std::cout << "Hard";
      break;
  }

  std::cout << "\n\n";
}

template <typename Style>
void Visual<Style>::RenderModifiers(const Game& game) const {
  const GameModifiers& modifiers = game.GetModifiers();

  std::cout << "Active modifiers:";

  if (modifiers.GetCount() == 0) {
    std::cout << " None\n\n";
    return;
  }

  std::cout << '\n';

  for (GameModifier modifier : modifiers.GetModifiers()) {
    std::cout << "  - " << modifiers.GetModifierName(modifier) << '\n';
  }

  if (game.HasModifier(GameModifier::kSingleAbilityPerTurn)) {
    std::cout << "Ability limit: " << (game.IsAbilityUsedThisTurn() ? 1 : 0)
              << "/1\n";
  }

  std::cout << '\n';
}

template <typename Style>
void Visual<Style>::RenderEntity(VisualEntity entity) const {
  VisualSymbol symbol = style_.GetSymbol(entity, mode_);

  if (symbol.color == VisualColor::kDefault) {
    std::cout << symbol.symbol << ' ';
    return;
  }

  std::cout << GetAnsiColor(symbol.color) << symbol.symbol << "\033[0m ";
}

template <typename Style>
const char* Visual<Style>::GetAnsiColor(VisualColor color) const {
  switch (color) {
    case VisualColor::kDefault:
      return "\033[0m";

    case VisualColor::kRed:
      return "\033[31m";

    case VisualColor::kGreen:
      return "\033[32m";

    case VisualColor::kYellow:
      return "\033[33m";

    case VisualColor::kBlue:
      return "\033[34m";

    case VisualColor::kMagenta:
      return "\033[35m";

    case VisualColor::kCyan:
      return "\033[36m";

    case VisualColor::kWhite:
      return "\033[37m";

    case VisualColor::kGray:
      return "\033[90m";

    case VisualColor::kBrightRed:
      return "\033[91m";

    case VisualColor::kBrightYellow:
      return "\033[93m";

    case VisualColor::kBrightGreen:
      return "\033[92m";
  }

  return "\033[0m";
}

template <typename Style>
void Visual<Style>::SetMode(VisualMode mode) {
  mode_ = mode;
}

template <typename Style>
VisualMode Visual<Style>::GetMode() const {
  return mode_;
}

template <typename Style>
void Visual<Style>::SwitchMode() {
  switch (mode_) {
    case VisualMode::kStandard:
      mode_ = VisualMode::kHighlightEnemies;
      break;

    case VisualMode::kHighlightEnemies:
      mode_ = VisualMode::kHighlightWalls;
      break;

    case VisualMode::kHighlightWalls:
      mode_ = VisualMode::kHighlightTraps;
      break;

    case VisualMode::kHighlightTraps:
      mode_ = VisualMode::kStandard;
      break;
  }
}

template <typename Style>
std::string Visual<Style>::GetModeName() const {
  switch (mode_) {
    case VisualMode::kStandard:
      return "Standard";

    case VisualMode::kHighlightEnemies:
      return "Highlight enemies";

    case VisualMode::kHighlightWalls:
      return "Highlight walls";

    case VisualMode::kHighlightTraps:
      return "Highlight traps";
  }

  return "Unknown";
}

template <typename Style>
const Style& Visual<Style>::GetStyle() const {
  return style_;
}