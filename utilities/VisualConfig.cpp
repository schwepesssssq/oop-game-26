#include "VisualConfig.h"

#include <fstream>
#include <sstream>

bool VisualConfig::ParseMode(const std::string& value, VisualMode& mode) const {
  const std::map<std::string, VisualMode> modes = {
      {"standard", VisualMode::kStandard},
      {"highlight_enemies", VisualMode::kHighlightEnemies},
      {"highlight_walls", VisualMode::kHighlightWalls},
      {"highlight_traps", VisualMode::kHighlightTraps}};

  auto it = modes.find(value);

  if (it == modes.end()) {
    return false;
  }

  mode = it->second;

  return true;
}

bool VisualConfig::ParseEntity(const std::string& value,
                               VisualEntity& entity) const {
  const std::map<std::string, VisualEntity> entities = {
      {"player", VisualEntity::kPlayer},
      {"enemy", VisualEntity::kEnemy},
      {"wall", VisualEntity::kWall},
      {"factory", VisualEntity::kFactory},
      {"free", VisualEntity::kFree},
      {"difficult_terrain", VisualEntity::kDifficultTerrain},
      {"trap", VisualEntity::kTrap},
      {"unknown", VisualEntity::kUnknown},
      {"discovered_wall", VisualEntity::kDiscoveredWall},
      {"discovered_factory", VisualEntity::kDiscoveredFactory}};

  auto it = entities.find(value);

  if (it == entities.end()) {
    return false;
  }

  entity = it->second;

  return true;
}

bool VisualConfig::ParseColor(const std::string& value,
                              VisualColor& color) const {
  const std::map<std::string, VisualColor> colors = {
      {"default", VisualColor::kDefault},
      {"red", VisualColor::kRed},
      {"green", VisualColor::kGreen},
      {"yellow", VisualColor::kYellow},
      {"blue", VisualColor::kBlue},
      {"magenta", VisualColor::kMagenta},
      {"cyan", VisualColor::kCyan},
      {"white", VisualColor::kWhite},
      {"gray", VisualColor::kGray},
      {"bright_red", VisualColor::kBrightRed},
      {"bright_yellow", VisualColor::kBrightYellow},
      {"bright_green", VisualColor::kBrightGreen}};

  auto it = colors.find(value);

  if (it == colors.end()) {
    return false;
  }

  color = it->second;

  return true;
}

bool VisualConfig::ParseSymbol(const std::string& value, char& symbol) const {
  if (value == "SPACE") {
    symbol = ' ';
    return true;
  }

  if (value.size() != 1) {
    return false;
  }

  unsigned char character = value[0];

  if (character < 33 || character > 126) {
    return false;
  }

  symbol = value[0];

  return true;
}

bool VisualConfig::Load(const std::string& filename) {
  std::ifstream file(filename);

  if (!file.is_open()) {
    return false;
  }

  std::map<ConfigKey, VisualSymbol> loaded_symbols;

  VisualMode current_mode = VisualMode::kStandard;

  std::string line;

  while (std::getline(file, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }

    if (line.empty() || line.find_first_not_of(" \t") == std::string::npos) {
      continue;
    }

    if (line.front() == ';') {
      continue;
    }

    if (line.front() == '[') {
      if (line.back() != ']') {
        return false;
      }

      std::string mode_name = line.substr(1, line.size() - 2);

      if (!ParseMode(mode_name, current_mode)) {
        return false;
      }

      continue;
    }

    std::size_t separator = line.find('=');

    if (separator == std::string::npos) {
      return false;
    }

    std::string entity_name = line.substr(0, separator);

    VisualEntity entity;

    if (!ParseEntity(entity_name, entity)) {
      return false;
    }

    std::istringstream stream(line.substr(separator + 1));

    std::string symbol_name;
    std::string color_name;
    std::string extra;

    if (!(stream >> symbol_name >> color_name)) {
      return false;
    }

    if (stream >> extra) {
      return false;
    }

    VisualSymbol visual_symbol;

    if (!ParseSymbol(symbol_name, visual_symbol.symbol)) {
      return false;
    }

    if (!ParseColor(color_name, visual_symbol.color)) {
      return false;
    }

    ConfigKey key{current_mode, entity};

    if (!loaded_symbols.emplace(key, visual_symbol).second) {
      return false;
    }
  }

  if (file.bad() || !file.eof() || loaded_symbols.empty()) {
    return false;
  }

  symbols_.swap(loaded_symbols);

  return true;
}

VisualSymbol VisualConfig::GetSymbol(VisualEntity entity,
                                     VisualMode mode) const {
  auto it = symbols_.find({mode, entity});

  if (it != symbols_.end()) {
    return it->second;
  }

  auto standard = symbols_.find({VisualMode::kStandard, entity});

  if (standard != symbols_.end()) {
    VisualSymbol result = standard->second;

    VisualSymbol default_symbol =
        default_style_.GetSymbol(entity, VisualMode::kStandard);

    VisualSymbol mode_symbol = default_style_.GetSymbol(entity, mode);

    if (mode_symbol.symbol != default_symbol.symbol) {
      result.symbol = mode_symbol.symbol;
    }

    if (mode_symbol.color != default_symbol.color) {
      result.color = mode_symbol.color;
    }

    return result;
  }

  return default_style_.GetSymbol(entity, mode);
}