#ifndef INPUT_CONFIG_H
#define INPUT_CONFIG_H

#include <map>
#include <string>

class InputConfig {
 public:
  InputConfig();

  bool Load(const std::string& filename);

  char GetKey(const std::string& action) const;

 private:
  void SetDefaults();

  std::map<std::string, char> bindings_;
};

#endif