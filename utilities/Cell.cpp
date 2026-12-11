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

void Cell::Serialize(std::ostream& out) const {
  out << "CELL\n";

  out << static_cast<int>(type_) << ' ' << move_cost_ << ' '
      << static_cast<int>(is_discovered_) << ' '
      << static_cast<int>(is_visible_) << '\n';

  out << trap_statuses_.size() << '\n';

  for (const auto& status : trap_statuses_) {
    status->Serialize(out);
  }

  out << "END_CELL\n";
}

Cell Cell::Deserialize(std::istream& in) {
  std::string marker;

  if (!(in >> marker) || marker != "CELL") {
    throw std::runtime_error("Expected CELL");
  }

  int type_id;
  int move_cost;
  int discovered;
  int visible;

  if (!(in >> type_id >> move_cost >> discovered >> visible)) {
    throw std::runtime_error("Failed to read cell data");
  }

  if (type_id < 0 || type_id > 2) {
    throw std::runtime_error("Invalid cell type");
  }

  if (move_cost <= 0) {
    throw std::runtime_error("Invalid cell move cost");
  }

  if ((discovered != 0 && discovered != 1) || (visible != 0 && visible != 1)) {
    throw std::runtime_error("Invalid cell visibility");
  }

  if (visible == 1 && discovered == 0) {
    throw std::runtime_error("Invalid cell discovery state");
  }

  Cell cell(static_cast<CellType>(type_id), move_cost);

  cell.is_discovered_ = discovered == 1;
  cell.is_visible_ = visible == 1;

  int trap_count;

  if (!(in >> trap_count) || trap_count < 0) {
    throw std::runtime_error("Invalid trap count");
  }

  StatusFactory factory;

  for (int i = 0; i < trap_count; ++i) {
    auto status = factory.Deserialize(in);

    cell.AddTrapStatus(std::move(status));
  }

  if (!(in >> marker) || marker != "END_CELL") {
    throw std::runtime_error("Expected END_CELL");
  }

  return cell;
}