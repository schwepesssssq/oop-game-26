#include "LogSettings.h"

void LogSettings::Enable(LogLevel level) { enabled_levels_.insert(level); }

void LogSettings::Disable(LogLevel level) { enabled_levels_.erase(level); }

bool LogSettings::IsEnabled(LogLevel level) const {
  return enabled_levels_.count(level) != 0;
}

void LogSettings::EnableAll() {
  enabled_levels_ = {LogLevel::kProgramInfo, LogLevel::kGameInfo,
                     LogLevel::kProgramError, LogLevel::kGameError};
}

void LogSettings::DisableAll() { enabled_levels_.clear(); }

bool LogSettings::IsEmpty() const { return enabled_levels_.empty(); }