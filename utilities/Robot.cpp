#include "Robot.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "AbilityFactory.h"
#include "ILogger.h"
#include "StatusFactory.h"

Robot::Robot(int max_health, int max_energy, int attack, int speed, Team team,
             int x, int y)
    : max_health_(std::max(1, max_health)),
      health_(max_health_),
      max_energy_(std::max(1, max_energy)),
      energy_(max_energy_),
      attack_(std::max(1, attack)),
      speed_(std::max(1, speed)),
      team_(team),
      current_experience_(0),
      experience_to_rank_up_(10),
      rank_(1),
      position_x_(x),
      position_y_(y),
      move_points_(speed_),
      vision_radius_(5) {}

Robot::Robot() : Robot(100, 100, 1, 1, Team::kEnemy, 0, 0) {}

int Robot::GetHealth() const { return health_; }
int Robot::GetMaxHealth() const { return max_health_; }
int Robot::GetEnergy() const { return energy_; }
int Robot::GetMaxEnergy() const { return max_energy_; }
int Robot::GetAttack() const { return attack_; }
int Robot::GetCurrentExperience() const { return current_experience_; }
int Robot::GetExperienceToRankUp() const { return experience_to_rank_up_; }
int Robot::GetRank() const { return rank_; }
int Robot::GetSpeed() const { return speed_; }
Team Robot::GetTeam() const { return team_; }
int Robot::GetPosX() const { return position_x_; }
int Robot::GetPosY() const { return position_y_; }
int Robot::GetVisionRadius() const { return vision_radius_; }

void Robot::SetPosition(int x, int y) {
  position_x_ = x;
  position_y_ = y;
}

void Robot::SetVisionRadius(int radius) {
  vision_radius_ = std::max(1, radius);
}

bool Robot::Heal(int health_points) {
  if (health_points <= 0) return false;
  health_ = std::min(health_ + health_points, max_health_);
  return true;
}

bool Robot::TakeDamage(int damage_points) {
  if (damage_points <= 0 || health_ <= 0) {
    return false;
  }

  ApplyDamage(damage_points);

  return true;
}

bool Robot::RestoreEnergy(int energy_points) {
  if (energy_points <= 0) return false;
  energy_ = std::min(energy_ + energy_points, max_energy_);
  return true;
}

bool Robot::ConsumeEnergy(int energy_points) {
  if (energy_points <= 0 || energy_points > energy_) {
    return false;
  }

  energy_ -= energy_points;

  return true;
}

bool Robot::AddExperience(int experience_points) {
  if (experience_points <= 0) {
    return false;
  }

  current_experience_ += experience_points;

  Log(LogLevel::kGameInfo,
      GetRobotName() + " gained " + std::to_string(experience_points) +
          " experience. Total: " + std::to_string(current_experience_));

  CheckRankUp();

  return true;
}

bool Robot::IsEnemyWith(const Robot& other) const {
  if (team_ != other.GetTeam()) {
    return true;
  }
  return false;
}

bool Robot::Interact(Robot& target) {
  if (this == &target || health_ <= 0 || target.GetHealth() <= 0) {
    return false;
  }

  if (IsEnemyWith(target)) {
    target.TakeDamage(attack_);

    if (target.GetHealth() <= 0) {
      AddExperience(5);
      energy_ = max_energy_;
    }
  } else {
    target.Heal(attack_);
  }

  return true;
}

void Robot::CheckRankUp() {
  while (current_experience_ >= experience_to_rank_up_) {
    int old_rank = rank_;

    ++rank_;

    max_health_ += 10;
    health_ = max_health_;

    max_energy_ += 10;
    energy_ = max_energy_;

    attack_ += 1;

    experience_to_rank_up_ += 10;
    pending_upgrades_++;

    Log(LogLevel::kGameInfo, GetRobotName() + " rank increased from " +
                                 std::to_string(old_rank) + " to " +
                                 std::to_string(rank_));

    Log(LogLevel::kGameInfo,
        GetRobotName() + " characteristics updated: " + "max health = " +
            std::to_string(max_health_) +
            ", max energy = " + std::to_string(max_energy_) +
            ", attack = " + std::to_string(attack_) +
            ", pending upgrades = " + std::to_string(pending_upgrades_));
  }
}

int Robot::GetMovePoints() const { return move_points_; }
int Robot::GetPendingUpgrades() const { return pending_upgrades_; }

void Robot::ResetMovePoints() { move_points_ = speed_; }

bool Robot::UseMovePoints(int points) {
  if (points <= 0 || move_points_ < points) return false;
  move_points_ -= points;
  return true;
}

