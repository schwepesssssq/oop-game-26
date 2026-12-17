#ifndef INPUT_SYSTEM_H
#define INPUT_SYSTEM_H

#include <string>

#include "GameCommand.h"
#include "InputConfig.h"

class InputSystem {
 public:
  explicit InputSystem(const InputConfig& config): config_(config) {}
  GameCommand ReadCommand();

 private:
  GameCommand ParseInput(const std::string& input);

  const InputConfig& config_;
};

#endif