#include "Visualizer.hpp"
#include "MazeGenerator.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

namespace pathfinding {

namespace {

constexpr std::array<const char*, 5> kSpeedLabels = {
    "Slow", "Medium", "Fast", "Turbo", "Instant"
};

constexpr std::array<float, 5> kStepsPerSecond = {
    25.0f, 110.0f, 320.0f, 950.0f, 100000.0f
};

} // namespace

Visualizer::Visualizer(int rows, int cols, bool headless)
    : grid_(rows, cols),
      headless_(headless) {
    if (!headless_) {
        window_.create(
            sf::VideoMode(kWindowWidth, kWindowHeight),
            "Pathfinding Visualizer - C++17 & SFML",
            sf::Style::Titlebar | sf::Style::Close
        );
        window_.setFramerateLimit(60);
    }
    loadFont();

    const float canvasWidth = static_cast<float>(kWindowWidth) - kSidebarWidth - 2.0f * kGridPadding;
    const float canvasHeight = static_cast<float>(kWindowHeight) - 2.0f * kGridPadding;
    cellSize_ = std::floor(std::min(
        canvasWidth / static_cast<float>(grid_.cols()),
        canvasHeight / static_cast<float>(grid_.rows())
    ));

    const float totalGridW = cellSize_ * static_cast<float>(grid_.cols());
    const float totalGridH = cellSize_ * static_cast<float>(grid_.rows());
    gridOriginX_ = kGridPadding + (canvasWidth - totalGridW) * 0.5f;
    gridOriginY_ = kGridPadding + (canvasHeight - totalGridH) * 0.5f;

    buildButtons();
    updateButtonStates();
}

void Visualizer::loadFont() {
    static constexpr std::array<const char*, 6> kCandidateFonts = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/consola.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf"
    };

    for (const char* path : kCandidateFonts) {
        if (font_.loadFromFile(path)) {
            fontLoaded_ = true;
            return;
        }
    }
}

void Visualizer::buildButtons() {
    buttons_.clear();
    const float panelX = static_cast<float>(kWindowWidth) - kSidebarWidth;
    const float margin = 20.0f;
    const float innerW = kSidebarWidth - 2.0f * margin;
    const float gap = 6.0f;
    const float halfW = (innerW - gap) * 0.5f;

    // Algorithm buttons (2x2)
    float y = 66.0f;
    const float btnH = 30.0f;
    buttons_.push_back({{panelX + margin, y, halfW, btnH}, "1. BFS", [this]() { selectAlgorithm(AlgorithmType::BFS); }, false, sf::Color(59, 130, 246)});
    buttons_.push_back({{panelX + margin + halfW + gap, y, halfW, btnH}, "2. DFS", [this]() { selectAlgorithm(AlgorithmType::DFS); }, false, sf::Color(59, 130, 246)});
    y += btnH + gap;
    buttons_.push_back({{panelX + margin, y, halfW, btnH}, "3. Dijkstra", [this]() { selectAlgorithm(AlgorithmType::Dijkstra); }, false, sf::Color(59, 130, 246)});
    buttons_.push_back({{panelX + margin + halfW + gap, y, halfW, btnH}, "4. A* Search", [this]() { selectAlgorithm(AlgorithmType::AStar); }, false, sf::Color(59, 130, 246)});

    // Run button
    y += btnH + 10.0f;
    buttons_.push_back({{panelX + margin, y, innerW, 34.0f}, "Run Visualization (Space)", [this]() {
        if (animPhase_ == AnimPhase::Searching || animPhase_ == AnimPhase::DrawingPath) {
            togglePause();
        } else {
            startSearch();
        }
    }, false, sf::Color(34, 197, 94)});

    // Reset & Clear
    y += 34.0f + gap;
    buttons_.push_back({{panelX + margin, y, halfW, 30.0f}, "Reset Search (R)", [this]() { resetSearch(); }, false, sf::Color(71, 85, 105)});
    buttons_.push_back({{panelX + margin + halfW + gap, y, halfW, 30.0f}, "Clear Grid (C)", [this]() { clearGrid(); }, false, sf::Color(71, 85, 105)});

    // Maze & Obstacles
    y += 30.0f + gap;
    buttons_.push_back({{panelX + margin, y, halfW, 30.0f}, "Gen Maze (M)", [this]() { generateMaze(); }, false, sf::Color(139, 92, 246)});
    buttons_.push_back({{panelX + margin + halfW + gap, y, halfW, 30.0f}, "Obstacles (N)", [this]() { generateRandomWalls(); }, false, sf::Color(139, 92, 246)});

    // Compare All Algorithms
    y += 30.0f + gap;
    buttons_.push_back({{panelX + margin, y, innerW, 32.0f}, "Compare All Algorithms (B)", [this]() { runBenchmarkComparison(); }, false, sf::Color(14, 165, 233)});

    // Speed buttons
    y += 32.0f + 8.0f;
    buttons_.push_back({{panelX + margin, y, 48.0f, 28.0f}, " - ", [this]() { changeSpeed(-1); }, false, sf::Color(71, 85, 105)});
    buttons_.push_back({{panelX + margin + innerW - 48.0f, y, 48.0f, 28.0f}, " + ", [this]() { changeSpeed(1); }, false, sf::Color(71, 85, 105)});
}

