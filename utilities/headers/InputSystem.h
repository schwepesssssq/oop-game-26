#ifndef INPUT_SYSTEM_H
#define INPUT_SYSTEM_H

#include <string>

#include "GameCommand.h"
#include "InputConfig.h"

class InputSystem {
 public:
  bool LoadConfig(const std::string& filename);
  GameCommand ReadCommand();
  char GetKey(const std::string& action) const;

 private:
  GameCommand ParseInput(const std::string& input);

  InputConfig config_;
};

#endif