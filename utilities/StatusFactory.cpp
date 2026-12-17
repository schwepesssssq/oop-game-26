#include "Deserializer.h"
#include "StatusFactory.h"

#include <stdexcept>
#include <string>

#include "statuses/BurningStatus.h"
#include "statuses/OverloadStatus.h"
#include "statuses/ShieldStatus.h"
#include "statuses/SlowStatus.h"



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
std::unique_ptr<Status> StatusFactory::Deserialize(std::istream& in) const { return Deserializer::DeserializeStatus(in); }
