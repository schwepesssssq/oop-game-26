#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "InputSystem.h"

class Game;

class Controller {
 public:
  explicit Controller(Game& game);
  void Run();

 private:
  bool ProcessInput();
  void PrintControls() const;

  Game& game_;
  InputSystem input_system_;
};

#endif