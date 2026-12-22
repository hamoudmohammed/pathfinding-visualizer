#include "Visualizer.hpp"

#include <filesystem>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc >= 3 && std::string(argv[1]) == "--capture-demo") {
        const std::filesystem::path outDir(argv[2]);
        std::filesystem::create_directories(outDir);

        pathfinding::Visualizer app(25, 41, true);

        // 1. A* on generated maze with full benchmark comparison
        app.generateMaze(2026u);
        app.selectAlgorithm(pathfinding::AlgorithmType::AStar);
        app.runBenchmarkComparison();
        if (!app.saveFrameToPng((outDir / "astar_maze.png").string())) {
            std::cerr << "Failed to save astar_maze.png\n";
            return 1;
        }

        // 2. DFS on the same maze (shows non-optimal deep exploration)
        app.selectAlgorithm(pathfinding::AlgorithmType::DFS);
        app.runBenchmarkComparison();
        if (!app.saveFrameToPng((outDir / "dfs_maze.png").string())) {
            std::cerr << "Failed to save dfs_maze.png\n";
            return 1;
        }

        // 3. BFS on random obstacles (shows uniform wave expansion)
        app.generateRandomWalls(1337u);
        app.selectAlgorithm(pathfinding::AlgorithmType::BFS);
        app.runBenchmarkComparison();
        if (!app.saveFrameToPng((outDir / "bfs_obstacles.png").string())) {
            std::cerr << "Failed to save bfs_obstacles.png\n";
            return 1;
        }

        std::cout << "Demo screenshots saved to " << outDir.string() << "\n";
        return 0;
    }

    pathfinding::Visualizer app(25, 41);
    app.run();
    return 0;
}
