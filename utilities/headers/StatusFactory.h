#ifndef STATUS_FACTORY_H
#define STATUS_FACTORY_H

#include <istream>
#include <memory>

#include "statuses/Status.h"

class StatusFactory {
 public:
  std::unique_ptr<Status> Deserialize(std::istream& in) const;
};

#endif