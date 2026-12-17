#ifndef ILOGGER_H
#define ILOGGER_H

#include <string>

#include "LogLevel.h"
#include "IEventObserver.h"
#include "LoggingObserver.h"

class ILogger : public IEventObserver {
 public:
  virtual ~ILogger() = default;

  void OnEvent(GameEvent event, const std::vector<std::string>& values) const override {
    LoggingObserver::OnEvent(this, event, values);
  }

  virtual bool Log(LogLevel level, const std::string& message) const = 0;

  virtual bool IsEnabled(LogLevel level) const = 0;
};

#endif