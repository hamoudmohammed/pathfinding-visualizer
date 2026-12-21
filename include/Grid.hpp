#pragma once

#include <cstddef>
#include <functional>
#include <vector>

namespace pathfinding {

struct GridPos {
    int row = 0;
    int col = 0;

    bool operator==(const GridPos& other) const noexcept {
        return row == other.row && col == other.col;
    }

    bool operator!=(const GridPos& other) const noexcept {
        return !(*this == other);
    }

    bool operator<(const GridPos& other) const noexcept {
        if (row != other.row) {
            return row < other.row;
        }
        return col < other.col;
    }
};

struct GridPosHash {
    std::size_t operator()(const GridPos& pos) const noexcept {
        const std::size_t h1 = std::hash<int>{}(pos.row);
        const std::size_t h2 = std::hash<int>{}(pos.col);
        return h1 ^ (h2 + 0x9e3779b9u + (h1 << 6) + (h1 >> 2));
    }
};

enum class CellState {
    Empty,
    Wall,
    Start,
    End,
    Frontier,
    Visited,
    Path
};

class Grid {
public:
    Grid(int rows = 25, int cols = 41);

    int rows() const noexcept { return rows_; }
    int cols() const noexcept { return cols_; }

    bool inBounds(int row, int col) const noexcept;
    bool inBounds(const GridPos& pos) const noexcept;

    CellState get(int row, int col) const;
    CellState get(const GridPos& pos) const;
    void set(int row, int col, CellState state);
    void set(const GridPos& pos, CellState state);

    GridPos start() const noexcept { return start_; }
    GridPos end() const noexcept { return end_; }

    bool setStart(const GridPos& pos);
    bool setEnd(const GridPos& pos);
    void setWall(const GridPos& pos, bool isWall);

    bool isWalkable(const GridPos& pos) const noexcept;
    std::vector<GridPos> neighbors(const GridPos& pos) const;

    void clearSearch();
    void clearAll();

private:
    std::size_t index(int row, int col) const noexcept;

    int rows_;
    int cols_;
    std::vector<CellState> cells_;
    GridPos start_;
    GridPos end_;
};

} // namespace pathfinding
