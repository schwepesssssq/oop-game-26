#ifndef VISUAL_SYMBOL_H
#define VISUAL_SYMBOL_H

#include "VisualColor.h"

struct VisualSymbol {
  char symbol = ' ';
  VisualColor color = VisualColor::kDefault;
};

#endif