void Visualizer::updateButtonStates() {
    if (buttons_.size() < 5) {
        return;
    }
    buttons_[0].active = (selectedAlgorithm_ == AlgorithmType::BFS);
    buttons_[1].active = (selectedAlgorithm_ == AlgorithmType::DFS);
    buttons_[2].active = (selectedAlgorithm_ == AlgorithmType::Dijkstra);
    buttons_[3].active = (selectedAlgorithm_ == AlgorithmType::AStar);

    if (animPhase_ == AnimPhase::Searching || animPhase_ == AnimPhase::DrawingPath) {
        buttons_[4].label = paused_ ? "Resume (Space)" : "Pause (Space)";
        buttons_[4].accentColor = paused_ ? sf::Color(34, 197, 94) : sf::Color(245, 158, 11);
    } else {
        buttons_[4].label = "Run Visualization (Space)";
        buttons_[4].accentColor = sf::Color(34, 197, 94);
    }
}

void Visualizer::startSearch() {
    grid_.clearSearch();
    currentResult_ = Pathfinder::run(grid_, selectedAlgorithm_);
    stepIndex_ = 0;
    pathIndex_ = 0;
    stepAccumulator_ = 0.0f;
    paused_ = false;

    if (speedLevel_ == 4) {
        runInstantSearch();
        return;
    }

    animPhase_ = currentResult_.steps.empty()
        ? (currentResult_.found ? AnimPhase::DrawingPath : AnimPhase::Finished)
        : AnimPhase::Searching;
    updateButtonStates();
}

void Visualizer::runInstantSearch() {
    grid_.clearSearch();
    currentResult_ = Pathfinder::run(grid_, selectedAlgorithm_);
    for (const auto& step : currentResult_.steps) {
        if (step.pos != grid_.start() && step.pos != grid_.end()) {
            grid_.set(step.pos, step.state);
        }
    }
    for (const auto& pos : currentResult_.path) {
        if (pos != grid_.start() && pos != grid_.end()) {
            grid_.set(pos, CellState::Path);
        }
    }
    stepIndex_ = currentResult_.steps.size();
    pathIndex_ = currentResult_.path.size();
    paused_ = false;
    animPhase_ = AnimPhase::Finished;
    updateButtonStates();
}

void Visualizer::runBenchmarkComparison() {
    grid_.clearSearch();
    benchmarkResults_ = Benchmark::compareAll(grid_, 10);
    std::cout << "\n=== Pathfinding Performance Comparison ===\n"
              << Benchmark::formatTable(benchmarkResults_) << std::flush;
    runInstantSearch();
}

void Visualizer::togglePause() {
    if (animPhase_ == AnimPhase::Searching || animPhase_ == AnimPhase::DrawingPath) {
        paused_ = !paused_;
        updateButtonStates();
    }
}

