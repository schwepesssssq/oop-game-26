#ifndef ABILITY_LOG_H
#define ABILITY_LOG_H

#include <string>

class Robot;

class AbilityLog {
 public:
  explicit AbilityLog(const Robot& user);

  void Error(const std::string& ability, const std::string& reason) const;

 private:
  const Robot& user_;
};

#endif