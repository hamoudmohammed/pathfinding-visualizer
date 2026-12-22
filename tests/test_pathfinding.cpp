#include "Benchmark.hpp"
#include "Grid.hpp"
#include "MazeGenerator.hpp"
#include "Pathfinder.hpp"

#include <array>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace pathfinding;

#define REQUIRE(cond)                                                                              \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            throw std::runtime_error(                                                              \
                std::string("Assertion failed: ") + #cond + " (" + __FILE__ + ":" +                \
                std::to_string(__LINE__) + ")");                                                   \
        }                                                                                          \
    } while (false)

void verifyPathIntegrity(const Grid& grid, const SearchResult& result) {
    REQUIRE(result.found);
    REQUIRE(!result.path.empty());
    REQUIRE(result.path.front() == grid.start());
    REQUIRE(result.path.back() == grid.end());
    REQUIRE(result.pathLength == result.path.size() - 1);

    for (std::size_t i = 0; i < result.path.size(); ++i) {
        REQUIRE(grid.inBounds(result.path[i]));
        REQUIRE(grid.get(result.path[i]) != CellState::Wall);
        if (i > 0) {
            const int stepDist = Pathfinder::manhattanDistance(result.path[i - 1], result.path[i]);
            REQUIRE(stepDist == 1);
        }
    }
}

void testGridBasics() {
    Grid grid(10, 12);
    REQUIRE(grid.rows() == 10);
    REQUIRE(grid.cols() == 12);
    REQUIRE(grid.inBounds(0, 0));
    REQUIRE(grid.inBounds(9, 11));
    REQUIRE(!grid.inBounds(-1, 0));
    REQUIRE(!grid.inBounds(10, 0));
    REQUIRE(!grid.inBounds(0, 12));

    REQUIRE(grid.setStart({1, 1}));
    REQUIRE(grid.setEnd({8, 10}));
    REQUIRE(grid.start() == (GridPos{1, 1}));
    REQUIRE(grid.end() == (GridPos{8, 10}));
    REQUIRE(!grid.setStart({8, 10})); // Cannot overlap end
    REQUIRE(!grid.setEnd({1, 1}));    // Cannot overlap start

    grid.setWall({1, 1}, true);
    REQUIRE(grid.get({1, 1}) == CellState::Start); // Start protected from walls

    grid.setWall({3, 4}, true);
    REQUIRE(grid.get({3, 4}) == CellState::Wall);
    grid.set({2, 2}, CellState::Visited);
    grid.set({2, 3}, CellState::Path);

    grid.clearSearch();
    REQUIRE(grid.get({2, 2}) == CellState::Empty);
    REQUIRE(grid.get({2, 3}) == CellState::Empty);
    REQUIRE(grid.get({3, 4}) == CellState::Wall); // Wall preserved

    grid.clearAll();
    REQUIRE(grid.get({3, 4}) == CellState::Empty);
    REQUIRE(grid.get(grid.start()) == CellState::Start);
    REQUIRE(grid.get(grid.end()) == CellState::End);
}

void testBfsOpenGridShortestPath() {
    Grid grid(15, 20);
    grid.setStart({2, 3});
    grid.setEnd({11, 16});

    const SearchResult res = Pathfinder::runBFS(grid);
    verifyPathIntegrity(grid, res);
    const std::size_t expectedDist = static_cast<std::size_t>(
        Pathfinder::manhattanDistance(grid.start(), grid.end())
    );
    REQUIRE(res.pathLength == expectedDist);
    REQUIRE(res.visitedCount >= res.pathLength);
}

void testDfsOpenGridValidPath() {
    Grid grid(15, 20);
    grid.setStart({2, 3});
    grid.setEnd({11, 16});

    const SearchResult res = Pathfinder::runDFS(grid);
    verifyPathIntegrity(grid, res);
    REQUIRE(res.pathLength >= static_cast<std::size_t>(
        Pathfinder::manhattanDistance(grid.start(), grid.end())
    ));
}

