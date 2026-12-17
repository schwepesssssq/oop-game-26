#ifndef GAME_MODIFIERS_H
#define GAME_MODIFIERS_H

#include <istream>
#include <ostream>
#include <random>
#include <string>
#include <vector>

#include "GameModifier.h"

class GameModifiers {
  friend class Serializer;
  friend class Deserializer;
 public:
  GameModifiers() = default;

  bool AddModifier(GameModifier modifier);
  bool HasModifier(GameModifier modifier) const;

  void GenerateRandom(int count, std::mt19937& generator);

  int GetCount() const;
  void Serialize(std::ostream& out) const;
  void Deserialize(std::istream& in);
  const std::vector<GameModifier>& GetModifiers() const;

  std::string GetModifierName(GameModifier modifier) const;

 private:
  std::vector<GameModifier> modifiers_;
};

#endif