#ifndef LOGGER_TPP
#define LOGGER_TPP

#include <iostream>

#include "Logger.h"

template <typename Writer>
Logger<Writer>::Logger(const LogSettings& settings, const Writer& writer)
    : settings_(settings), writer_(writer) {}

template <typename Writer>
bool Logger<Writer>::Log(LogLevel level, const std::string& message) const {
  if (!IsEnabled(level)) {
    return true;
  }

  const std::string formatted_message =
      "[" + GetLevelName(level) + "] " + message;

  if (!writer_.Write(level, formatted_message)) {
    std::cerr << "Failed to write log message.\n";
    return false;
  }

  return true;
}

template <typename Writer>
bool Logger<Writer>::IsEnabled(LogLevel level) const {
  return settings_.IsEnabled(level);
}

template <typename Writer>
void Logger<Writer>::SetSettings(const LogSettings& settings) {
  settings_ = settings;
}

template <typename Writer>
const LogSettings& Logger<Writer>::GetSettings() const {
  return settings_;
}

template <typename Writer>
std::string Logger<Writer>::GetLevelName(LogLevel level) const {
  switch (level) {
    case LogLevel::kProgramInfo:
      return "PROGRAM_INFO";

    case LogLevel::kGameInfo:
      return "GAME_INFO";

    case LogLevel::kProgramError:
      return "PROGRAM_ERROR";

    case LogLevel::kGameError:
      return "GAME_ERROR";

    default:
      return "UNKNOWN";
  }
}

#endif  // LOGGER_TPP