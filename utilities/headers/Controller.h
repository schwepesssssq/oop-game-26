#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <string>

#include "GameCommand.h"
#include "InputSystem.h"
#include "Visual.h"

class Game;

class Controller {
 public:
  explicit Controller(Game& game);

  CommandType Run();

 private:
  CommandType ProcessInput();

  Game& game_;
  InputSystem input_system_;
  Visual visual_;
  std::string message_;
};

#endif