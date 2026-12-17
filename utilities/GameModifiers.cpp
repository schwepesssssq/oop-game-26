#include "Serializer.h"
#include "Deserializer.h"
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




void GameModifiers::Serialize(std::ostream& out) const { Serializer::Serialize(out, *this); }

void GameModifiers::Deserialize(std::istream& in) { Deserializer::DeserializeGameModifiers(in, *this); }
