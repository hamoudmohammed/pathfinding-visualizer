#include "Grid.hpp"

#include <array>
#include <stdexcept>

namespace pathfinding {

Grid::Grid(int rows, int cols)
    : rows_(rows),
      cols_(cols),
      cells_(static_cast<std::size_t>(rows) * static_cast<std::size_t>(cols), CellState::Empty),
      start_{rows / 2, cols / 6},
      end_{rows / 2, cols - 1 - cols / 6} {
    if (rows <= 0 || cols <= 0) {
        throw std::invalid_argument("Grid dimensions must be positive");
    }
    if (start_ == end_ && cols > 1) {
        end_ = {0, cols - 1};
    }
    cells_[index(start_.row, start_.col)] = CellState::Start;
    cells_[index(end_.row, end_.col)] = CellState::End;
}

bool Grid::inBounds(int row, int col) const noexcept {
    return row >= 0 && row < rows_ && col >= 0 && col < cols_;
}

bool Grid::inBounds(const GridPos& pos) const noexcept {
    return inBounds(pos.row, pos.col);
}

std::size_t Grid::index(int row, int col) const noexcept {
    return static_cast<std::size_t>(row) * static_cast<std::size_t>(cols_) + static_cast<std::size_t>(col);
}

CellState Grid::get(int row, int col) const {
    if (!inBounds(row, col)) {
        throw std::out_of_range("Grid position out of bounds");
    }
    return cells_[index(row, col)];
}

CellState Grid::get(const GridPos& pos) const {
    return get(pos.row, pos.col);
}

void Grid::set(int row, int col, CellState state) {
    if (!inBounds(row, col)) {
        return;
    }
    cells_[index(row, col)] = state;
}

void Grid::set(const GridPos& pos, CellState state) {
    set(pos.row, pos.col, state);
}

bool Grid::setStart(const GridPos& pos) {
    if (!inBounds(pos) || pos == end_) {
        return false;
    }
    cells_[index(start_.row, start_.col)] = CellState::Empty;
    start_ = pos;
    cells_[index(start_.row, start_.col)] = CellState::Start;
    return true;
}

bool Grid::setEnd(const GridPos& pos) {
    if (!inBounds(pos) || pos == start_) {
        return false;
    }
    cells_[index(end_.row, end_.col)] = CellState::Empty;
    end_ = pos;
    cells_[index(end_.row, end_.col)] = CellState::End;
    return true;
}

void Grid::setWall(const GridPos& pos, bool isWall) {
    if (!inBounds(pos) || pos == start_ || pos == end_) {
        return;
    }
    cells_[index(pos.row, pos.col)] = isWall ? CellState::Wall : CellState::Empty;
}

bool Grid::isWalkable(const GridPos& pos) const noexcept {
    if (!inBounds(pos)) {
        return false;
    }
    return cells_[index(pos.row, pos.col)] != CellState::Wall;
}

std::vector<GridPos> Grid::neighbors(const GridPos& pos) const {
    static constexpr std::array<GridPos, 4> kDirections = {{
        {-1, 0},
        {0, 1},
        {1, 0},
        {0, -1}
    }};

    std::vector<GridPos> result;
    result.reserve(4);
    for (const auto& dir : kDirections) {
        const GridPos next{pos.row + dir.row, pos.col + dir.col};
        if (isWalkable(next)) {
            result.push_back(next);
        }
    }
    return result;
}

void Grid::clearSearch() {
    for (auto& cell : cells_) {
        if (cell == CellState::Frontier || cell == CellState::Visited || cell == CellState::Path) {
            cell = CellState::Empty;
        }
    }
    cells_[index(start_.row, start_.col)] = CellState::Start;
    cells_[index(end_.row, end_.col)] = CellState::End;
}

void Grid::clearAll() {
    std::fill(cells_.begin(), cells_.end(), CellState::Empty);
    cells_[index(start_.row, start_.col)] = CellState::Start;
    cells_[index(end_.row, end_.col)] = CellState::End;
}

} // namespace pathfinding
