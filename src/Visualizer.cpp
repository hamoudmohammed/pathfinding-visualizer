#include "Visualizer.hpp"

#include <algorithm>
#include <array>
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
        if (event.type == sf::Event::Closed) {
            window_.close();
        }
        if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
            window_.close();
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

    sf::Text subtitle("Interactive Grid Ready", font_, 13);
    subtitle.setFillColor(sf::Color(148, 163, 184));
    subtitle.setPosition(panelX + 20.0f, 50.0f);
    target.draw(subtitle);

    const std::array<std::pair<const char*, CellState>, 6> legend = {{
        {"Start Node", CellState::Start},
        {"End Node", CellState::End},
        {"Obstacle / Wall", CellState::Wall},
        {"Frontier (Open Set)", CellState::Frontier},
        {"Visited (Closed Set)", CellState::Visited},
        {"Shortest Path", CellState::Path}
    }};

    float y = 100.0f;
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
