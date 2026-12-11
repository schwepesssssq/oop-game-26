#ifndef ROBOTFACTORY_H
#define ROBOTFACTORY_H

#include <istream>
#include <memory>
#include <ostream>

class Game;

class RobotFactory {
 public:
  RobotFactory(int x, int y, int spawn_interval);

  bool UpdateAndTrySpawn(Game& game);

  int GetPosX() const;
  int GetPosY() const;
  int GetMoveCount() const;
  int GetSpawnInterval() const;

  void Serialize(std::ostream& out) const;

  static std::unique_ptr<RobotFactory> Deserialize(std::istream& in);

 private:
  const int top_left_x_;
  const int top_left_y_;
  int spawn_interval_;
  int move_count_;
};

#endif