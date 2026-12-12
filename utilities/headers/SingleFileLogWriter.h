#ifndef SINGLE_FILE_LOG_WRITER_H
#define SINGLE_FILE_LOG_WRITER_H

#include <string>

#include "LogLevel.h"

class SingleFileLogWriter {
 public:
  explicit SingleFileLogWriter(const std::string& filename = "game.log");

  bool Write(LogLevel level, const std::string& message) const;

 private:
  std::string filename_;
};

#endif