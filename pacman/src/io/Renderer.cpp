#include "Renderer.h"

#include <cstddef>
#include <string_view>

namespace {

struct Appearance {
    std::string_view color; // ANSI colour sequence, empty = default colour
    std::string_view text;  // exactly two terminal columns wide
};

// The whole look of the game is defined here.
constexpr Appearance kEmpty{"", "  "};
constexpr Appearance kWall{"\033[0;34m", "██"};
constexpr Appearance kDot{"\033[0;97m", "• "};
constexpr Appearance kPlayer{"\033[1;93m", "● "};
constexpr Appearance kEnemy{"\033[1;91m", "▲ "};

constexpr std::string_view kCursorHome = "\033[H";
constexpr std::string_view kResetColor = "\033[0m";
constexpr std::string_view kEndOfLine = "\033[K\n";      // clear the rest of the line
constexpr std::string_view kClearBelow = "\033[J";

} // namespace

const std::string& Renderer::compose(const GameState& state) {
    const Maze& maze = state.maze();
    const int width = maze.width();
    const int height = maze.height();
    const auto indexOf = [width](Position position) {
        return static_cast<std::size_t>(position.y * width + position.x);
    };

    sprites_.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const Position position{x, y};
            Sprite sprite = Sprite::Empty;
            switch (maze.at(position)) {
                case Cell::Wall:  sprite = Sprite::Wall; break;
                case Cell::Dot:   sprite = Sprite::Dot; break;
                case Cell::Empty: break;
            }
            sprites_[indexOf(position)] = sprite;
        }
    }
    sprites_[indexOf(state.player())] = Sprite::Player;
    for (const Enemy& enemy : state.enemies()) {
        sprites_[indexOf(enemy.position)] = Sprite::Enemy;
    }

    frame_.clear();
    frame_ += kCursorHome;
    std::string_view currentColor;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            Appearance appearance = kEmpty;
            switch (sprites_[indexOf({x, y})]) {
                case Sprite::Wall:   appearance = kWall; break;
                case Sprite::Dot:    appearance = kDot; break;
                case Sprite::Player: appearance = kPlayer; break;
                case Sprite::Enemy:  appearance = kEnemy; break;
                case Sprite::Empty:  break;
            }
            // Spaces look the same in any colour, so only switch when needed.
            if (!appearance.color.empty() && appearance.color != currentColor) {
                frame_ += appearance.color;
                currentColor = appearance.color;
            }
            frame_ += appearance.text;
        }
        frame_ += kEndOfLine;
    }

    frame_ += kResetColor;
    frame_ += " Dots left: ";
    frame_ += std::to_string(state.remainingDots());
    frame_ += "    w/a/s/d - move    q - quit";
    frame_ += kClearBelow;
    return frame_;
}
