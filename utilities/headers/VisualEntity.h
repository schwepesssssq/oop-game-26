#ifndef VISUAL_ENTITY_H
#define VISUAL_ENTITY_H

enum class VisualEntity {
  kPlayer,
  kEnemy,
  kWall,
  kFactory,
  kFree,
  kDifficultTerrain,
  kTrap,
  kUnknown,
  kDiscoveredWall,
  kDiscoveredFactory
};

#endif