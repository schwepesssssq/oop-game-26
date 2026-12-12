#ifndef LOG_SETTINGS_H
#define LOG_SETTINGS_H

#include <set>

#include "LogLevel.h"

class LogSettings {
 public:
  LogSettings() = default;

  void Enable(LogLevel level);
  void Disable(LogLevel level);

  bool IsEnabled(LogLevel level) const;

  void EnableAll();
  void DisableAll();

  bool IsEmpty() const;

 private:
  std::set<LogLevel> enabled_levels_;
};

#endif