bool Robot::AddAbility(int spell_id) {
  AbilityFactory factory;

  return inventory_.AddAbility(factory.Create(spell_id));
}

bool Robot::UseAbility(int slot_index, Map& map, const AbilityTarget& target) {
  if (!CanUseAbility()) {
    Log(LogLevel::kGameError,
        GetRobotName() + " cannot use ability: Overload status");

    RemoveStatus("Overload");
    return false;
  }

  Ability* ability = inventory_.GetAbility(slot_index);

  if (ability == nullptr) {
    Log(LogLevel::kGameError,
        GetRobotName() + " cannot use ability: invalid slot");

    return false;
  }

  return ability->UseAbility(*this, map, target);
}

bool Robot::UpgradeAbility(int slot_index) {
  Ability* ability = inventory_.GetAbility(slot_index);

  if (ability == nullptr) {
    return false;
  }

  return ability->UpgradeAbility();
}

bool Robot::ProcessUpgrade(UpgradeChoice choice, int selection) {
  if (pending_upgrades_ <= 0) {
    Log(LogLevel::kGameError, GetRobotName() +
                                  " cannot process upgrade: "
                                  "no pending upgrades");

    return false;
  }

  if (choice == UpgradeChoice::kLearnAbility) {
    if (inventory_.GetInventorySize() >= inventory_.GetInventoryLimit()) {
      Log(LogLevel::kGameError, GetRobotName() +
                                    " cannot learn ability: "
                                    "inventory is full");

      return false;
    }

    if (!AddAbility(selection)) {
      Log(LogLevel::kGameError, GetRobotName() +
                                    " cannot learn ability with ID " +
                                    std::to_string(selection));

      return false;
    }

    pending_upgrades_--;

    const Ability* ability =
        inventory_.GetAbility(inventory_.GetInventorySize() - 1);

    if (ability) {
      Log(LogLevel::kGameInfo,
          GetRobotName() + " learned ability: " + ability->GetName());
    }

    return true;
  }

  if (choice == UpgradeChoice::kUpgradeAbility) {
    if (selection < 0 || selection >= inventory_.GetInventorySize()) {
      Log(LogLevel::kGameError, GetRobotName() +
                                    " cannot upgrade ability: "
                                    "invalid slot");

      return false;
    }

    if (!UpgradeAbility(selection)) {
      Log(LogLevel::kGameError, GetRobotName() +
                                    " cannot upgrade ability in slot " +
                                    std::to_string(selection + 1));

      return false;
    }

    pending_upgrades_--;

    const Ability* ability = inventory_.GetAbility(selection);

    if (ability) {
      Log(LogLevel::kGameInfo,
          GetRobotName() + " upgraded ability: " + ability->GetName());
    }

    return true;
  }

  Log(LogLevel::kGameError, GetRobotName() +
                                " cannot process upgrade: "
                                "invalid upgrade choice");

  return false;
}

void Robot::AddStatus(std::unique_ptr<Status> new_status) {
  if (!new_status) {
    return;
  }

  for (auto& status : statuses_) {
    if (status->GetName() == new_status->GetName()) {
      status->Stack();
      return;
    }
  }

  statuses_.push_back(std::move(new_status));
}

void Robot::ProcessStatusesStart() {
  for (auto& status : statuses_) {
    status->OnTurnStart(*this);
  }
}

void Robot::ProcessStatusesEnd() {
  for (auto& status : statuses_) {
    status->OnTurnEnd(*this);
  }
  // Удаляем просроченные статусы
  std::erase_if(statuses_, [](const auto& s) { return s->IsExpired(); });
}

bool Robot::CanMove() const {
  for (const auto& s : statuses_) {
    if (!s->CanMove()) return false;
  }
  return true;
}

bool Robot::CanUseAbility() const {
  for (const auto& s : statuses_) {
    if (!s->CanUseAbility()) return false;
  }
  return true;
}

void Robot::RemoveStatus(const std::string& name) {
  std::erase_if(statuses_,
                [&name](const auto& s) { return s->GetName() == name; });
}

void Robot::ApplyDamage(int damage) {
  if (damage <= 0 || health_ <= 0) {
    return;
  }

  for (auto& status : statuses_) {
    if (status->IsExpired()) {
      continue;
    }

    damage = status->ModifyDamage(damage);

    if (damage <= 0) {
      return;
    }
  }

  health_ = std::max(health_ - damage, 0);
}

