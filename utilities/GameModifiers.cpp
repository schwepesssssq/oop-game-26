#include "GameModifiers.h"

#include <algorithm>
#include <stdexcept>

bool GameModifiers::AddModifier(GameModifier modifier) {
  switch (modifier) {
    case GameModifier::kSingleAbilityPerTurn:
    case GameModifier::kRandomStatusPerTurn:
    case GameModifier::kKeepStatusesBetweenLevels:
    case GameModifier::kDisableAbilityUpgrade:
      break;

    default:
      return false;
  }

  if (HasModifier(modifier)) {
    return false;
  }

  modifiers_.push_back(modifier);

  return true;
}

bool GameModifiers::HasModifier(GameModifier modifier) const {
  return std::find(modifiers_.begin(), modifiers_.end(), modifier) !=
         modifiers_.end();
}

void GameModifiers::GenerateRandom(int count, std::mt19937& generator) {
  std::vector<GameModifier> available = {
      GameModifier::kSingleAbilityPerTurn, GameModifier::kRandomStatusPerTurn,
      GameModifier::kKeepStatusesBetweenLevels,
      GameModifier::kDisableAbilityUpgrade};

  if (count < 0 || count > static_cast<int>(available.size())) {
    throw std::invalid_argument("Invalid modifier count");
  }

  std::shuffle(available.begin(), available.end(), generator);

  available.resize(count);

  modifiers_.swap(available);
}

int GameModifiers::GetCount() const {
  return static_cast<int>(modifiers_.size());
}

const std::vector<GameModifier>& GameModifiers::GetModifiers() const {
  return modifiers_;
}

std::string GameModifiers::GetModifierName(GameModifier modifier) const {
  switch (modifier) {
    case GameModifier::kSingleAbilityPerTurn:
      return "Single ability per turn";

    case GameModifier::kRandomStatusPerTurn:
      return "Random status every turn";

    case GameModifier::kKeepStatusesBetweenLevels:
      return "Keep statuses between levels";

    case GameModifier::kDisableAbilityUpgrade:
      return "Ability upgrades disabled";
  }

  throw std::invalid_argument("Invalid game modifier");
}

void GameModifiers::Serialize(std::ostream& out) const {
  out << GetCount();

  for (GameModifier modifier : modifiers_) {
    out << ' ' << static_cast<int>(modifier);
  }

  out << '\n';
}

void GameModifiers::Deserialize(std::istream& in) {
  int count;

  if (!(in >> count) || count < 0 || count > 4) {
    throw std::runtime_error("Invalid modifier count");
  }

  GameModifiers temporary;

  for (int i = 0; i < count; ++i) {
    int modifier_id;

    if (!(in >> modifier_id)) {
      throw std::runtime_error("Failed to read modifier");
    }

    if (modifier_id < 0 || modifier_id > 3) {
      throw std::runtime_error("Invalid modifier ID");
    }

    if (!temporary.AddModifier(static_cast<GameModifier>(modifier_id))) {
      throw std::runtime_error("Duplicate game modifier");
    }
  }

  modifiers_.swap(temporary.modifiers_);
}