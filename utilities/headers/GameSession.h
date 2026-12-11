#ifndef GAME_SESSION_H
#define GAME_SESSION_H

#include <istream>
#include <limits>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include "Difficulty.h"
#include "FileLevelGenerator.h"
#include "Game.h"
#include "GameMode.h"
#include "RandomLevelGenerator.h"

template <typename Generator, int LevelCount>
class GameSession {
 public:
  static_assert(LevelCount >= 0, "Level count cannot be negative");

  explicit GameSession(Difficulty difficulty = Difficulty::kNormal)
      : difficulty_(difficulty) {}

  Difficulty GetDifficulty() const;

  void StartNewGame();

  bool AdvanceLevel();
  GameMode GetMode() const;
  std::string GetModeName() const;
  void Serialize(std::ostream& out) const;
  void Deserialize(std::istream& in);
  bool IsCompleted() const;
  bool IsLost() const;
  bool IsInfinite() const;

  int GetCurrentLevel() const;
  int GetLevelCount() const;

  Game& GetGame();
  const Game& GetGame() const;

 private:
  Difficulty difficulty_;
  Generator generator_;

  std::unique_ptr<Game> current_game_;

  int current_level_ = 0;
};

template <typename Generator, int LevelCount>
void GameSession<Generator, LevelCount>::StartNewGame() {
  auto new_game = generator_.Generate(1, difficulty_);

  if (!new_game) {
    throw std::runtime_error("Failed to generate level");
  }

  current_game_ = std::move(new_game);
  current_level_ = 1;
}

template <typename Generator, int LevelCount>
bool GameSession<Generator, LevelCount>::AdvanceLevel() {
  if (!current_game_) {
    return false;
  }

  if (current_game_->GetState() != GameState::kPlayerWon) {
    return false;
  }

  if (IsCompleted()) {
    return false;
  }

  if (current_level_ == std::numeric_limits<int>::max()) {
    throw std::overflow_error("Level number overflow");
  }

  int next_level = current_level_ + 1;

  auto next_game = generator_.Generate(next_level, difficulty_);

  if (!next_game) {
    throw std::runtime_error("Failed to generate level");
  }

  if (!current_game_->TransferPlayerTo(*next_game)) {
    throw std::runtime_error("Failed to transfer player");
  }

  current_game_ = std::move(next_game);
  current_level_ = next_level;

  return true;
}

template <typename Generator, int LevelCount>
bool GameSession<Generator, LevelCount>::IsCompleted() const {
  if constexpr (LevelCount == 0) {
    return false;
  }

  return current_game_ && current_level_ == LevelCount &&
         current_game_->GetState() == GameState::kPlayerWon;
}

template <typename Generator, int LevelCount>
bool GameSession<Generator, LevelCount>::IsLost() const {
  return current_game_ && current_game_->GetState() == GameState::kPlayerLost;
}

template <typename Generator, int LevelCount>
bool GameSession<Generator, LevelCount>::IsInfinite() const {
  return LevelCount == 0;
}

template <typename Generator, int LevelCount>
int GameSession<Generator, LevelCount>::GetCurrentLevel() const {
  return current_level_;
}

template <typename Generator, int LevelCount>
int GameSession<Generator, LevelCount>::GetLevelCount() const {
  return LevelCount;
}

template <typename Generator, int LevelCount>
Game& GameSession<Generator, LevelCount>::GetGame() {
  if (!current_game_) {
    throw std::logic_error("Game has not been started");
  }

  return *current_game_;
}

template <typename Generator, int LevelCount>
const Game& GameSession<Generator, LevelCount>::GetGame() const {
  if (!current_game_) {
    throw std::logic_error("Game has not been started");
  }

  return *current_game_;
}

template <typename Generator, int LevelCount>
GameMode GameSession<Generator, LevelCount>::GetMode() const {
  if constexpr (std::is_same_v<Generator, FileLevelGenerator>) {
    return GameMode::kFixed;
  } else {
    static_assert(std::is_same_v<Generator, RandomLevelGenerator>,
                  "Unsupported level generator");

    if constexpr (LevelCount == 0) {
      return GameMode::kInfinite;
    } else {
      return GameMode::kRandom;
    }
  }
}

template <typename Generator, int LevelCount>
std::string GameSession<Generator, LevelCount>::GetModeName() const {
  switch (GetMode()) {
    case GameMode::kFixed:
      return "FIXED";

    case GameMode::kRandom:
      return "RANDOM";

    case GameMode::kInfinite:
      return "INFINITE";
  }

  throw std::logic_error("Unknown game mode");
}

template <typename Generator, int LevelCount>
void GameSession<Generator, LevelCount>::Serialize(std::ostream& out) const {
  if (!current_game_) {
    throw std::logic_error("Game has not been started");
  }

  out << "SESSION\n";

  out << GetModeName() << ' ' << current_level_ << ' ' << LevelCount << '\n';

  current_game_->Serialize(out);

  out << "END_SESSION\n";
}

template <typename Generator, int LevelCount>
void GameSession<Generator, LevelCount>::Deserialize(std::istream& in) {
  std::string marker;

  if (!(in >> marker) || marker != "SESSION") {
    throw std::runtime_error("Expected SESSION");
  }

  std::string mode;
  int current_level;
  int level_count;

  if (!(in >> mode >> current_level >> level_count)) {
    throw std::runtime_error("Failed to read session data");
  }

  if (mode != GetModeName()) {
    throw std::runtime_error("Game mode mismatch");
  }

  if (level_count != LevelCount) {
    throw std::runtime_error("Level count mismatch");
  }

  if (current_level < 1) {
    throw std::runtime_error("Invalid current level");
  }

  if constexpr (LevelCount > 0) {
    if (current_level > LevelCount) {
      throw std::runtime_error("Current level exceeds level count");
    }
  }

  auto loaded_game = Game::Deserialize(in);

  if (!(in >> marker) || marker != "END_SESSION") {
    throw std::runtime_error("Expected END_SESSION");
  }

  difficulty_ = loaded_game->GetDifficulty();
  current_game_ = std::move(loaded_game);
  current_level_ = current_level;
}

template <typename Generator, int LevelCount>
Difficulty GameSession<Generator, LevelCount>::GetDifficulty() const {
  return difficulty_;
}

#endif