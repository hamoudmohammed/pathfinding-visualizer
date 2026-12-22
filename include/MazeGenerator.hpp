#pragma once

#include "Grid.hpp"

#include <optional>

namespace pathfinding {

class MazeGenerator {
public:
    static void generateRecursiveBacktracker(
        Grid& grid,
        double braidRatio = 0.10,
        std::optional<unsigned int> seed = std::nullopt
    );

    static void generateRandomObstacles(
        Grid& grid,
        double density = 0.28,
        std::optional<unsigned int> seed = std::nullopt
    );
};

} // namespace pathfinding
