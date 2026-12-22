#include "Pathfinder.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <limits>
#include <queue>
#include <stack>
#include <unordered_map>
#include <unordered_set>

namespace pathfinding {

namespace {

std::vector<GridPos> reconstructPath(
    const std::unordered_map<GridPos, GridPos, GridPosHash>& cameFrom,
    const GridPos& start,
    const GridPos& end) {
    std::vector<GridPos> path;
    GridPos current = end;
    path.push_back(current);

    while (current != start) {
        const auto it = cameFrom.find(current);
        if (it == cameFrom.end()) {
            return {};
        }
        current = it->second;
        path.push_back(current);
    }

    std::reverse(path.begin(), path.end());
    return path;
}

} // namespace

SearchResult Pathfinder::run(const Grid& grid, AlgorithmType type) {
    switch (type) {
        case AlgorithmType::BFS:
            return runBFS(grid);
        case AlgorithmType::DFS:
            return runDFS(grid);
        case AlgorithmType::Dijkstra:
            return runDijkstra(grid);
        case AlgorithmType::AStar:
            return runAStar(grid);
    }
    return runBFS(grid);
}

SearchResult Pathfinder::runBFS(const Grid& grid) {
    using Clock = std::chrono::steady_clock;
    const auto startTime = Clock::now();

    SearchResult result;
    result.algorithm = AlgorithmType::BFS;

    const GridPos start = grid.start();
    const GridPos end = grid.end();

    if (start == end) {
        result.found = true;
        result.path = {start};
        result.visitedCount = 1;
        result.pathLength = 0;
        result.elapsedMicros = std::chrono::duration<double, std::micro>(Clock::now() - startTime).count();
        return result;
    }

    std::queue<GridPos> openQueue;
    std::unordered_set<GridPos, GridPosHash> discovered;
    std::unordered_map<GridPos, GridPos, GridPosHash> cameFrom;

    openQueue.push(start);
    discovered.insert(start);

    while (!openQueue.empty()) {
        const GridPos current = openQueue.front();
        openQueue.pop();

        ++result.visitedCount;
        if (current != start && current != end) {
            result.steps.push_back({current, CellState::Visited});
        }

        if (current == end) {
            result.found = true;
            result.path = reconstructPath(cameFrom, start, end);
            result.pathLength = result.path.empty() ? 0 : result.path.size() - 1;
            break;
        }

        for (const GridPos& neighbor : grid.neighbors(current)) {
            if (discovered.find(neighbor) == discovered.end()) {
                discovered.insert(neighbor);
                cameFrom[neighbor] = current;
                openQueue.push(neighbor);
                if (neighbor != end) {
                    result.steps.push_back({neighbor, CellState::Frontier});
                }
            }
        }
    }

    result.elapsedMicros = std::chrono::duration<double, std::micro>(Clock::now() - startTime).count();
    return result;
}

SearchResult Pathfinder::runDFS(const Grid& grid) {
    using Clock = std::chrono::steady_clock;
    const auto startTime = Clock::now();

    SearchResult result;
    result.algorithm = AlgorithmType::DFS;

    const GridPos start = grid.start();
    const GridPos end = grid.end();

    if (start == end) {
        result.found = true;
        result.path = {start};
        result.visitedCount = 1;
        result.pathLength = 0;
        result.elapsedMicros = std::chrono::duration<double, std::micro>(Clock::now() - startTime).count();
        return result;
    }

    struct StackEntry {
        GridPos node;
        GridPos parent;
        bool hasParent = false;
    };

    std::stack<StackEntry> openStack;
    std::unordered_set<GridPos, GridPosHash> visited;
    std::unordered_map<GridPos, GridPos, GridPosHash> cameFrom;

    openStack.push({start, start, false});

    while (!openStack.empty()) {
        const StackEntry entry = openStack.top();
        openStack.pop();

        if (!visited.insert(entry.node).second) {
            continue;
        }

        if (entry.hasParent) {
            cameFrom[entry.node] = entry.parent;
        }

        ++result.visitedCount;
        if (entry.node != start && entry.node != end) {
            result.steps.push_back({entry.node, CellState::Visited});
        }

        if (entry.node == end) {
            result.found = true;
            result.path = reconstructPath(cameFrom, start, end);
            result.pathLength = result.path.empty() ? 0 : result.path.size() - 1;
            break;
        }

        auto nextNodes = grid.neighbors(entry.node);
        std::reverse(nextNodes.begin(), nextNodes.end());
        for (const GridPos& neighbor : nextNodes) {
            if (visited.find(neighbor) == visited.end()) {
                openStack.push({neighbor, entry.node, true});
                if (neighbor != end) {
                    result.steps.push_back({neighbor, CellState::Frontier});
                }
            }
        }
    }

    result.elapsedMicros = std::chrono::duration<double, std::micro>(Clock::now() - startTime).count();
    return result;
}

SearchResult Pathfinder::runDijkstra(const Grid& grid) {
    using Clock = std::chrono::steady_clock;
    const auto startTime = Clock::now();

    SearchResult result;
    result.algorithm = AlgorithmType::Dijkstra;

    const GridPos start = grid.start();
    const GridPos end = grid.end();

    if (start == end) {
        result.found = true;
        result.path = {start};
        result.visitedCount = 1;
        result.pathLength = 0;
        result.elapsedMicros = std::chrono::duration<double, std::micro>(Clock::now() - startTime).count();
        return result;
    }

    struct QueueNode {
        int dist;
        GridPos pos;

        bool operator>(const QueueNode& other) const noexcept {
            if (dist != other.dist) {
                return dist > other.dist;
            }
            return other.pos < pos;
        }
    };

    std::priority_queue<QueueNode, std::vector<QueueNode>, std::greater<QueueNode>> minHeap;
    std::unordered_map<GridPos, int, GridPosHash> bestDist;
    std::unordered_map<GridPos, GridPos, GridPosHash> cameFrom;

    bestDist[start] = 0;
    minHeap.push({0, start});

    while (!minHeap.empty()) {
        const QueueNode current = minHeap.top();
        minHeap.pop();

        const auto distIt = bestDist.find(current.pos);
        if (distIt != bestDist.end() && current.dist > distIt->second) {
            continue;
        }

        ++result.visitedCount;
        if (current.pos != start && current.pos != end) {
            result.steps.push_back({current.pos, CellState::Visited});
        }

        if (current.pos == end) {
            result.found = true;
            result.path = reconstructPath(cameFrom, start, end);
            result.pathLength = result.path.empty() ? 0 : result.path.size() - 1;
            break;
        }

        for (const GridPos& neighbor : grid.neighbors(current.pos)) {
            const int tentativeDist = current.dist + 1;
            const auto neighborIt = bestDist.find(neighbor);
            if (neighborIt == bestDist.end() || tentativeDist < neighborIt->second) {
                bestDist[neighbor] = tentativeDist;
                cameFrom[neighbor] = current.pos;
                minHeap.push({tentativeDist, neighbor});
                if (neighbor != end) {
                    result.steps.push_back({neighbor, CellState::Frontier});
                }
            }
        }
    }

    result.elapsedMicros = std::chrono::duration<double, std::micro>(Clock::now() - startTime).count();
    return result;
}

int Pathfinder::manhattanDistance(const GridPos& a, const GridPos& b) noexcept {
    return std::abs(a.row - b.row) + std::abs(a.col - b.col);
}

SearchResult Pathfinder::runAStar(const Grid& grid) {
    using Clock = std::chrono::steady_clock;
    const auto startTime = Clock::now();

    SearchResult result;
    result.algorithm = AlgorithmType::AStar;

    const GridPos start = grid.start();
    const GridPos end = grid.end();

    if (start == end) {
        result.found = true;
        result.path = {start};
        result.visitedCount = 1;
        result.pathLength = 0;
        result.elapsedMicros = std::chrono::duration<double, std::micro>(Clock::now() - startTime).count();
        return result;
    }

    struct QueueNode {
        int fScore;
        int hScore;
        int gScore;
        GridPos pos;

        bool operator>(const QueueNode& other) const noexcept {
            if (fScore != other.fScore) {
                return fScore > other.fScore;
            }
            if (hScore != other.hScore) {
                return hScore > other.hScore;
            }
            return other.pos < pos;
        }
    };

    std::priority_queue<QueueNode, std::vector<QueueNode>, std::greater<QueueNode>> openHeap;
    std::unordered_map<GridPos, int, GridPosHash> gScore;
    std::unordered_map<GridPos, GridPos, GridPosHash> cameFrom;

    const int startH = manhattanDistance(start, end);
    gScore[start] = 0;
    openHeap.push({startH, startH, 0, start});

    while (!openHeap.empty()) {
        const QueueNode current = openHeap.top();
        openHeap.pop();

        const auto gIt = gScore.find(current.pos);
        if (gIt != gScore.end() && current.gScore > gIt->second) {
            continue;
        }

        ++result.visitedCount;
        if (current.pos != start && current.pos != end) {
            result.steps.push_back({current.pos, CellState::Visited});
        }

        if (current.pos == end) {
            result.found = true;
            result.path = reconstructPath(cameFrom, start, end);
            result.pathLength = result.path.empty() ? 0 : result.path.size() - 1;
            break;
        }

        for (const GridPos& neighbor : grid.neighbors(current.pos)) {
            const int tentativeG = current.gScore + 1;
            const auto neighborIt = gScore.find(neighbor);
            if (neighborIt == gScore.end() || tentativeG < neighborIt->second) {
                gScore[neighbor] = tentativeG;
                cameFrom[neighbor] = current.pos;
                const int h = manhattanDistance(neighbor, end);
                openHeap.push({tentativeG + h, h, tentativeG, neighbor});
                if (neighbor != end) {
                    result.steps.push_back({neighbor, CellState::Frontier});
                }
            }
        }
    }

    result.elapsedMicros = std::chrono::duration<double, std::micro>(Clock::now() - startTime).count();
    return result;
}

std::string Pathfinder::algorithmName(AlgorithmType type) {
    switch (type) {
        case AlgorithmType::BFS:      return "BFS (Breadth-First Search)";
        case AlgorithmType::DFS:      return "DFS (Depth-First Search)";
        case AlgorithmType::Dijkstra: return "Dijkstra's Algorithm";
        case AlgorithmType::AStar:    return "A* (A-Star Search)";
    }
    return "Unknown";
}

std::string Pathfinder::shortName(AlgorithmType type) {
    switch (type) {
        case AlgorithmType::BFS:      return "BFS";
        case AlgorithmType::DFS:      return "DFS";
        case AlgorithmType::Dijkstra: return "Dijkstra";
        case AlgorithmType::AStar:    return "A*";
    }
    return "?";
}

} // namespace pathfinding
