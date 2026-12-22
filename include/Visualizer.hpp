#pragma once

#include "Benchmark.hpp"
#include "Grid.hpp"
#include "Pathfinder.hpp"

#include <SFML/Graphics.hpp>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace pathfinding {

enum class DragMode {
    None,
    DrawWall,
    EraseWall,
    MoveStart,
    MoveEnd
};

enum class AnimPhase {
    Idle,
    Searching,
    DrawingPath,
    Finished
};

struct UiButton {
    sf::FloatRect bounds;
    std::string label;
    std::function<void()> onClick;
    bool active = false;
    sf::Color accentColor = sf::Color(59, 130, 246);
};

class Visualizer {
public:
    Visualizer(int rows = 25, int cols = 41, bool headless = false);

    void run();
    bool saveFrameToPng(const std::string& outputPath) const;

    Grid& grid() noexcept { return grid_; }
    void selectAlgorithm(AlgorithmType type);
    void runInstantSearch();
    void runBenchmarkComparison();
    void generateMaze(std::optional<unsigned int> seed = std::nullopt);
    void generateRandomWalls(std::optional<unsigned int> seed = std::nullopt);

private:
    void loadFont();
    void buildButtons();
    void updateButtonStates();

    void startSearch();
    void togglePause();
    void resetSearch();
    void clearGrid();
    void changeSpeed(int delta);

    void handleEvents();
    void handleMousePress(sf::Mouse::Button button, int x, int y);
    void handleMouseMove(int x, int y);
    void handleMouseRelease();
    void applyBrushLine(const GridPos& from, const GridPos& to, bool drawWall);

    void updateAnimation(float dtSeconds);
    void render();
    void renderScene(sf::RenderTarget& target) const;
    void drawGrid(sf::RenderTarget& target) const;
    void drawSidebar(sf::RenderTarget& target) const;
    void drawButtons(sf::RenderTarget& target) const;

    std::optional<GridPos> screenToGrid(int x, int y) const;
    static sf::Color cellColor(CellState state);
    static std::string formatDuration(double micros);

    static constexpr unsigned int kWindowWidth = 1280;
    static constexpr unsigned int kWindowHeight = 760;
    static constexpr float kSidebarWidth = 360.0f;
    static constexpr float kGridPadding = 20.0f;

    Grid grid_;
    sf::RenderWindow window_;
    sf::Font font_;
    bool fontLoaded_ = false;
    bool headless_ = false;

    float cellSize_ = 20.0f;
    float gridOriginX_ = 20.0f;
    float gridOriginY_ = 20.0f;

    DragMode dragMode_ = DragMode::None;
    std::optional<GridPos> lastPaintCell_;
    std::optional<GridPos> hoveredCell_;
    sf::Vector2f mousePos_{0.0f, 0.0f};

    AlgorithmType selectedAlgorithm_ = AlgorithmType::AStar;
    SearchResult currentResult_;
    AnimPhase animPhase_ = AnimPhase::Idle;
    bool paused_ = false;
    std::size_t stepIndex_ = 0;
    std::size_t pathIndex_ = 0;
    float stepAccumulator_ = 0.0f;
    int speedLevel_ = 2; // 0: Slow, 1: Medium, 2: Fast, 3: Turbo, 4: Instant

    std::vector<BenchmarkEntry> benchmarkResults_;
    std::vector<UiButton> buttons_;
};

} // namespace pathfinding
