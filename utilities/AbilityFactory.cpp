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

std::unique_ptr<Ability> AbilityFactory::Deserialize(std::istream& in) const {
  int id;

  if (!(in >> id)) {
    throw std::runtime_error("Failed to read ability ID");
  }

  switch (id) {
    case 0: {
      int radius, damage;

      if (!(in >> radius >> damage) || radius <= 0 || damage <= 0) {
        throw std::runtime_error("Invalid AoEAttack");
      }

      return std::make_unique<AoEAttack>(radius, damage);
    }

    case 1: {
      int range, damage;

      if (!(in >> range >> damage) || range <= 0 || damage <= 0) {
        throw std::runtime_error("Invalid RangeAttack");
      }

      return std::make_unique<RangeAttack>(range, damage);
    }

    case 2: {
      int healing;

      if (!(in >> healing) || healing <= 0) {
        throw std::runtime_error("Invalid Healing");
      }

      return std::make_unique<Healing>(healing);
    }

    case 3: {
      int radius, energy;

      if (!(in >> radius >> energy) || radius <= 0 || energy <= 0) {
        throw std::runtime_error("Invalid Teleportation");
      }

      return std::make_unique<Teleportation>(radius, energy);
    }

    default:
      throw std::runtime_error("Unknown ability ID");
  }
}