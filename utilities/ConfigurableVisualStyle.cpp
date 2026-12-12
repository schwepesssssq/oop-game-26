#include "ConfigurableVisualStyle.h"

ConfigurableVisualStyle::ConfigurableVisualStyle(const std::string& filename) {
  Load(filename);
}

bool ConfigurableVisualStyle::Load(const std::string& filename) {
  if (!config_.Load(filename)) {
    return false;
  }

  config_loaded_ = true;
  return true;
}

bool ConfigurableVisualStyle::IsConfigLoaded() const { return config_loaded_; }

VisualSymbol ConfigurableVisualStyle::GetSymbol(VisualEntity entity,
                                                VisualMode mode) const {
  return config_.GetSymbol(entity, mode);
}