#include "SaveSystem.h"

#include <filesystem>
#include <system_error>

void SaveSystem::WriteHeader(std::ostream& out) const {
  out << "ROBOT_GAME_SAVE\n";
  out << kSaveVersion << '\n';
}

int SaveSystem::ReadHeader(std::istream& in) const {
  std::string marker;
  int version;

  if (!(in >> marker) || marker != "ROBOT_GAME_SAVE") {
    throw std::runtime_error("Invalid save file format");
  }

  if (!(in >> version) || version < kMinSupportedVersion ||
      version > kSaveVersion) {
    throw std::runtime_error("Unsupported save version");
  }

  return version;
}

void SaveSystem::WriteFileAtomically(const std::string& filename,
                                     const std::string& data) const {
  const std::filesystem::path target_path(filename);
  const std::filesystem::path temporary_path(filename + ".tmp");

  try {
    std::ofstream file(temporary_path, std::ios::out | std::ios::trunc);

    if (!file.is_open()) {
      throw std::runtime_error("Failed to open temporary save file");
    }

    file << data;
    file.close();

    if (!file) {
      throw std::runtime_error("Failed to write temporary save file");
    }

    std::filesystem::rename(temporary_path, target_path);

  } catch (...) {
    std::error_code error;
    std::filesystem::remove(temporary_path, error);

    throw;
  }
}

GameMode SaveSystem::ReadMode(const std::string& filename) const {
  std::ifstream file(filename);

  if (!file.is_open()) {
    throw std::runtime_error("Failed to open save file");
  }

  ReadHeader(file);

  std::string marker;
  std::string mode;

  if (!(file >> marker) || marker != "SESSION") {
    throw std::runtime_error("Expected SESSION");
  }

  if (!(file >> mode)) {
    throw std::runtime_error("Failed to read game mode");
  }

  if (mode == "FIXED") {
    return GameMode::kFixed;
  }

  if (mode == "RANDOM") {
    return GameMode::kRandom;
  }

  if (mode == "INFINITE") {
    return GameMode::kInfinite;
  }

  throw std::runtime_error("Unknown game mode");
}