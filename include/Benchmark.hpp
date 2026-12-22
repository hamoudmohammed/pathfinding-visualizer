#pragma once

#include "Grid.hpp"
#include "Pathfinder.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace pathfinding {

struct BenchmarkEntry {
    AlgorithmType algorithm = AlgorithmType::BFS;
    std::string name;
    bool found = false;
    std::size_t visitedCount = 0;
    std::size_t pathLength = 0;
    double avgMicros = 0.0;
};

class Benchmark {
public:
    static std::vector<BenchmarkEntry> compareAll(const Grid& grid, int iterations = 10);
    static std::string formatTable(const std::vector<BenchmarkEntry>& entries);
};

} // namespace pathfinding
