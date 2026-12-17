#pragma once
#include <string>
#include <vector>
#include "GameEvent.h"
class ILogger;
class LoggingObserver { public:
  static void OnEvent(const ILogger* logger, GameEvent event, const std::vector<std::string>& values);
};
