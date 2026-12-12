#include "SingleFileLogWriter.h"

#include <fstream>

SingleFileLogWriter::SingleFileLogWriter(const std::string& filename)
    : filename_(filename) {}

bool SingleFileLogWriter::Write(LogLevel, const std::string& message) const {
  std::ofstream file(filename_, std::ios::app);

  if (!file.is_open()) {
    return false;
  }

  file << message << '\n';

  file.close();

  return !file.fail();
}