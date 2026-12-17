#ifndef SAVE_SYSTEM_H
#define SAVE_SYSTEM_H

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

#include "GameMode.h"
#include "GameSession.h"

class SaveSystem {
 public:
  template <typename Generator, int LevelCount>
  void Save(const GameSession<Generator, LevelCount>& session,
            const std::string& filename) const;

  template <typename Generator, int LevelCount>
  void Load(GameSession<Generator, LevelCount>& session,
            const std::string& filename) const;

  GameMode ReadMode(const std::string& filename) const;

 private:
  static constexpr int kSaveVersion = 5;
  static constexpr int kMinSupportedVersion = 2;

  void WriteHeader(std::ostream& out) const;
  int ReadHeader(std::istream& in) const;

  void WriteFileAtomically(const std::string& filename,
                           const std::string& data) const;
};

template <typename Generator, int LevelCount>
void SaveSystem::Save(const GameSession<Generator, LevelCount>& session,
                      const std::string& filename) const {
  std::ostringstream data;

  WriteHeader(data);
  Serializer::SerializeSession(data, session);

  if (!data) {
    throw std::runtime_error("Failed to serialize game");
  }

  WriteFileAtomically(filename, data.str());
}

template <typename Generator, int LevelCount>
void SaveSystem::Load(GameSession<Generator, LevelCount>& session,
                      const std::string& filename) const {
  std::ifstream file(filename);

  if (!file.is_open()) {
    throw std::runtime_error("Failed to open save file");
  }

  int version = ReadHeader(file);

  GameSession<Generator, LevelCount> temporary;
  temporary.SetLogger(session.GetLogger());

  Deserializer::DeserializeSession(file, temporary, version);

  file >> std::ws;

  if (file.bad() || !file.eof()) {
    throw std::runtime_error("Unexpected data after session");
  }

  session = std::move(temporary);
}

#endif