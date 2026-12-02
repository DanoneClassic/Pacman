#include "LevelGenerator.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <stdexcept>

namespace {

constexpr Position kPlayerStart{1, 1};
constexpr std::array<Direction, 4> kDirections{
    Direction::Up, Direction::Down, Direction::Left, Direction::Right};

// A room can be carved only strictly inside the outer wall.
bool canCarve(const Maze& maze, Position position) {
    return position.x > 0 && position.x < maze.width() - 1 &&
           position.y > 0 && position.y < maze.height() - 1 &&
           maze.isWall(position);
}

// Iterative randomized depth-first search ("recursive backtracker").
// Rooms sit on odd coordinates, the cell between two rooms is the passage.
void carveCorridors(Maze& maze, Position start, std::mt19937& rng) {
    std::vector<Position> path{start};
    maze.set(start, Cell::Empty);

    while (!path.empty()) {
        const Position current = path.back();

        std::array<Direction, 4> candidates{};
        std::size_t candidateCount = 0;
        for (Direction direction : kDirections) {
            if (canCarve(maze, step(step(current, direction), direction))) {
                candidates[candidateCount++] = direction;
            }
        }

        if (candidateCount == 0) {
            path.pop_back();
            continue;
        }

        std::uniform_int_distribution<std::size_t> pick(0, candidateCount - 1);
        const Direction direction = candidates[pick(rng)];
        const Position passage = step(current, direction);
        const Position room = step(passage, direction);
        maze.set(passage, Cell::Empty);
        maze.set(room, Cell::Empty);
        path.push_back(room);
    }
}

std::vector<Position> freeCells(const Maze& maze, Position excluded) {
    std::vector<Position> cells;
    for (int y = 0; y < maze.height(); ++y) {
        for (int x = 0; x < maze.width(); ++x) {
            const Position position{x, y};
            if (!maze.isWall(position) && position != excluded) {
                cells.push_back(position);
            }
        }
    }
    return cells;
}

} // namespace

Level generateLevel(const LevelConfig& config, std::mt19937& rng) {
    if (config.width < 5 || config.height < 5) {
        throw std::invalid_argument("Level must be at least 5x5 cells");
    }
    if (config.dotCount < 1 || config.enemyCount < 0) {
        throw std::invalid_argument("Level needs at least one dot and a non-negative enemy count");
    }

    Level level{Maze(config.width, config.height), kPlayerStart, {}, 0};
    carveCorridors(level.maze, kPlayerStart, rng);

    std::vector<Position> cells = freeCells(level.maze, kPlayerStart);
    std::shuffle(cells.begin(), cells.end(), rng);

    // Move the cells that are far enough from the player to the front and
    // hand them to the enemies; the dots are placed on what is left.
    const auto farEnd = std::stable_partition(cells.begin(), cells.end(), [](Position cell) {
        return manhattanDistance(cell, kPlayerStart) >= kEnemySafeDistance;
    });
    const auto farCount = static_cast<std::size_t>(farEnd - cells.begin());
    const std::size_t enemyCount = std::min(static_cast<std::size_t>(config.enemyCount), farCount);
    level.enemies.assign(cells.begin(), cells.begin() + static_cast<std::ptrdiff_t>(enemyCount));

    // Re-shuffle the rest so that dots are not biased towards far cells.
    std::shuffle(cells.begin() + static_cast<std::ptrdiff_t>(enemyCount), cells.end(), rng);
    const std::size_t dotCount =
        std::min(static_cast<std::size_t>(config.dotCount), cells.size() - enemyCount);
    for (std::size_t i = 0; i < dotCount; ++i) {
        level.maze.set(cells[enemyCount + i], Cell::Dot);
    }
    level.dotCount = static_cast<int>(dotCount);

    return level;
}