void Visualizer::resetSearch() {
    grid_.clearSearch();
    animPhase_ = AnimPhase::Idle;
    paused_ = false;
    stepIndex_ = 0;
    pathIndex_ = 0;
    stepAccumulator_ = 0.0f;
    updateButtonStates();
}

void Visualizer::clearGrid() {
    grid_.clearAll();
    benchmarkResults_.clear();
    animPhase_ = AnimPhase::Idle;
    paused_ = false;
    stepIndex_ = 0;
    pathIndex_ = 0;
    stepAccumulator_ = 0.0f;
    updateButtonStates();
}

void Visualizer::generateMaze(std::optional<unsigned int> seed) {
    resetSearch();
    benchmarkResults_.clear();
    MazeGenerator::generateRecursiveBacktracker(grid_, 0.10, seed);
}

void Visualizer::generateRandomWalls(std::optional<unsigned int> seed) {
    resetSearch();
    benchmarkResults_.clear();
    MazeGenerator::generateRandomObstacles(grid_, 0.28, seed);
}

void Visualizer::selectAlgorithm(AlgorithmType type) {
    selectedAlgorithm_ = type;
    if (animPhase_ != AnimPhase::Idle) {
        resetSearch();
    } else {
        updateButtonStates();
    }
}

void Visualizer::changeSpeed(int delta) {
    speedLevel_ = std::clamp(speedLevel_ + delta, 0, static_cast<int>(kSpeedLabels.size()) - 1);
}

void Visualizer::run() {
    if (headless_) {
        return;
    }

    sf::Clock frameClock;
    while (window_.isOpen()) {
        const float dt = frameClock.restart().asSeconds();
        handleEvents();
        updateAnimation(dt);
        render();
    }
}

bool Visualizer::saveFrameToPng(const std::string& outputPath) const {
    sf::RenderTexture texture;
    if (!texture.create(kWindowWidth, kWindowHeight)) {
        return false;
    }
    renderScene(texture);
    texture.display();
    return texture.getTexture().copyToImage().saveToFile(outputPath);
}

void Visualizer::handleEvents() {
    sf::Event event{};
    while (window_.pollEvent(event)) {
        switch (event.type) {
            case sf::Event::Closed:
                window_.close();
                break;

            case sf::Event::KeyPressed:
                switch (event.key.code) {
                    case sf::Keyboard::Escape: window_.close(); break;
                    case sf::Keyboard::Num1:   selectAlgorithm(AlgorithmType::BFS); break;
                    case sf::Keyboard::Num2:   selectAlgorithm(AlgorithmType::DFS); break;
                    case sf::Keyboard::Num3:   selectAlgorithm(AlgorithmType::Dijkstra); break;
                    case sf::Keyboard::Num4:   selectAlgorithm(AlgorithmType::AStar); break;
                    case sf::Keyboard::Space:
                        if (animPhase_ == AnimPhase::Searching || animPhase_ == AnimPhase::DrawingPath) {
                            togglePause();
                        } else {
                            startSearch();
                        }
                        break;
                    case sf::Keyboard::R: resetSearch(); break;
                    case sf::Keyboard::C: clearGrid(); break;
                    case sf::Keyboard::M: generateMaze(); break;
                    case sf::Keyboard::N: generateRandomWalls(); break;
                    case sf::Keyboard::B: runBenchmarkComparison(); break;
                    case sf::Keyboard::Add:
                    case sf::Keyboard::Equal:
                    case sf::Keyboard::Right:
                        changeSpeed(1);
                        break;
                    case sf::Keyboard::Subtract:
                    case sf::Keyboard::Hyphen:
                    case sf::Keyboard::Left:
                        changeSpeed(-1);
                        break;
                    default:
                        break;
                }
                break;

            case sf::Event::MouseButtonPressed:
                handleMousePress(event.mouseButton.button, event.mouseButton.x, event.mouseButton.y);
                break;

            case sf::Event::MouseMoved:
                handleMouseMove(event.mouseMove.x, event.mouseMove.y);
                break;

            case sf::Event::MouseButtonReleased:
                handleMouseRelease();
                break;

            default:
                break;
        }
    }
}

