#include "Serializer.h"
#include "SerializationVisitor.h"
#include "Cell.h"
#include "Robot.h"
#include "RobotFactory.h"
#include "Inventory.h"
#include "Map.h"
#include "Game.h"
#include "GameModifiers.h"
#include "abilities/AoEAttack.h"
#include "abilities/RangeAttack.h"
#include "abilities/Healing.h"
#include "abilities/Teleportation.h"
#include "statuses/BurningStatus.h"
#include "statuses/OverloadStatus.h"
#include "statuses/ShieldStatus.h"
#include "statuses/SlowStatus.h"
void Serializer::Serialize(std::ostream& out, const Cell& obj) {
  out << "CELL\n";

  out << static_cast<int>(obj.type_) << ' ' << obj.move_cost_ << ' '
      << static_cast<int>(obj.is_discovered_) << ' '
      << static_cast<int>(obj.is_visible_) << '\n';

  out << obj.trap_statuses_.size() << '\n';

  for (const auto& status : obj.trap_statuses_) {
    Serialize(out, *status);
  }

  out << "END_CELL\n";
}

void Serializer::Serialize(std::ostream& out, const Robot& obj) {
  out << "ROBOT\n";

  out << static_cast<int>(obj.team_) << '\n';

  out << obj.max_health_ << ' ' << obj.health_ << '\n';

  out << obj.max_energy_ << ' ' << obj.energy_ << '\n';

  out << obj.attack_ << ' ' << obj.speed_ << '\n';

  out << obj.current_experience_ << ' ' << obj.experience_to_rank_up_ << ' ' << obj.rank_
      << '\n';

  out << obj.position_x_ << ' ' << obj.position_y_ << '\n';

  out << obj.move_points_ << ' ' << obj.vision_radius_ << '\n';

  out << obj.pending_upgrades_ << '\n';

  Serialize(out, obj.inventory_);

  out << obj.statuses_.size() << '\n';

  for (const auto& status : obj.statuses_) {
    Serialize(out, *status);
  }

  out << "END_ROBOT\n";
}

void Serializer::Serialize(std::ostream& out, const RobotFactory& obj) {
  out << "FACTORY\n";

  out << obj.top_left_x_ << ' ' << obj.top_left_y_ << '\n';

  out << obj.spawn_interval_ << ' ' << obj.move_count_ << '\n';

  if (obj.ability_id_ != -1) out << "ABILITY " << obj.ability_id_ << '\n';
  out << "END_FACTORY\n";
}

void Serializer::Serialize(std::ostream& out, const Inventory& obj) {
  out << obj.inventory_.size() << '\n';

  for (const auto& ability : obj.inventory_) {
    Serialize(out, *ability);
  }
}

void Serializer::Serialize(std::ostream& out, const Map& obj) {
  out << "MAP\n";

  out << obj.width_ << ' ' << obj.height_ << '\n';

  out << "CELLS\n";

  for (int y = 0; y < obj.height_; ++y) {
    for (int x = 0; x < obj.width_; ++x) {
      Serialize(out, obj.grid_[y][x]);
    }
  }

  out << "ROBOTS\n";
  out << obj.robots_.size() << '\n';

  for (const auto& robot : obj.robots_) {
    Serialize(out, *robot);
  }

  out << "FACTORIES\n";
  out << obj.factories_.size() << '\n';

  for (const auto& factory : obj.factories_) {
    Serialize(out, *factory);
  }

  out << "END_MAP\n";
}

void Serializer::Serialize(std::ostream& out, const Game& obj) {
  out << "GAME\n";

  out << static_cast<int>(obj.state_) << ' ' << obj.moves_count_ << ' '
      << static_cast<int>(obj.GetDifficulty()) << '\n';

  out << "MODIFIERS\n";

  Serialize(out, obj.modifiers_);

  out << (obj.ability_used_this_turn_ ? 1 : 0) << ' ' << (obj.turn_started_ ? 1 : 0)
      << '\n';

  out << "END_MODIFIERS\n";

  Serialize(out, obj.map_);

  out << "END_GAME\n";
}

void Serializer::Serialize(std::ostream& out, const GameModifiers& obj) {
  out << obj.GetCount();

  for (GameModifier modifier : obj.modifiers_) {
    out << ' ' << static_cast<int>(modifier);
  }

  out << '\n';
}

void Serializer::Serialize(std::ostream& out, const AoEAttack& obj) {
  out << obj.GetId() << ' ' << obj.radius_ << ' ' << obj.damage_ << '\n';
}

void Serializer::Serialize(std::ostream& out, const RangeAttack& obj) {
  out << obj.GetId() << ' ' << obj.range_ << ' ' << obj.damage_ << '\n';
}

void Serializer::Serialize(std::ostream& out, const Healing& obj) {
  out << obj.GetId() << ' ' << obj.healing_ << '\n';
}

void Serializer::Serialize(std::ostream& out, const Teleportation& obj) {
  out << obj.GetId() << ' ' << obj.radius_ << ' ' << obj.energy_points_ << '\n';
}

void Serializer::Serialize(std::ostream& out, const BurningStatus& obj) {
  out << obj.GetName() << ' ' << obj.turns_left_ << ' ' << obj.damage_per_turn_ << '\n';
}

void Serializer::Serialize(std::ostream& out, const OverloadStatus& obj) {
  out << obj.GetName() << '\n';
}

void Serializer::Serialize(std::ostream& out, const ShieldStatus& obj) {
  out << obj.GetName() << ' ' << obj.shield_amount_ << '\n';
}

void Serializer::Serialize(std::ostream& out, const SlowStatus& obj) {
  out << obj.GetName() << ' ' << obj.turns_left_ << '\n';
}

void Serializer::Serialize(std::ostream& out, const Ability& obj) { SerializationVisitor visitor(out); obj.Accept(visitor); }

void Serializer::Serialize(std::ostream& out, const Status& obj) { SerializationVisitor visitor(out); obj.Accept(visitor); }