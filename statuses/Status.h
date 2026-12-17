#ifndef STATUS_H
#define STATUS_H

#include <ostream>
#include <string>

class Robot;

class IObjectVisitor;

class Status {
 public:
  virtual ~Status() = default;

  virtual void Accept(IObjectVisitor& visitor) const = 0;
  virtual void Serialize(std::ostream& out) const = 0;

  virtual void OnTurnStart(Robot& target) = 0;
  virtual void OnTurnEnd(Robot& target) = 0;

  virtual bool CanMove() const { return true; }
  virtual bool CanUseAbility() const { return true; }

  virtual int ModifyDamage(int incoming_damage) { return incoming_damage; }

  virtual void Stack() = 0;

  virtual bool IsExpired() const = 0;

  virtual std::string GetName() const = 0;
};

#endif