void Robot::PrepareForNextLevel(bool keep_statuses) {
  energy_ = max_energy_;

  if (!keep_statuses) {
    int removed_count = static_cast<int>(statuses_.size());

    statuses_.clear();

    Log(LogLevel::kGameInfo, GetRobotName() +
                                 " statuses cleared between levels: " +
                                 std::to_string(removed_count));
  } else {
    Log(LogLevel::kGameInfo, GetRobotName() +
                                 " statuses preserved between levels: " +
                                 std::to_string(statuses_.size()));
  }

  ResetMovePoints();
}

void Robot::Serialize(std::ostream& out) const {
  out << "ROBOT\n";

  out << static_cast<int>(team_) << '\n';

  out << max_health_ << ' ' << health_ << '\n';

  out << max_energy_ << ' ' << energy_ << '\n';

  out << attack_ << ' ' << speed_ << '\n';

  out << current_experience_ << ' ' << experience_to_rank_up_ << ' ' << rank_
      << '\n';

  out << position_x_ << ' ' << position_y_ << '\n';

  out << move_points_ << ' ' << vision_radius_ << '\n';

  out << pending_upgrades_ << '\n';

  inventory_.Serialize(out);

  out << statuses_.size() << '\n';

  for (const auto& status : statuses_) {
    status->Serialize(out);
  }

  out << "END_ROBOT\n";
}

std::unique_ptr<Robot> Robot::Deserialize(std::istream& in) {
  std::string marker;

  if (!(in >> marker) || marker != "ROBOT") {
    throw std::runtime_error("Expected ROBOT");
  }

  int team_id;
  int max_health, health;
  int max_energy, energy;
  int attack, speed;
  int experience, experience_threshold, rank;
  int x, y;
  int move_points, vision_radius;
  int pending_upgrades;

  if (!(in >> team_id >> max_health >> health >> max_energy >> energy >>
        attack >> speed >> experience >> experience_threshold >> rank >> x >>
        y >> move_points >> vision_radius >> pending_upgrades)) {
    throw std::runtime_error("Failed to read robot data");
  }

  // Проверка команды
  if (team_id != 0 && team_id != 1) {
    throw std::runtime_error("Invalid robot team");
  }

  // Проверка здоровья и энергии
  if (max_health <= 0 || health < 0 || health > max_health || max_energy <= 0 ||
      energy < 0 || energy > max_energy) {
    throw std::runtime_error("Invalid robot health or energy");
  }

  // Проверка характеристик
  if (attack <= 0 || speed <= 0 || vision_radius <= 0 || move_points < 0 ||
      move_points > speed) {
    throw std::runtime_error("Invalid robot characteristics");
  }

  // Проверка опыта и ранга
  if (rank <= 0 || experience < 0 || experience_threshold != 10LL * rank ||
      experience / 10 + 1 != rank) {
    throw std::runtime_error("Invalid robot experience or rank");
  }

  // Проверка улучшений
  if (pending_upgrades < 0 || pending_upgrades > rank - 1) {
    throw std::runtime_error("Invalid pending upgrades");
  }

  // Проверка координат
  if (x < 0 || y < 0) {
    throw std::runtime_error("Invalid robot position");
  }

  // Создание нового робота
  auto robot = std::make_unique<Robot>(max_health, max_energy, attack, speed,
                                       static_cast<Team>(team_id), x, y);

  // Восстановление текущего состояния
  robot->health_ = health;
  robot->energy_ = energy;
  robot->current_experience_ = experience;
  robot->experience_to_rank_up_ = experience_threshold;
  robot->rank_ = rank;
  robot->move_points_ = move_points;
  robot->vision_radius_ = vision_radius;
  robot->pending_upgrades_ = pending_upgrades;

  // Восстановление инвентаря
  robot->inventory_.Deserialize(in);

  // Восстановление статусов
  int status_count;

  if (!(in >> status_count) || status_count < 0 || status_count > 4) {
    throw std::runtime_error("Invalid status count");
  }

  StatusFactory factory;

  for (int i = 0; i < status_count; ++i) {
    auto status = factory.Deserialize(in);

    for (const auto& existing : robot->statuses_) {
      if (existing->GetName() == status->GetName()) {
        throw std::runtime_error("Duplicate robot status");
      }
    }

    robot->statuses_.push_back(std::move(status));
  }

  if (!(in >> marker) || marker != "END_ROBOT") {
    throw std::runtime_error("Expected END_ROBOT");
  }

  return robot;
}

void Robot::SetLogger(const ILogger* logger) { logger_ = logger; }

const ILogger* Robot::GetLogger() const { return logger_; }

void Robot::Log(LogLevel level, const std::string& message) const {
  if (logger_) {
    logger_->Log(level, message);
  }
}

std::string Robot::GetRobotName() const {
  return team_ == Team::kPlayer ? "Player" : "Enemy";
}