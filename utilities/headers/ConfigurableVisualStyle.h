#ifndef CONFIGURABLE_VISUAL_STYLE_H
#define CONFIGURABLE_VISUAL_STYLE_H

#include <string>

#include "VisualConfig.h"
#include "VisualEntity.h"
#include "VisualMode.h"
#include "VisualSymbol.h"

class ConfigurableVisualStyle {
 public:
  explicit ConfigurableVisualStyle(const std::string& filename = "visual.cfg");

  bool Load(const std::string& filename);

  bool IsConfigLoaded() const;

  VisualSymbol GetSymbol(VisualEntity entity, VisualMode mode) const;

 private:
  VisualConfig config_;
  bool config_loaded_ = false;
};

#endif