#ifndef ABILITY_FACTORY_H
#define ABILITY_FACTORY_H

#include <istream>
#include <memory>

#include "abilities/Ability.h"

class AbilityFactory {
 public:
  std::unique_ptr<Ability> Create(int id) const;

  std::unique_ptr<Ability> Deserialize(std::istream& in) const;
};

#endif