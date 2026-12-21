#pragma once

#include "Grid.hpp"

#include <SFML/Graphics.hpp>
#include <optional>

namespace pathfinding {

enum class DragMode {
    None,
    DrawWall,
    EraseWall,
    MoveStart,
    MoveEnd
};

class Visualizer {
public:
    Visualizer(int rows = 25, int cols = 41);

    void run();

private:
    void loadFont();
    void handleEvents();
    void handleMousePress(sf::Mouse::Button button, int x, int y);
    void handleMouseMove(int x, int y);
    void handleMouseRelease();
    void applyBrushLine(const GridPos& from, const GridPos& to, bool drawWall);

    void render();
    void drawGrid(sf::RenderTarget& target) const;
    void drawSidebar(sf::RenderTarget& target) const;

    std::optional<GridPos> screenToGrid(int x, int y) const;
    static sf::Color cellColor(CellState state);

    static constexpr unsigned int kWindowWidth = 1280;
    static constexpr unsigned int kWindowHeight = 760;
    static constexpr float kSidebarWidth = 340.0f;
    static constexpr float kGridPadding = 20.0f;

    Grid grid_;
    sf::RenderWindow window_;
    sf::Font font_;
    bool fontLoaded_ = false;

    float cellSize_ = 20.0f;
    float gridOriginX_ = 20.0f;
    float gridOriginY_ = 20.0f;

    DragMode dragMode_ = DragMode::None;
    std::optional<GridPos> lastPaintCell_;
    std::optional<GridPos> hoveredCell_;
};

} // namespace pathfinding
