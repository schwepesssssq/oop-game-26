#ifndef VISUAL_H
#define VISUAL_H

#include <string>

#include "StandardVisualStyle.h"
#include "VisualColor.h"
#include "VisualEntity.h"
#include "VisualMode.h"

class Game;
class InputSystem;

template <typename Style = StandardVisualStyle>
class Visual {
 public:
  void Render(const Game& game, const InputSystem& input_system,
              const std::string& message, int current_level,
              int level_count) const;

  void RenderGameResult(const Game& game) const;

  void SetMode(VisualMode mode);
  VisualMode GetMode() const;

  void SwitchMode();

  std::string GetModeName() const;

  const Style& GetStyle() const;

 private:
  void RenderLevel(const Game& game, int current_level, int level_count) const;

  void RenderModifiers(const Game& game) const;
  void RenderPlayer(const Game& game) const;
  void RenderMap(const Game& game) const;

  void RenderControls(const InputSystem& input_system) const;

  void RenderUpgrades(const Game& game, const InputSystem& input_system) const;

  void RenderEntity(VisualEntity entity) const;

  const char* GetAnsiColor(VisualColor color) const;

  Style style_;
  VisualMode mode_ = VisualMode::kStandard;
};

#include "Visual.tpp"

#endif