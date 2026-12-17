#ifndef MAP_H
#define MAP_H

#include <istream>
#include <memory>
#include <ostream>
#include <vector>

#include "Cell.h"
#include "Robot.h"

class RobotFactory;

class Map {
  friend class Serializer;
  friend class Deserializer;
 public:
  static constexpr int kMinSize = 5;
  static constexpr int kMaxSize = 50;
  void Serialize(std::ostream& out) const;

  static Map Deserialize(std::istream& in);

  Map(int width, int height);
  ~Map();
  Map(Map&& other) noexcept;
  Map& operator=(Map&& other) noexcept;
  Map(const Map&) = delete;
  Map& operator=(const Map&) = delete;

  int GetWidth() const;
  int GetHeight() const;

  bool IsValidPosition(int x, int y) const;

  Cell* GetCell(int x, int y);
  const Cell* GetCell(int x, int y) const;

  bool IsCellWalkable(int x, int y) const;

  std::vector<Robot*> GetRobots() const;

  void AddRobot(std::unique_ptr<Robot> robot);
  void DeleteRobot(Robot* robot);

  std::unique_ptr<Robot> ExtractRobot(Robot* robot);

  std::vector<RobotFactory*> GetFactories() const;

  void AddFactory(std::unique_ptr<RobotFactory> factory);
  void DeleteFactory(RobotFactory* factory);

  void UpdateVisibility(int center_x, int center_y, int vision_radius);
  bool SwapRobot(Robot* robot, std::unique_ptr<Robot>& replacement) noexcept;
  bool SwapRobot(Robot* robot, Map& other_map, Robot* other_robot) noexcept;

 private:
  void InitMap();

  int width_;
  int height_;

  std::vector<std::vector<Cell>> grid_;
  void ValidateLoadedMap() const;
  std::vector<std::unique_ptr<Robot>> robots_;
  std::vector<std::unique_ptr<RobotFactory>> factories_;
};

#endif