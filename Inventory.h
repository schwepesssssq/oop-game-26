#ifndef INVENTORY_H
#define INVENTORY_H

#include <cstddef>
#include <istream>
#include <memory>
#include <ostream>
#include <vector>

#include "abilities/Ability.h"

class Inventory {
  friend class Serializer;
  friend class Deserializer;
 private:
  std::vector<std::unique_ptr<Ability>> inventory_;
  std::size_t max_size_ = 4;

 public:
  Inventory() = default;

  bool AddAbility(std::unique_ptr<Ability> ability);

  Ability* GetAbility(int index);
  const Ability* GetAbility(int index) const;

  int GetInventorySize() const;
  int GetInventoryLimit() const;

  void Serialize(std::ostream& out) const;
  void Deserialize(std::istream& in);
};

#endif