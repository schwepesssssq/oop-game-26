#ifndef SPLIT_FILE_LOG_WRITER_H
#define SPLIT_FILE_LOG_WRITER_H

#include <string>

#include "LogLevel.h"

class SplitFileLogWriter {
 public:
  explicit SplitFileLogWriter(const std::string& info_filename = "info.log",
                              const std::string& error_filename = "errors.log");

  bool Write(LogLevel level, const std::string& message) const;

 private:
  std::string info_filename_;
  std::string error_filename_;
};

#endif