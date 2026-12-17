#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <string>

#include "GameCommand.h"
#include "InputSystem.h"
#include "StandardVisualStyle.h"
#include "Visual.h"

class Game;

template <typename Style = StandardVisualStyle>
class Controller {
 public:
  explicit Controller(Game& game, Visual<Style>& visual, int current_level = 1,
                      int level_count = 0, const std::string& message = "");

  CommandType Run();

 private:
  CommandType ProcessInput();

  Game& game_;
  InputConfig input_config_;
  InputSystem input_system_;

  Visual<Style>& visual_;

  std::string message_;

  int current_level_;
  int level_count_;
};

#include "Controller.tpp"

#endif