void Visualizer::handleMousePress(sf::Mouse::Button button, int x, int y) {
    mousePos_ = {static_cast<float>(x), static_cast<float>(y)};

    if (button == sf::Mouse::Left) {
        for (const auto& btn : buttons_) {
            if (btn.bounds.contains(mousePos_)) {
                if (btn.onClick) {
                    btn.onClick();
                }
                return;
            }
        }
    }

    const auto cell = screenToGrid(x, y);
    if (!cell.has_value()) {
        return;
    }

    if (animPhase_ != AnimPhase::Idle) {
        resetSearch();
    }
    benchmarkResults_.clear();

    if (button == sf::Mouse::Left) {
        if (*cell == grid_.start()) {
            dragMode_ = DragMode::MoveStart;
        } else if (*cell == grid_.end()) {
            dragMode_ = DragMode::MoveEnd;
        } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) ||
                   sf::Keyboard::isKeyPressed(sf::Keyboard::RShift)) {
            grid_.setStart(*cell);
            dragMode_ = DragMode::MoveStart;
        } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::LControl) ||
                   sf::Keyboard::isKeyPressed(sf::Keyboard::RControl)) {
            grid_.setEnd(*cell);
            dragMode_ = DragMode::MoveEnd;
        } else {
            dragMode_ = DragMode::DrawWall;
            grid_.setWall(*cell, true);
            lastPaintCell_ = *cell;
        }
    } else if (button == sf::Mouse::Right) {
        dragMode_ = DragMode::EraseWall;
        grid_.setWall(*cell, false);
        lastPaintCell_ = *cell;
    }
}

void Visualizer::handleMouseMove(int x, int y) {
    mousePos_ = {static_cast<float>(x), static_cast<float>(y)};
    hoveredCell_ = screenToGrid(x, y);

    if (dragMode_ == DragMode::None || !hoveredCell_.has_value()) {
        return;
    }

    const GridPos current = *hoveredCell_;
    switch (dragMode_) {
        case DragMode::DrawWall:
            if (lastPaintCell_.has_value()) {
                applyBrushLine(*lastPaintCell_, current, true);
            } else {
                grid_.setWall(current, true);
            }
            lastPaintCell_ = current;
            break;

        case DragMode::EraseWall:
            if (lastPaintCell_.has_value()) {
                applyBrushLine(*lastPaintCell_, current, false);
            } else {
                grid_.setWall(current, false);
            }
            lastPaintCell_ = current;
            break;

        case DragMode::MoveStart:
            if (grid_.get(current) != CellState::Wall) {
                grid_.setStart(current);
            }
            break;

        case DragMode::MoveEnd:
            if (grid_.get(current) != CellState::Wall) {
                grid_.setEnd(current);
            }
            break;

        case DragMode::None:
            break;
    }
}

void Visualizer::handleMouseRelease() {
    dragMode_ = DragMode::None;
    lastPaintCell_.reset();
}

void Visualizer::applyBrushLine(const GridPos& from, const GridPos& to, bool drawWall) {
    int r0 = from.row;
    int c0 = from.col;
    const int r1 = to.row;
    const int c1 = to.col;

    const int dr = std::abs(r1 - r0);
    const int dc = std::abs(c1 - c0);
    const int sr = (r0 < r1) ? 1 : -1;
    const int sc = (c0 < c1) ? 1 : -1;
    int err = dc - dr;

    while (true) {
        grid_.setWall({r0, c0}, drawWall);
        if (r0 == r1 && c0 == c1) {
            break;
        }
        const int e2 = 2 * err;
        if (e2 > -dr) {
            err -= dr;
            c0 += sc;
        }
        if (e2 < dc) {
            err += dc;
            r0 += sr;
        }
    }
}

