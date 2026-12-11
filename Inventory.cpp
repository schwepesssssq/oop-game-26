#include "Inventory.h"

#include <stdexcept>
#include <utility>

#include "AbilityFactory.h"

bool Inventory::AddAbility(std::unique_ptr<Ability> ability) {
  if (!ability || inventory_.size() >= max_size_) {
    return false;
  }

  for (const auto& existing : inventory_) {
    if (existing->GetId() == ability->GetId()) {
      return false;
    }
  }

  inventory_.push_back(std::move(ability));

  return true;
}

Ability* Inventory::GetAbility(int index) {
  if (index < 0 || index >= static_cast<int>(inventory_.size())) return nullptr;
  return inventory_[index].get();
}

const Ability* Inventory::GetAbility(int index) const {
  if (index < 0 || index >= static_cast<int>(inventory_.size())) return nullptr;
  return inventory_[index].get();
}

int Inventory::GetInventorySize() const { return inventory_.size(); }
int Inventory::GetInventoryLimit() const { return max_size_; }

void Inventory::Serialize(std::ostream& out) const {
  out << inventory_.size() << '\n';

  for (const auto& ability : inventory_) {
    ability->Serialize(out);
  }
}

void Inventory::Deserialize(std::istream& in) {
  int count;

  if (!(in >> count) || count < 0 || count > GetInventoryLimit()) {
    throw std::runtime_error("Invalid inventory size");
  }

  Inventory temporary;
  AbilityFactory factory;

  for (int i = 0; i < count; ++i) {
    auto ability = factory.Deserialize(in);

    if (!temporary.AddAbility(std::move(ability))) {
      throw std::runtime_error("Invalid inventory ability");
    }
  }

  inventory_.swap(temporary.inventory_);
}