# Pathfinding Visualizer (C++17 & SFML)

An interactive desktop visualizer built in **C++17**, **SFML**, and **CMake** that demonstrates how classic graph search algorithms explore a 2D grid, navigate mazes and obstacles, and compare in runtime and search efficiency.

![A* Search on a Generated Maze](docs/screenshots/astar_maze.png)

## Features

- **4 Classic Pathfinding Algorithms**:
  - **BFS (Breadth-First Search)** — explores level by level using `std::queue`; guarantees the shortest path on unweighted grids.
  - **DFS (Depth-First Search)** — explores deeply using an iterative `std::stack`; demonstrates why DFS does not guarantee optimality.
  - **Dijkstra's Algorithm** — expands lowest-cost nodes via a min-heap `std::priority_queue`; optimal for non-negative edge weights.
  - **A\* (A-Star Search)** — guides exploration with an admissible **Manhattan distance** heuristic (`f(n) = g(n) + h(n)`) and tie-breaking on `h(n)` to minimize visited nodes while preserving optimality.
- **Interactive Grid Editor**:
  - Draw walls smoothly with continuous line interpolation (left-click & drag).
  - Erase walls with right-click & drag.
  - Drag the **Start** (green) and **End** (red) nodes anywhere on the grid (or use `Shift`/`Ctrl` + Click).
- **Real-Time Step-by-Step Visualization**:
  - Watch the **Frontier** (open set, cyan), **Visited** cells (closed set, indigo), and **Shortest Path** (gold) animate in real time.
  - 5 animation speeds: `Slow`, `Medium`, `Fast`, `Turbo`, and `Instant`, plus Pause/Resume.
- **Procedural Maze & Obstacle Generators**:
  - **Recursive Backtracker Maze** (with controlled loop braiding so optimal vs. non-optimal paths are clearly visible).
  - **Random Obstacle Field** (~28% obstacle density).
- **Live Performance Comparison Benchmark**:
  - Runs all 4 algorithms on the current grid (averaged over 10 runs via `std::chrono::steady_clock`) and displays visited nodes, path length, and average compute time side-by-side in the UI and console.
- **Automated Unit Test Suite (`CTest`)**:
  - 12 headless tests verifying shortest-path optimality, path contiguity, obstacle detours, unreachable targets, maze solvability, and benchmark consistency.

## Screenshots

### BFS Wave Expansion on Random Obstacles
![BFS on Random Obstacles](docs/screenshots/bfs_obstacles.png)

### DFS Deep Exploration vs. Optimal Path on the Same Maze
Notice how **DFS** finds a 234-step detour on the exact same maze where **BFS**, **Dijkstra**, and **A\*** find the optimal 68-step shortest path:
![DFS on Generated Maze](docs/screenshots/dfs_maze.png)

## Algorithm Comparison

| Algorithm | Data Structure | Time Complexity | Space Complexity | Shortest Path? | Heuristic |
|---|---|---|---|---|---|
| **BFS** | FIFO Queue (`std::queue`) | `O(V + E)` | `O(V)` | Yes (unweighted) | None |
| **DFS** | LIFO Stack (`std::stack`) | `O(V + E)` | `O(V)` | No | None |
| **Dijkstra** | Min-Heap (`std::priority_queue`) | `O((V + E) log V)` | `O(V)` | Yes (`w >= 0`) | None |
| **A\*** | Min-Heap (`f = g + h`) | `O((V + E) log V)` | `O(V)` | Yes (admissible `h`) | Manhattan Distance |

### Sample Benchmark Results (`25 x 41` Grid, Random Obstacles)

| Algorithm | Found | Visited Nodes | Path Length | Avg Time (10 runs) |
|---|---|---|---|---|
| **BFS** | Yes | 629 | 40 | ~114 us |
| **DFS** | Yes | 155 | 120 | ~28 us |
| **Dijkstra** | Yes | 629 | 40 | ~173 us |
| **A\*** | Yes | **142** | **40** | **~29 us** |

> On open obstacle fields, **A\*** finds the exact same 40-step optimal path while visiting **4.4x fewer cells** than BFS and Dijkstra.

## Controls & Shortcuts

| Input | Action |
|---|---|
| **Left Click + Drag** | Draw walls, or drag Start / End nodes |
| **Right Click + Drag** | Erase walls |
| **Shift / Ctrl + Left Click** | Move Start / End node directly |
| **`1` / `2` / `3` / `4`** | Select BFS / DFS / Dijkstra / A* |
| **`Space`** | Run / Pause / Resume visualization |
| **`M`** | Generate Recursive Backtracker Maze |
| **`N`** | Generate Random Obstacles |
| **`B`** | Run Performance Comparison across all 4 algorithms |
| **`+` / `-` or Left / Right** | Adjust visualization speed |
| **`R`** | Reset search visualization (keep walls) |
| **`C`** | Clear entire grid |
| **`Esc`** | Exit application |

## Build & Run

Dependencies (**SFML 2.6.2**) are fetched automatically via CMake `FetchContent` — no manual library installation required.

### Prerequisites
- C++17 compatible compiler (MSVC 2022, GCC 9+, or Clang 10+)
- CMake 3.16+
- Git

### Windows (Visual Studio 2022)
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
.\build\Release\pathfinding_visualizer.exe
```

### Linux / macOS
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/pathfinding_visualizer
```

### Running Unit Tests
```powershell
ctest --test-dir build -C Release --output-on-failure
```

### Regenerating Demo Screenshots
```powershell
.\build\Release\pathfinding_visualizer.exe --capture-demo docs/screenshots
```

## Project Architecture

The core pathfinding engine (`pathfinding_core`) is cleanly decoupled from the SFML rendering layer (`pathfinding_visualizer`), allowing algorithms, mazes, and benchmarks to be unit-tested completely headless:

```text
.
├── CMakeLists.txt
├── include/
│   ├── Grid.hpp            # 2D grid model, bounds, neighbors, cell states
│   ├── Pathfinder.hpp      # BFS, DFS, Dijkstra, A* implementations & step traces
│   ├── MazeGenerator.hpp   # Recursive Backtracker maze & random obstacle generator
│   ├── Benchmark.hpp       # Multi-run timing & formatted comparison table
│   └── Visualizer.hpp      # SFML UI, input handling, animation loop, offscreen capture
├── src/
│   ├── Grid.cpp
│   ├── Pathfinder.cpp
│   ├── MazeGenerator.cpp
│   ├── Benchmark.cpp
│   ├── Visualizer.cpp
│   └── main.cpp
├── tests/
│   └── test_pathfinding.cpp # 12 automated CTest unit tests
└── docs/
    └── screenshots/         # Rendered demo screenshots
```
