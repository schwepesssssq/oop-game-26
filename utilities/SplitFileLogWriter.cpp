#include "SplitFileLogWriter.h"

#include <fstream>

SplitFileLogWriter::SplitFileLogWriter(const std::string& info_filename,
                                       const std::string& error_filename)
    : info_filename_(info_filename), error_filename_(error_filename) {}

bool SplitFileLogWriter::Write(LogLevel level,
                               const std::string& message) const {
  const std::string* filename = nullptr;

  switch (level) {
    case LogLevel::kProgramInfo:
    case LogLevel::kGameInfo:
      filename = &info_filename_;
      break;

    case LogLevel::kProgramError:
    case LogLevel::kGameError:
      filename = &error_filename_;
      break;

    default:
      return false;
  }

  std::ofstream file(*filename, std::ios::app);

  if (!file.is_open()) {
    return false;
  }

  file << message << '\n';

  file.close();

  return !file.fail();
}