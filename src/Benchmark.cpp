#include "Benchmark.hpp"

#include <algorithm>
#include <array>
#include <iomanip>
#include <sstream>

namespace pathfinding {

std::vector<BenchmarkEntry> Benchmark::compareAll(const Grid& grid, int iterations) {
    static constexpr std::array<AlgorithmType, 4> kAlgorithms = {
        AlgorithmType::BFS,
        AlgorithmType::DFS,
        AlgorithmType::Dijkstra,
        AlgorithmType::AStar
    };

    const int runs = std::max(1, iterations);
    std::vector<BenchmarkEntry> entries;
    entries.reserve(kAlgorithms.size());

    for (const AlgorithmType algo : kAlgorithms) {
        double totalMicros = 0.0;
        SearchResult lastResult;

        for (int i = 0; i < runs; ++i) {
            lastResult = Pathfinder::run(grid, algo);
            totalMicros += lastResult.elapsedMicros;
        }

        BenchmarkEntry entry;
        entry.algorithm = algo;
        entry.name = Pathfinder::shortName(algo);
        entry.found = lastResult.found;
        entry.visitedCount = lastResult.visitedCount;
        entry.pathLength = lastResult.pathLength;
        entry.avgMicros = totalMicros / static_cast<double>(runs);
        entries.push_back(entry);
    }

    return entries;
}

std::string Benchmark::formatTable(const std::vector<BenchmarkEntry>& entries) {
    std::ostringstream oss;
    oss << "+------------+---------+---------+-----------+-----------+\n";
    oss << "| Algorithm  | Found   | Visited | Path Len  | Avg Time  |\n";
    oss << "+------------+---------+---------+-----------+-----------+\n";

    for (const auto& entry : entries) {
        std::ostringstream timeStr;
        if (entry.avgMicros >= 1000.0) {
            timeStr << std::fixed << std::setprecision(2) << (entry.avgMicros / 1000.0) << " ms";
        } else {
            timeStr << std::fixed << std::setprecision(0) << entry.avgMicros << " us";
        }

        oss << "| " << std::left << std::setw(10) << entry.name
            << " | " << std::setw(7) << (entry.found ? "Yes" : "No")
            << " | " << std::right << std::setw(7) << entry.visitedCount
            << " | " << std::setw(9) << (entry.found ? std::to_string(entry.pathLength) : "N/A")
            << " | " << std::setw(9) << timeStr.str()
            << " |\n";
    }

    oss << "+------------+---------+---------+-----------+-----------+\n";
    return oss.str();
}

} // namespace pathfinding
