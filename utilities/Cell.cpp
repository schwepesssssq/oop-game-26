#include "Serializer.h"
#include "Deserializer.h"
#include "Cell.h"

#include <algorithm>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>

#include "StatusFactory.h"

Cell::Cell(CellType type, int move_cost)
    : type_(type),
      move_cost_(std::max(1, move_cost)),
      is_discovered_(false),
      is_visible_(false) {}

CellType Cell::GetCellType() const { return type_; }

int Cell::GetMoveCost() const { return move_cost_; }

bool Cell::IsDiscovered() const { return is_discovered_; }
bool Cell::IsVisible() const { return is_visible_; }

void Cell::SetCellType(CellType type) { type_ = type; }

void Cell::SetMoveCost(int cost) { move_cost_ = std::max(1, cost); }

void Cell::SetDiscovered(bool discovered) {
  is_discovered_ = discovered;

  if (!discovered) {
    is_visible_ = false;
  }
}

void Cell::SetVisible(bool visible) {
  is_visible_ = visible;
  if (visible) {
    is_discovered_ = true;
  }
}

void Cell::AddTrapStatus(std::unique_ptr<Status> status) {
  if (!status) {
    return;
  }

  trap_statuses_.push_back(std::move(status));
}

std::unique_ptr<Status> Cell::PopRandomTrapStatus() {
  if (trap_statuses_.empty()) return nullptr;

  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<int> dist(0, trap_statuses_.size() - 1);
  int index = dist(gen);

  auto status = std::move(trap_statuses_[index]);
  trap_statuses_.erase(trap_statuses_.begin() + index);
  return status;
}




void Cell::Serialize(std::ostream& out) const { Serializer::Serialize(out, *this); }

Cell Cell::Deserialize(std::istream& in) { return Deserializer::DeserializeCell(in); }
