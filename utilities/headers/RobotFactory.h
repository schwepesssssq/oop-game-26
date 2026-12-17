#ifndef ROBOTFACTORY_H
#define ROBOTFACTORY_H

#include <istream>
#include <memory>
#include <ostream>

class Game;

class RobotFactory {
  friend class Serializer;
  friend class Deserializer;
 public:
  RobotFactory(int x, int y, int spawn_interval, int ability_id = -1);
  int GetAbilityId() const { return ability_id_; }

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
  int ability_id_;
};

#endif