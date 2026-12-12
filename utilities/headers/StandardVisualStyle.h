#ifndef STANDARD_VISUAL_STYLE_H
#define STANDARD_VISUAL_STYLE_H

#include "VisualEntity.h"
#include "VisualMode.h"
#include "VisualSymbol.h"

class StandardVisualStyle {
 public:
  VisualSymbol GetSymbol(VisualEntity entity, VisualMode mode) const;

 private:
  VisualSymbol GetStandardSymbol(VisualEntity entity) const;
};

#endif