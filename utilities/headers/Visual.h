#ifndef VISUAL_H
#define VISUAL_H

#include <string>

class Game;
class InputSystem;

class Visual {
 public:
  void Render(const Game& game, const InputSystem& input_system,
              const std::string& message) const;

  void RenderGameResult(const Game& game) const;

 private:
  void RenderPlayer(const Game& game) const;
  void RenderMap(const Game& game) const;
  void RenderControls(const InputSystem& input_system) const;
  void RenderUpgrades(const Game& game, const InputSystem& input_system) const;
};

#endif