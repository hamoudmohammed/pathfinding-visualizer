#pragma once

#include "Grid.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace pathfinding {

enum class AlgorithmType {
    BFS,
    DFS,
    Dijkstra,
    AStar
};

struct SearchStep {
    GridPos pos;
    CellState state;
};

struct SearchResult {
    AlgorithmType algorithm = AlgorithmType::BFS;
    bool found = false;
    std::vector<SearchStep> steps;
    std::vector<GridPos> path;
    std::size_t visitedCount = 0;
    std::size_t pathLength = 0;
    double elapsedMicros = 0.0;
};

class Pathfinder {
public:
    static SearchResult run(const Grid& grid, AlgorithmType type);
    static SearchResult runBFS(const Grid& grid);
    static SearchResult runDFS(const Grid& grid);
    static SearchResult runDijkstra(const Grid& grid);
    static SearchResult runAStar(const Grid& grid);

    static int manhattanDistance(const GridPos& a, const GridPos& b) noexcept;
    static std::string algorithmName(AlgorithmType type);
    static std::string shortName(AlgorithmType type);
};

} // namespace pathfinding
