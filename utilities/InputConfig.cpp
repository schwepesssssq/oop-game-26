#include "headers/InputConfig.h"

#include <cctype>
#include <fstream>
#include <set>

InputConfig::InputConfig() { SetDefaults(); }

void InputConfig::SetDefaults() {
  bindings_ = {{"move_up", 'w'},       {"move_down", 's'},
               {"move_left", 'a'},     {"move_right", 'd'},
               {"ability_1", '1'},     {"ability_2", '2'},
               {"ability_3", '3'},     {"ability_4", '4'},
               {"learn_ability", 'l'}, {"upgrade_ability", 'u'},
               {"save", 'p'},          {"load", 'o'},
               {"exit", 'q'},          {"switch_visual_mode", 'v'}};
}

char InputConfig::GetKey(const std::string& action) const {
  auto it = bindings_.find(action);

  if (it == bindings_.end()) {
    return '\0';
  }

  return it->second;
}

bool InputConfig::Load(const std::string& filename) {
  SetDefaults();

  std::ifstream file(filename);

  if (!file.is_open()) {
    return false;
  }

  std::map<std::string, char> loaded_bindings;
  std::set<char> used_keys;

  std::string line;

  while (std::getline(file, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }

    if (line.empty()) {
      continue;
    }

    std::size_t separator = line.find('=');

    if (separator == std::string::npos) {
      return false;
    }

    std::string action = line.substr(0, separator);
    std::string value = line.substr(separator + 1);

    if (bindings_.count(action) == 0) {
      return false;
    }

    if (value.size() != 1) {
      return false;
    }

    unsigned char symbol = value[0];

    if (!std::isalnum(symbol)) {
      return false;
    }

    char key = std::tolower(symbol);

    if (loaded_bindings.count(action) != 0) {
      return false;
    }

    if (used_keys.count(key) != 0) {
      return false;
    }

    loaded_bindings[action] = key;
    used_keys.insert(key);
  }

  if (file.bad() || !file.eof()) {
    return false;
  }

  // Compatibility with older controls.cfg files.
  if (loaded_bindings.count("switch_visual_mode") == 0) {
    char default_key = bindings_.at("switch_visual_mode");

    if (used_keys.count(default_key) != 0) {
      return false;
    }

    loaded_bindings.emplace("switch_visual_mode", default_key);

    used_keys.insert(default_key);
  }

  if (loaded_bindings.size() != bindings_.size()) {
    return false;
  }

  bindings_ = loaded_bindings;

  return true;
}