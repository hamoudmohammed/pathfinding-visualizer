#include "MazeGenerator.hpp"

#include <algorithm>
#include <array>
#include <random>
#include <stack>
#include <vector>

namespace pathfinding {

namespace {

std::mt19937 makeRng(std::optional<unsigned int> seed) {
    if (seed.has_value()) {
        return std::mt19937(*seed);
    }
    std::random_device rd;
    return std::mt19937(rd());
}

void connectToOddLattice(Grid& grid, const GridPos& pos) {
    // Ensure pos is connected to the nearest carved odd-coordinate cell
    const int targetRow = (pos.row % 2 == 1)
        ? pos.row
        : (pos.row + 1 < grid.rows() ? pos.row + 1 : std::max(0, pos.row - 1));
    const int targetCol = (pos.col % 2 == 1)
        ? pos.col
        : (pos.col + 1 < grid.cols() ? pos.col + 1 : std::max(0, pos.col - 1));

    int r = pos.row;
    int c = pos.col;
    while (r != targetRow) {
        r += (targetRow > r) ? 1 : -1;
        grid.setWall({r, c}, false);
    }
    while (c != targetCol) {
        c += (targetCol > c) ? 1 : -1;
        grid.setWall({r, c}, false);
    }
}

} // namespace

void MazeGenerator::generateRecursiveBacktracker(
    Grid& grid,
    double braidRatio,
    std::optional<unsigned int> seed) {
    grid.clearAll();
    const int rows = grid.rows();
    const int cols = grid.cols();

    if (rows < 3 || cols < 3) {
        return;
    }

    auto rng = makeRng(seed);

    // Fill entire grid with walls (start and end are preserved by setWall)
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            grid.setWall({r, c}, true);
        }
    }

    std::vector<std::vector<bool>> visited(
        static_cast<std::size_t>(rows),
        std::vector<bool>(static_cast<std::size_t>(cols), false)
    );

    const GridPos origin{1, 1};
    visited[static_cast<std::size_t>(origin.row)][static_cast<std::size_t>(origin.col)] = true;
    grid.setWall(origin, false);

    std::stack<GridPos> stack;
    stack.push(origin);

    static constexpr std::array<GridPos, 4> kJumpDirs = {{
        {-2, 0},
        {0, 2},
        {2, 0},
        {0, -2}
    }};

    while (!stack.empty()) {
        const GridPos current = stack.top();

        std::vector<GridPos> unvisitedNeighbors;
        for (const auto& dir : kJumpDirs) {
            const int nr = current.row + dir.row;
            const int nc = current.col + dir.col;
            if (nr > 0 && nr < rows - 1 && nc > 0 && nc < cols - 1 &&
                !visited[static_cast<std::size_t>(nr)][static_cast<std::size_t>(nc)]) {
                unvisitedNeighbors.push_back({nr, nc});
            }
        }

        if (unvisitedNeighbors.empty()) {
            stack.pop();
            continue;
        }

        std::uniform_int_distribution<std::size_t> pick(0, unvisitedNeighbors.size() - 1);
        const GridPos next = unvisitedNeighbors[pick(rng)];
        const GridPos between{(current.row + next.row) / 2, (current.col + next.col) / 2};

        grid.setWall(between, false);
        grid.setWall(next, false);
        visited[static_cast<std::size_t>(next.row)][static_cast<std::size_t>(next.col)] = true;
        stack.push(next);
    }

    // Add a small fraction of extra openings (loops) so shortest-path vs DFS differences shine
    if (braidRatio > 0.0) {
        std::uniform_real_distribution<double> prob(0.0, 1.0);
        for (int r = 1; r < rows - 1; ++r) {
            for (int c = 1; c < cols - 1; ++c) {
                if (grid.get(r, c) != CellState::Wall) {
                    continue;
                }
                const bool verticalPassage = (grid.get(r - 1, c) != CellState::Wall &&
                                              grid.get(r + 1, c) != CellState::Wall &&
                                              grid.get(r, c - 1) == CellState::Wall &&
                                              grid.get(r, c + 1) == CellState::Wall);
                const bool horizontalPassage = (grid.get(r, c - 1) != CellState::Wall &&
                                                grid.get(r, c + 1) != CellState::Wall &&
                                                grid.get(r - 1, c) == CellState::Wall &&
                                                grid.get(r + 1, c) == CellState::Wall);
                if ((verticalPassage || horizontalPassage) && prob(rng) < braidRatio) {
                    grid.setWall({r, c}, false);
                }
            }
        }
    }

    // Guarantee start and end are connected to the carved maze
    connectToOddLattice(grid, grid.start());
    connectToOddLattice(grid, grid.end());
    grid.clearSearch();
}

void MazeGenerator::generateRandomObstacles(
    Grid& grid,
    double density,
    std::optional<unsigned int> seed) {
    grid.clearAll();
    auto rng = makeRng(seed);
    std::uniform_real_distribution<double> dist(0.0, 1.0);

    for (int r = 0; r < grid.rows(); ++r) {
        for (int c = 0; c < grid.cols(); ++c) {
            const GridPos pos{r, c};
            if (pos == grid.start() || pos == grid.end()) {
                continue;
            }
            if (dist(rng) < density) {
                grid.setWall(pos, true);
            }
        }
    }
}

} // namespace pathfinding
