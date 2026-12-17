#ifndef CELL_H
#define CELL_H

#include <istream>
#include <memory>
#include <ostream>
#include <vector>

#include "../../statuses/Status.h"

enum class CellType {
  kWall,
  kFree,
  kFactory,
};

class Cell {
  friend class Serializer;
  friend class Deserializer;
 public:
  Cell(CellType type, int move_cost);

  CellType GetCellType() const;
  int GetMoveCost() const;
  bool IsDiscovered() const;
  bool IsVisible() const;
  void SetDiscovered(bool discovered);
  void SetVisible(bool visible);

  void SetCellType(CellType type);
  void SetMoveCost(int cost);
  void AddTrapStatus(std::unique_ptr<Status> status);
  std::unique_ptr<Status> PopRandomTrapStatus();
  bool HasTraps() const { return !trap_statuses_.empty(); }
  void Serialize(std::ostream& out) const;

  static Cell Deserialize(std::istream& in);

 private:
  CellType type_;
  int move_cost_;
  bool is_discovered_;
  bool is_visible_;
  std::vector<std::unique_ptr<Status>> trap_statuses_;
};

#endif