void Visualizer::updateAnimation(float dtSeconds) {
    if (paused_ || animPhase_ == AnimPhase::Idle || animPhase_ == AnimPhase::Finished) {
        return;
    }

    const float rate = kStepsPerSecond[static_cast<std::size_t>(speedLevel_)];
    stepAccumulator_ += dtSeconds * rate;
    const int stepsToProcess = static_cast<int>(stepAccumulator_);
    if (stepsToProcess <= 0) {
        return;
    }
    stepAccumulator_ -= static_cast<float>(stepsToProcess);

    for (int i = 0; i < stepsToProcess; ++i) {
        if (animPhase_ == AnimPhase::Searching) {
            if (stepIndex_ < currentResult_.steps.size()) {
                const auto& step = currentResult_.steps[stepIndex_++];
                if (step.pos != grid_.start() && step.pos != grid_.end()) {
                    grid_.set(step.pos, step.state);
                }
            } else {
                animPhase_ = currentResult_.found ? AnimPhase::DrawingPath : AnimPhase::Finished;
                if (animPhase_ == AnimPhase::Finished) {
                    updateButtonStates();
                    break;
                }
            }
        } else if (animPhase_ == AnimPhase::DrawingPath) {
            if (pathIndex_ < currentResult_.path.size()) {
                const GridPos pos = currentResult_.path[pathIndex_++];
                if (pos != grid_.start() && pos != grid_.end()) {
                    grid_.set(pos, CellState::Path);
                }
            } else {
                animPhase_ = AnimPhase::Finished;
                updateButtonStates();
                break;
            }
        }
    }
}

void Visualizer::render() {
    renderScene(window_);
    window_.display();
}

void Visualizer::renderScene(sf::RenderTarget& target) const {
    target.clear(sf::Color(15, 20, 32));
    drawGrid(target);
    drawSidebar(target);
}

void Visualizer::drawGrid(sf::RenderTarget& target) const {
    const float totalW = cellSize_ * static_cast<float>(grid_.cols());
    const float totalH = cellSize_ * static_cast<float>(grid_.rows());

    sf::RectangleShape frame({totalW + 8.0f, totalH + 8.0f});
    frame.setPosition(gridOriginX_ - 4.0f, gridOriginY_ - 4.0f);
    frame.setFillColor(sf::Color(24, 31, 48));
    frame.setOutlineThickness(1.5f);
    frame.setOutlineColor(sf::Color(48, 60, 88));
    target.draw(frame);

    sf::RectangleShape cellShape({cellSize_ - 1.5f, cellSize_ - 1.5f});

    for (int r = 0; r < grid_.rows(); ++r) {
        for (int c = 0; c < grid_.cols(); ++c) {
            const CellState state = grid_.get(r, c);
            cellShape.setPosition(
                gridOriginX_ + static_cast<float>(c) * cellSize_ + 0.75f,
                gridOriginY_ + static_cast<float>(r) * cellSize_ + 0.75f
            );
            cellShape.setFillColor(cellColor(state));
            target.draw(cellShape);
        }
    }

    if (hoveredCell_.has_value()) {
        sf::RectangleShape highlight({cellSize_ - 1.5f, cellSize_ - 1.5f});
        highlight.setPosition(
            gridOriginX_ + static_cast<float>(hoveredCell_->col) * cellSize_ + 0.75f,
            gridOriginY_ + static_cast<float>(hoveredCell_->row) * cellSize_ + 0.75f
        );
        highlight.setFillColor(sf::Color(255, 255, 255, 28));
        highlight.setOutlineThickness(1.5f);
        highlight.setOutlineColor(sf::Color(226, 232, 240, 140));
        target.draw(highlight);
    }
}

void Visualizer::drawButtons(sf::RenderTarget& target) const {
    for (const auto& btn : buttons_) {
        const bool hovered = !headless_ && btn.bounds.contains(mousePos_);
        sf::RectangleShape rect({btn.bounds.width, btn.bounds.height});
        rect.setPosition(btn.bounds.left, btn.bounds.top);

        if (btn.active) {
            rect.setFillColor(btn.accentColor);
            rect.setOutlineThickness(1.5f);
            rect.setOutlineColor(sf::Color(191, 219, 254));
        } else if (hovered) {
            sf::Color c = btn.accentColor;
            c.a = 175;
            rect.setFillColor(c);
            rect.setOutlineThickness(1.0f);
            rect.setOutlineColor(sf::Color(148, 163, 184));
        } else {
            rect.setFillColor(sf::Color(35, 45, 68));
            rect.setOutlineThickness(1.0f);
            rect.setOutlineColor(sf::Color(58, 72, 102));
        }
        target.draw(rect);

        if (fontLoaded_) {
            sf::Text label(btn.label, font_, 12);
            label.setFillColor(sf::Color(241, 245, 249));
            if (btn.active) {
                label.setStyle(sf::Text::Bold);
            }
            const sf::FloatRect tb = label.getLocalBounds();
            label.setPosition(
                btn.bounds.left + (btn.bounds.width - tb.width) * 0.5f - tb.left,
                btn.bounds.top + (btn.bounds.height - tb.height) * 0.5f - tb.top
            );
            target.draw(label);
        }
    }
}

