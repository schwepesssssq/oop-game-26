#include "Deserializer.h"
#include "AbilityFactory.h"

#include <stdexcept>

#include "abilities/AoEAttack.h"
#include "abilities/Healing.h"
#include "abilities/RangeAttack.h"
#include "abilities/Teleportation.h"

std::unique_ptr<Ability> AbilityFactory::Create(int id) const {
  switch (id) {
    case 0:
      return std::make_unique<AoEAttack>();

    case 1:
      return std::make_unique<RangeAttack>();

    case 2:
      return std::make_unique<Healing>();

    case 3:
      return std::make_unique<Teleportation>();

    default:
      return nullptr;
  }
}


std::unique_ptr<Ability> AbilityFactory::Deserialize(std::istream& in) const { return Deserializer::DeserializeAbility(in); }
