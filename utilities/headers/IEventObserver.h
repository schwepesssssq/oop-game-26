#pragma once
#include <string>
#include <vector>
#include "GameEvent.h"

class IEventObserver {
 public:
  virtual ~IEventObserver() = default;
  virtual void OnEvent(GameEvent event,
                       const std::vector<std::string>& values) const = 0;
};