void Visualizer::drawSidebar(sf::RenderTarget& target) const {
    const float panelX = static_cast<float>(kWindowWidth) - kSidebarWidth;
    sf::RectangleShape panel({kSidebarWidth, static_cast<float>(kWindowHeight)});
    panel.setPosition(panelX, 0.0f);
    panel.setFillColor(sf::Color(22, 28, 43));
    target.draw(panel);

    sf::RectangleShape divider({1.5f, static_cast<float>(kWindowHeight)});
    divider.setPosition(panelX, 0.0f);
    divider.setFillColor(sf::Color(45, 56, 82));
    target.draw(divider);

    drawButtons(target);

    if (!fontLoaded_) {
        return;
    }

    sf::Text title("Pathfinding Visualizer", font_, 21);
    title.setFillColor(sf::Color(238, 242, 252));
    title.setStyle(sf::Text::Bold);
    title.setPosition(panelX + 20.0f, 14.0f);
    target.draw(title);

    sf::Text subtitle("Select Algorithm", font_, 12);
    subtitle.setFillColor(sf::Color(148, 163, 184));
    subtitle.setPosition(panelX + 20.0f, 44.0f);
    target.draw(subtitle);

    // Speed indicator
    const float speedY = 302.0f;
    sf::Text speedText(
        std::string("Speed: ") + kSpeedLabels[static_cast<std::size_t>(speedLevel_)],
        font_,
        12
    );
    speedText.setFillColor(sf::Color(226, 232, 240));
    speedText.setStyle(sf::Text::Bold);
    const sf::FloatRect sb = speedText.getLocalBounds();
    speedText.setPosition(panelX + (kSidebarWidth - sb.width) * 0.5f - sb.left, speedY);
    target.draw(speedText);

    // Current Run Metrics Card
    const float cardY = 334.0f;
    sf::RectangleShape statsCard({kSidebarWidth - 40.0f, 112.0f});
    statsCard.setPosition(panelX + 20.0f, cardY);
    statsCard.setFillColor(sf::Color(16, 21, 34));
    statsCard.setOutlineThickness(1.0f);
    statsCard.setOutlineColor(sf::Color(48, 60, 88));
    target.draw(statsCard);

    std::string statusText = "Ready (Space to Run)";
    sf::Color statusColor(148, 163, 184);
    if (animPhase_ == AnimPhase::Searching) {
        statusText = paused_ ? "Paused" : "Exploring...";
        statusColor = paused_ ? sf::Color(245, 158, 11) : sf::Color(56, 189, 248);
    } else if (animPhase_ == AnimPhase::DrawingPath) {
        statusText = paused_ ? "Paused" : "Drawing Path...";
        statusColor = sf::Color(250, 204, 21);
    } else if (animPhase_ == AnimPhase::Finished) {
        statusText = currentResult_.found ? "Path Found!" : "No Path Found";
        statusColor = currentResult_.found ? sf::Color(34, 197, 94) : sf::Color(239, 68, 68);
    }

    auto drawStatLine = [&](float y, const std::string& label, const std::string& value, sf::Color valColor) {
        sf::Text l(label, font_, 12);
        l.setFillColor(sf::Color(148, 163, 184));
        l.setPosition(panelX + 32.0f, y);
        target.draw(l);

        sf::Text v(value, font_, 12);
        v.setFillColor(valColor);
        v.setStyle(sf::Text::Bold);
        const sf::FloatRect vb = v.getLocalBounds();
        v.setPosition(panelX + kSidebarWidth - 32.0f - vb.width - vb.left, y);
        target.draw(v);
    };

    sf::Text statsHeader("Run Metrics - " + Pathfinder::shortName(selectedAlgorithm_), font_, 12);
    statsHeader.setFillColor(sf::Color(226, 232, 240));
    statsHeader.setStyle(sf::Text::Bold);
    statsHeader.setPosition(panelX + 32.0f, cardY + 8.0f);
    target.draw(statsHeader);

    const bool hasStats = (animPhase_ != AnimPhase::Idle);
    drawStatLine(cardY + 28.0f, "Status", statusText, statusColor);
    drawStatLine(cardY + 48.0f, "Visited Nodes", hasStats ? std::to_string(currentResult_.visitedCount) : "-", sf::Color(129, 140, 248));
    drawStatLine(cardY + 68.0f, "Path Length",
                 hasStats ? (currentResult_.found ? std::to_string(currentResult_.pathLength) + " steps" : "N/A") : "-",
                 sf::Color(250, 204, 21));
    drawStatLine(cardY + 88.0f, "Compute Time", hasStats ? formatDuration(currentResult_.elapsedMicros) : "-", sf::Color(56, 189, 248));

    // Performance Comparison Table Card
    const float cmpY = 456.0f;
    sf::RectangleShape cmpCard({kSidebarWidth - 40.0f, 138.0f});
    cmpCard.setPosition(panelX + 20.0f, cmpY);
    cmpCard.setFillColor(sf::Color(16, 21, 34));
    cmpCard.setOutlineThickness(1.0f);
    cmpCard.setOutlineColor(sf::Color(48, 60, 88));
    target.draw(cmpCard);

    sf::Text cmpHeader("Performance Comparison (avg 10 runs)", font_, 12);
    cmpHeader.setFillColor(sf::Color(226, 232, 240));
    cmpHeader.setStyle(sf::Text::Bold);
    cmpHeader.setPosition(panelX + 32.0f, cmpY + 8.0f);
    target.draw(cmpHeader);

    if (benchmarkResults_.empty()) {
        sf::Text hint("Press 'B' or click Compare All to benchmark\nBFS, DFS, Dijkstra, and A* on this grid.", font_, 11);
        hint.setFillColor(sf::Color(115, 130, 155));
        hint.setPosition(panelX + 32.0f, cmpY + 50.0f);
        target.draw(hint);
    } else {
        const float colAlgo = panelX + 32.0f;
        const float colVisited = panelX + 118.0f;
        const float colPath = panelX + 190.0f;
        const float colTime = panelX + 258.0f;

        auto drawCellText = [&](float x, float y, const std::string& txt, sf::Color col, bool bold = false) {
            sf::Text t(txt, font_, 11);
            t.setFillColor(col);
            if (bold) {
                t.setStyle(sf::Text::Bold);
            }
            t.setPosition(x, y);
            target.draw(t);
        };

        const sf::Color hdrColor(148, 163, 184);
        drawCellText(colAlgo, cmpY + 30.0f, "Algo", hdrColor, true);
        drawCellText(colVisited, cmpY + 30.0f, "Visited", hdrColor, true);
        drawCellText(colPath, cmpY + 30.0f, "Path", hdrColor, true);
        drawCellText(colTime, cmpY + 30.0f, "Time", hdrColor, true);

        std::size_t minVisited = std::numeric_limits<std::size_t>::max();
        for (const auto& entry : benchmarkResults_) {
            if (entry.found) {
                minVisited = std::min(minVisited, entry.visitedCount);
            }
        }

        float rowY = cmpY + 50.0f;
        for (const auto& entry : benchmarkResults_) {
            const bool isSelected = (entry.algorithm == selectedAlgorithm_);
            if (isSelected) {
                sf::RectangleShape rowBg({kSidebarWidth - 52.0f, 19.0f});
                rowBg.setPosition(panelX + 26.0f, rowY - 2.0f);
                rowBg.setFillColor(sf::Color(30, 48, 82));
                target.draw(rowBg);
            }

            const sf::Color baseCol = isSelected ? sf::Color(241, 245, 249) : sf::Color(203, 213, 225);
            const sf::Color visCol = (entry.found && entry.visitedCount == minVisited)
                ? sf::Color(34, 197, 94)
                : baseCol;

            drawCellText(colAlgo, rowY, entry.name, baseCol, isSelected);
            drawCellText(colVisited, rowY, std::to_string(entry.visitedCount), visCol, entry.found && entry.visitedCount == minVisited);
            drawCellText(colPath, rowY, entry.found ? std::to_string(entry.pathLength) : "N/A",
                         entry.found ? sf::Color(250, 204, 21) : sf::Color(239, 68, 68), false);
            drawCellText(colTime, rowY, formatDuration(entry.avgMicros), sf::Color(56, 189, 248), false);

            rowY += 21.0f;
        }
    }

    // Legend (3x2)
    const std::array<std::pair<const char*, CellState>, 6> legend = {{
        {"Start (drag)", CellState::Start},
        {"End (drag)", CellState::End},
        {"Wall", CellState::Wall},
        {"Frontier", CellState::Frontier},
        {"Visited", CellState::Visited},
        {"Path", CellState::Path}
    }};

    const float ly = 606.0f;
    for (std::size_t i = 0; i < legend.size(); ++i) {
        const float colOffset = (i % 2 == 0) ? 0.0f : 164.0f;
        const float rowY = ly + static_cast<float>(i / 2) * 22.0f;

        sf::RectangleShape swatch({13.0f, 13.0f});
        swatch.setPosition(panelX + 20.0f + colOffset, rowY + 1.0f);
        swatch.setFillColor(cellColor(legend[i].second));
        swatch.setOutlineThickness(1.0f);
        swatch.setOutlineColor(sf::Color(71, 85, 105));
        target.draw(swatch);

        sf::Text text(legend[i].first, font_, 11);
        text.setFillColor(sf::Color(203, 213, 225));
        text.setPosition(panelX + 40.0f + colOffset, rowY);
        target.draw(text);
    }

    // Shortcuts footer
    const std::array<const char*, 3> hints = {
        "Left Drag: Draw Walls / Drag Start & End  |  Right: Erase",
        "1-4: Algo | Space: Run/Pause | M/N: Maze | B: Compare",
        "R: Reset Search | C: Clear Grid | +/-: Speed"
    };
    float hy = 682.0f;
    for (const char* hint : hints) {
        sf::Text text(hint, font_, 10);
        text.setFillColor(sf::Color(115, 130, 155));
        text.setPosition(panelX + 20.0f, hy);
        target.draw(text);
        hy += 18.0f;
    }
}

