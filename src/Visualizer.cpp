#include "Visualizer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <string>

namespace pathfinding {

Visualizer::Visualizer(int rows, int cols)
    : grid_(rows, cols),
      window_(sf::VideoMode(kWindowWidth, kWindowHeight),
              "Pathfinding Visualizer — C++17 & SFML",
              sf::Style::Titlebar | sf::Style::Close) {
    window_.setFramerateLimit(60);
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

void Visualizer::run() {
    while (window_.isOpen()) {
        handleEvents();
        render();
    }
}

void Visualizer::handleEvents() {
    sf::Event event{};
    while (window_.pollEvent(event)) {
        switch (event.type) {
            case sf::Event::Closed:
                window_.close();
                break;

            case sf::Event::KeyPressed:
                if (event.key.code == sf::Keyboard::Escape) {
                    window_.close();
                } else if (event.key.code == sf::Keyboard::C) {
                    grid_.clearAll();
                } else if (event.key.code == sf::Keyboard::R) {
                    grid_.clearSearch();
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
    const auto cell = screenToGrid(x, y);
    if (!cell.has_value()) {
        return;
    }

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

void Visualizer::render() {
    window_.clear(sf::Color(15, 20, 32));
    drawGrid(window_);
    drawSidebar(window_);
    window_.display();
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

    if (!fontLoaded_) {
        return;
    }

    sf::Text title("Pathfinding Visualizer", font_, 22);
    title.setFillColor(sf::Color(238, 242, 252));
    title.setStyle(sf::Text::Bold);
    title.setPosition(panelX + 20.0f, 20.0f);
    target.draw(title);

    sf::Text subtitle("Mouse Input & Obstacle Editor", font_, 13);
    subtitle.setFillColor(sf::Color(148, 163, 184));
    subtitle.setPosition(panelX + 20.0f, 50.0f);
    target.draw(subtitle);

    const std::array<std::pair<const char*, CellState>, 6> legend = {{
        {"Start Node (drag to move)", CellState::Start},
        {"End Node (drag to move)", CellState::End},
        {"Obstacle / Wall", CellState::Wall},
        {"Frontier (Open Set)", CellState::Frontier},
        {"Visited (Closed Set)", CellState::Visited},
        {"Shortest Path", CellState::Path}
    }};

    float y = 96.0f;
    for (const auto& [label, state] : legend) {
        sf::RectangleShape swatch({16.0f, 16.0f});
        swatch.setPosition(panelX + 20.0f, y);
        swatch.setFillColor(cellColor(state));
        swatch.setOutlineThickness(1.0f);
        swatch.setOutlineColor(sf::Color(71, 85, 105));
        target.draw(swatch);

        sf::Text text(label, font_, 13);
        text.setFillColor(sf::Color(203, 213, 225));
        text.setPosition(panelX + 46.0f, y - 1.0f);
        target.draw(text);

        y += 26.0f;
    }

    const std::array<const char*, 5> controls = {
        "Controls:",
        "  Left Drag: Draw walls / drag Start & End",
        "  Right Drag: Erase walls",
        "  Shift/Ctrl + Click: Move Start / End",
        "  C: Clear all walls   |   R: Reset search"
    };

    y += 20.0f;
    for (std::size_t i = 0; i < controls.size(); ++i) {
        sf::Text line(controls[i], font_, i == 0 ? 14u : 12u);
        line.setFillColor(i == 0 ? sf::Color(226, 232, 240) : sf::Color(148, 163, 184));
        if (i == 0) {
            line.setStyle(sf::Text::Bold);
        }
        line.setPosition(panelX + 20.0f, y);
        target.draw(line);
        y += 22.0f;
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

} // namespace pathfinding
