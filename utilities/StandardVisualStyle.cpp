#include "StandardVisualStyle.h"

#include <stdexcept>

VisualSymbol StandardVisualStyle::GetStandardSymbol(VisualEntity entity) const {
  switch (entity) {
    case VisualEntity::kPlayer:
      return {'P', VisualColor::kBlue};

    case VisualEntity::kEnemy:
      return {'E', VisualColor::kRed};

    case VisualEntity::kWall:
      return {'#', VisualColor::kYellow};

    case VisualEntity::kFactory:
      return {'F', VisualColor::kMagenta};

    case VisualEntity::kFree:
      return {' ', VisualColor::kDefault};

    case VisualEntity::kDifficultTerrain:
      return {',', VisualColor::kGray};

    case VisualEntity::kTrap:
      return {' ', VisualColor::kDefault};

    case VisualEntity::kUnknown:
      return {'?', VisualColor::kGray};

    case VisualEntity::kDiscoveredWall:
      return {'#', VisualColor::kGray};

    case VisualEntity::kDiscoveredFactory:
      return {'F', VisualColor::kGray};
  }

  throw std::invalid_argument("Invalid visual entity");
}

VisualSymbol StandardVisualStyle::GetSymbol(VisualEntity entity,
                                            VisualMode mode) const {
  VisualSymbol result = GetStandardSymbol(entity);

  switch (mode) {
    case VisualMode::kStandard:
      break;

    case VisualMode::kHighlightEnemies:
      if (entity == VisualEntity::kEnemy) {
        result.color = VisualColor::kBrightRed;
      }
      break;

    case VisualMode::kHighlightWalls:
      if (entity == VisualEntity::kWall) {
        result.color = VisualColor::kBrightYellow;
      }
      break;

    case VisualMode::kHighlightTraps:
      if (entity == VisualEntity::kTrap) {
        result.symbol = 'T';
        result.color = VisualColor::kBrightGreen;
      }
      break;

    default:
      throw std::invalid_argument("Invalid visual mode");
  }

  return result;
}