#ifndef ILOGGER_H
#define ILOGGER_H

#include <string>

#include "LogLevel.h"

class ILogger {
 public:
  virtual ~ILogger() = default;

  virtual bool Log(LogLevel level, const std::string& message) const = 0;

  virtual bool IsEnabled(LogLevel level) const = 0;
};

#endif