std::optional<GridPos> Visualizer::screenToGrid(int x, int y) const {
    const float localX = static_cast<float>(x) - gridOriginX_;
    const float localY = static_cast<float>(y) - gridOriginY_;
    if (localX < 0.0f || localY < 0.0f) {
        return std::nullopt;
    }

    const int col = static_cast<int>(localX / cellSize_);
    const int row = static_cast<int>(localY / cellSize_);
    if (!grid_.inBounds(row, col)) {
        return std::nullopt;
    }
    return GridPos{row, col};
}

sf::Color Visualizer::cellColor(CellState state) {
    switch (state) {
        case CellState::Empty:    return sf::Color(30, 39, 58);
        case CellState::Wall:     return sf::Color(86, 101, 130);
        case CellState::Start:    return sf::Color(34, 197, 94);
        case CellState::End:      return sf::Color(239, 68, 68);
        case CellState::Frontier: return sf::Color(56, 189, 248);
        case CellState::Visited:  return sf::Color(99, 102, 241);
        case CellState::Path:     return sf::Color(250, 204, 21);
    }
    return sf::Color(30, 39, 58);
}

std::string Visualizer::formatDuration(double micros) {
    std::ostringstream oss;
    if (micros >= 1000.0) {
        oss << std::fixed << std::setprecision(2) << (micros / 1000.0) << " ms";
    } else {
        oss << std::fixed << std::setprecision(0) << micros << " us";
    }
    return oss.str();
}

} // namespace pathfinding
