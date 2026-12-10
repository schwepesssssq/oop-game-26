#include "headers/MapValidator.h"

#include <queue>
#include <utility>
#include <vector>

#include "Map.h"

bool MapValidator::IsConnected(const Map& map, int start_x, int start_y) const {
  if (!map.IsValidPosition(start_x, start_y)) {
    return false;
  }

  if (map.GetCell(start_x, start_y)->GetCellType() != CellType::kFree) {
    return false;
  }

  int width = map.GetWidth();
  int height = map.GetHeight();

  std::vector<std::vector<bool>> visited(height,
                                         std::vector<bool>(width, false));

  std::queue<std::pair<int, int>> positions;

  positions.emplace(start_x, start_y);
  visited[start_y][start_x] = true;

  const int dx[] = {0, 0, -1, 1};
  const int dy[] = {-1, 1, 0, 0};

  while (!positions.empty()) {
    auto [x, y] = positions.front();
    positions.pop();

    for (int i = 0; i < 4; ++i) {
      int new_x = x + dx[i];
      int new_y = y + dy[i];

      if (!map.IsValidPosition(new_x, new_y)) {
        continue;
      }

      if (visited[new_y][new_x]) {
        continue;
      }

      const Cell* cell = map.GetCell(new_x, new_y);

      if (cell->GetCellType() != CellType::kFree) {
        continue;
      }

      visited[new_y][new_x] = true;
      positions.emplace(new_x, new_y);
    }
  }

  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const Cell* cell = map.GetCell(x, y);

      if (cell->GetCellType() == CellType::kFree && !visited[y][x]) {
        return false;
      }
    }
  }

  return true;
}