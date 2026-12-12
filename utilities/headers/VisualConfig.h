#ifndef VISUAL_CONFIG_H
#define VISUAL_CONFIG_H

#include <map>
#include <string>
#include <utility>

#include "StandardVisualStyle.h"
#include "VisualColor.h"
#include "VisualEntity.h"
#include "VisualMode.h"
#include "VisualSymbol.h"

class VisualConfig {
 public:
  bool Load(const std::string& filename);

  VisualSymbol GetSymbol(VisualEntity entity, VisualMode mode) const;

 private:
  bool ParseMode(const std::string& value, VisualMode& mode) const;

  bool ParseEntity(const std::string& value, VisualEntity& entity) const;

  bool ParseColor(const std::string& value, VisualColor& color) const;

  bool ParseSymbol(const std::string& value, char& symbol) const;

  using ConfigKey = std::pair<VisualMode, VisualEntity>;

  std::map<ConfigKey, VisualSymbol> symbols_;

  StandardVisualStyle default_style_;
};

#endif