#ifndef GAME_SESSION_H
#define GAME_SESSION_H

#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>

#include "Game.h"

template <typename Generator, int LevelCount>
class GameSession {
 public:
  static_assert(LevelCount >= 0, "Level count cannot be negative");

  GameSession() = default;

  void StartNewGame();

  bool AdvanceLevel();

  bool IsCompleted() const;
  bool IsLost() const;
  bool IsInfinite() const;

  int GetCurrentLevel() const;
  int GetLevelCount() const;

  Game& GetGame();
  const Game& GetGame() const;

 private:
  Generator generator_;

  std::unique_ptr<Game> current_game_;

  int current_level_ = 0;
};

template <typename Generator, int LevelCount>
void GameSession<Generator, LevelCount>::StartNewGame() {
  auto new_game = generator_.Generate(1);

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

  auto next_game = generator_.Generate(next_level);

  auto player = current_game_->ExtractPlayer();

  if (!player) {
    throw std::runtime_error("Failed to extract player");
  }

  if (!next_game->ReplacePlayer(player)) {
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

#endif