void testDijkstraMatchesBfsOptimality() {
    Grid grid(15, 21);
    grid.setStart({7, 2});
    grid.setEnd({7, 18});

    // U-shaped obstacle barrier
    for (int r = 3; r <= 11; ++r) {
        grid.setWall({r, 10}, true);
    }
    for (int c = 6; c <= 10; ++c) {
        grid.setWall({3, c}, true);
        grid.setWall({11, c}, true);
    }

    const SearchResult bfs = Pathfinder::runBFS(grid);
    const SearchResult dijkstra = Pathfinder::runDijkstra(grid);
    verifyPathIntegrity(grid, bfs);
    verifyPathIntegrity(grid, dijkstra);
    REQUIRE(dijkstra.pathLength == bfs.pathLength);
}

void testAStarOptimalityAndEfficiency() {
    Grid grid(21, 31);
    grid.setStart({10, 2});
    grid.setEnd({10, 28});

    // Vertical wall forcing a small detour
    for (int r = 6; r <= 14; ++r) {
        grid.setWall({r, 15}, true);
    }

    const SearchResult bfs = Pathfinder::runBFS(grid);
    const SearchResult dijkstra = Pathfinder::runDijkstra(grid);
    const SearchResult astar = Pathfinder::runAStar(grid);

    verifyPathIntegrity(grid, bfs);
    verifyPathIntegrity(grid, dijkstra);
    verifyPathIntegrity(grid, astar);

    REQUIRE(astar.pathLength == bfs.pathLength);
    REQUIRE(astar.pathLength == dijkstra.pathLength);
    REQUIRE(astar.visitedCount < bfs.visitedCount);
}

void testObstacleDetourAllAlgorithms() {
    Grid grid(11, 15);
    grid.setStart({5, 1});
    grid.setEnd({5, 13});

    // Full vertical wall at col 7 except gap at row 1
    for (int r = 0; r < grid.rows(); ++r) {
        if (r != 1) {
            grid.setWall({r, 7}, true);
        }
    }

    const SearchResult bfs = Pathfinder::runBFS(grid);
    const SearchResult dfs = Pathfinder::runDFS(grid);
    const SearchResult dijkstra = Pathfinder::runDijkstra(grid);
    const SearchResult astar = Pathfinder::runAStar(grid);

    verifyPathIntegrity(grid, bfs);
    verifyPathIntegrity(grid, dfs);
    verifyPathIntegrity(grid, dijkstra);
    verifyPathIntegrity(grid, astar);

    // Exact shortest path: up 4 (5->1), right 12 (1->13), down 4 (1->5) = 20
    REQUIRE(bfs.pathLength == 20);
    REQUIRE(dijkstra.pathLength == 20);
    REQUIRE(astar.pathLength == 20);
    REQUIRE(dfs.pathLength >= 20);
}

void testUnreachableTargetAllAlgorithms() {
    Grid grid(11, 11);
    grid.setStart({5, 2});
    grid.setEnd({5, 8});

    // Solid vertical wall completely separating start and end
    for (int r = 0; r < grid.rows(); ++r) {
        grid.setWall({r, 5}, true);
    }

    const std::array<AlgorithmType, 4> algos = {
        AlgorithmType::BFS,
        AlgorithmType::DFS,
        AlgorithmType::Dijkstra,
        AlgorithmType::AStar
    };

    for (const AlgorithmType algo : algos) {
        const SearchResult res = Pathfinder::run(grid, algo);
        REQUIRE(!res.found);
        REQUIRE(res.path.empty());
        REQUIRE(res.pathLength == 0);
        REQUIRE(res.visitedCount > 0);
    }
}

void testAdjacentStartAndEnd() {
    Grid grid(7, 7);
    grid.setStart({3, 3});
    grid.setEnd({3, 4});

    const std::array<AlgorithmType, 4> algos = {
        AlgorithmType::BFS,
        AlgorithmType::DFS,
        AlgorithmType::Dijkstra,
        AlgorithmType::AStar
    };

    for (const AlgorithmType algo : algos) {
        const SearchResult res = Pathfinder::run(grid, algo);
        verifyPathIntegrity(grid, res);
        if (algo == AlgorithmType::DFS) {
            REQUIRE(res.pathLength >= 1);
        } else {
            REQUIRE(res.pathLength == 1);
        }
    }
}

void testManhattanHeuristic() {
    REQUIRE(Pathfinder::manhattanDistance({0, 0}, {0, 0}) == 0);
    REQUIRE(Pathfinder::manhattanDistance({2, 3}, {7, 9}) == 11);
    REQUIRE(Pathfinder::manhattanDistance({7, 9}, {2, 3}) == 11);
}

