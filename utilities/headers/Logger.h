#ifndef LOGGER_H
#define LOGGER_H

#include <string>

#include "ILogger.h"
#include "LogSettings.h"
#include "SingleFileLogWriter.h"

template <typename Writer = SingleFileLogWriter>
class Logger : public ILogger {
 public:
  explicit Logger(const LogSettings& settings = LogSettings{},
                  const Writer& writer = Writer{});

  bool Log(LogLevel level, const std::string& message) const override;

  bool IsEnabled(LogLevel level) const override;

  void SetSettings(const LogSettings& settings);

  const LogSettings& GetSettings() const;

 private:
  std::string GetLevelName(LogLevel level) const;

  LogSettings settings_;
  Writer writer_;
};

#include "Logger.tpp"

#endif  // LOGGER_H