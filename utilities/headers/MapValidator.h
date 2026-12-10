#ifndef MAP_VALIDATOR_H
#define MAP_VALIDATOR_H

class Map;

class MapValidator {
 public:
  bool IsConnected(const Map& map, int start_x, int start_y) const;
};

#endif