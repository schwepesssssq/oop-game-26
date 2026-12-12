#ifndef STATUS_FACTORY_H
#define STATUS_FACTORY_H

#include <istream>
#include <memory>
#include <random>

#include "statuses/Status.h"

class StatusFactory {
 public:
  std::unique_ptr<Status> Deserialize(std::istream& in) const;
  std::unique_ptr<Status> CreateRandom(std::mt19937& generator) const;
};

#endif