void testMazeGeneratorSolvable() {
    for (unsigned int seed : {42u, 1337u, 2026u}) {
        Grid grid(25, 41);
        grid.setStart({12, 6}); // Even coordinates to verify lattice connection
        grid.setEnd({12, 34});
        MazeGenerator::generateRecursiveBacktracker(grid, 0.10, seed);

        const SearchResult bfs = Pathfinder::runBFS(grid);
        const SearchResult dfs = Pathfinder::runDFS(grid);
        const SearchResult dijkstra = Pathfinder::runDijkstra(grid);
        const SearchResult astar = Pathfinder::runAStar(grid);

        verifyPathIntegrity(grid, bfs);
        verifyPathIntegrity(grid, dfs);
        verifyPathIntegrity(grid, dijkstra);
        verifyPathIntegrity(grid, astar);

        REQUIRE(dijkstra.pathLength == bfs.pathLength);
        REQUIRE(astar.pathLength == bfs.pathLength);
        REQUIRE(dfs.pathLength >= bfs.pathLength);
    }
}

void testRandomObstaclesPreservesEndpoints() {
    Grid grid(25, 41);
    MazeGenerator::generateRandomObstacles(grid, 0.30, 99u);

    REQUIRE(grid.get(grid.start()) == CellState::Start);
    REQUIRE(grid.get(grid.end()) == CellState::End);

    int wallCount = 0;
    for (int r = 0; r < grid.rows(); ++r) {
        for (int c = 0; c < grid.cols(); ++c) {
            if (grid.get(r, c) == CellState::Wall) {
                ++wallCount;
            }
        }
    }
    REQUIRE(wallCount > 150);
    REQUIRE(wallCount < 500);
}

void testBenchmarkComparison() {
    Grid grid(25, 41);
    MazeGenerator::generateRecursiveBacktracker(grid, 0.12, 777u);

    const auto results = Benchmark::compareAll(grid, 5);
    REQUIRE(results.size() == 4);

    for (const auto& entry : results) {
        REQUIRE(entry.found);
        REQUIRE(entry.visitedCount > 0);
        REQUIRE(entry.pathLength > 0);
        REQUIRE(entry.avgMicros >= 0.0);
    }

    // BFS (0), Dijkstra (2), A* (3) must all agree on optimal path length
    REQUIRE(results[0].pathLength == results[2].pathLength);
    REQUIRE(results[0].pathLength == results[3].pathLength);

    const std::string table = Benchmark::formatTable(results);
    REQUIRE(table.find("BFS") != std::string::npos);
    REQUIRE(table.find("DFS") != std::string::npos);
    REQUIRE(table.find("Dijkstra") != std::string::npos);
    REQUIRE(table.find("A*") != std::string::npos);
}

} // namespace

int main() {
    struct TestCase {
        const char* name;
        std::function<void()> fn;
    };

    const std::vector<TestCase> tests = {
        {"Grid Basics", testGridBasics},
        {"BFS Open Grid Shortest Path", testBfsOpenGridShortestPath},
        {"DFS Open Grid Valid Path", testDfsOpenGridValidPath},
        {"Dijkstra Matches BFS Optimality", testDijkstraMatchesBfsOptimality},
        {"A* Optimality and Efficiency", testAStarOptimalityAndEfficiency},
        {"Obstacle Detour (All Algorithms)", testObstacleDetourAllAlgorithms},
        {"Unreachable Target (All Algorithms)", testUnreachableTargetAllAlgorithms},
        {"Adjacent Start and End", testAdjacentStartAndEnd},
        {"Manhattan Heuristic", testManhattanHeuristic},
        {"Maze Generator Solvable", testMazeGeneratorSolvable},
        {"Random Obstacles Preserves Endpoints", testRandomObstaclesPreservesEndpoints},
        {"Benchmark Comparison", testBenchmarkComparison}
    };

    int passed = 0;
    for (const auto& test : tests) {
        try {
            test.fn();
            std::cout << "[PASS] " << test.name << "\n";
            ++passed;
        } catch (const std::exception& ex) {
            std::cerr << "[FAIL] " << test.name << ": " << ex.what() << "\n";
            return EXIT_FAILURE;
        }
    }

    std::cout << "\nAll " << passed << "/" << tests.size() << " pathfinding unit tests passed!\n";
    return EXIT_SUCCESS;
}
