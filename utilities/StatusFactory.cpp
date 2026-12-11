#include "StatusFactory.h"

#include <stdexcept>
#include <string>

#include "statuses/BurningStatus.h"
#include "statuses/OverloadStatus.h"
#include "statuses/ShieldStatus.h"
#include "statuses/SlowStatus.h"

std::unique_ptr<Status> StatusFactory::Deserialize(std::istream& in) const {
  std::string name;

  if (!(in >> name)) {
    throw std::runtime_error("Failed to read status name");
  }

  if (name == "Burning") {
    int turns, damage;

    if (!(in >> turns >> damage) || turns < 0 || damage <= 0) {
      throw std::runtime_error("Invalid BurningStatus");
    }

    return std::make_unique<BurningStatus>(turns, damage);
  }

  if (name == "Overload") {
    return std::make_unique<OverloadStatus>();
  }

  if (name == "Shield") {
    int amount;

    if (!(in >> amount) || amount < 0) {
      throw std::runtime_error("Invalid ShieldStatus");
    }

    return std::make_unique<ShieldStatus>(amount);
  }

  if (name == "Slow") {
    int turns;

    if (!(in >> turns) || turns < 0) {
      throw std::runtime_error("Invalid SlowStatus");
    }

    return std::make_unique<SlowStatus>(turns);
  }

  throw std::runtime_error("Unknown status name");
}