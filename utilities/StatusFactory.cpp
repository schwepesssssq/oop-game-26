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

std::unique_ptr<Status> StatusFactory::CreateRandom(
    std::mt19937& generator) const {
  std::uniform_int_distribution<int> distribution(0, 3);

  switch (distribution(generator)) {
    case 0:
      return std::make_unique<SlowStatus>(1);

    case 1:
      return std::make_unique<BurningStatus>(2, 5);

    case 2:
      return std::make_unique<ShieldStatus>(10);

    case 3:
      return std::make_unique<OverloadStatus>();

    default:
      throw std::logic_error("Invalid random status");
  }
}