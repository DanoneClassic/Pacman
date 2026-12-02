// Tests for the game rules and the level generator. No external libraries:
// every check prints a message on failure and the process exits with 1.

#include <cstddef>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "core/GameState.h"
#include "core/LevelGenerator.h"
#include "core/Maze.h"
#include "core/Types.h"

namespace {

int failures = 0;

#define CHECK(condition)                                                              \
    do {                                                                              \
        if (!(condition)) {                                                           \
            ++failures;                                                               \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #condition \
                      << "\n";                                                        \
        }                                                                             \
    } while (false)

// Builds a level from a picture: '#' wall, '.' dot, 'P' player, 'E' enemy.
Level levelFromPicture(const std::vector<std::string>& rows) {
    Level level{Maze(static_cast<int>(rows.front().size()), static_cast<int>(rows.size())), {}, {}, 0};
    for (int y = 0; y < level.maze.height(); ++y) {
        for (int x = 0; x < level.maze.width(); ++x) {
            const Position position{x, y};
            switch (rows[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)]) {
                case '#':
                    break;
                case '.':
                    level.maze.set(position, Cell::Dot);
                    ++level.dotCount;
                    break;
                case 'P':
                    level.maze.set(position, Cell::Empty);
                    level.playerStart = position;
                    break;
                case 'E':
                    level.maze.set(position, Cell::Empty);
                    level.enemies.push_back(position);
                    break;
                default:
                    level.maze.set(position, Cell::Empty);
                    break;
            }
        }
    }
    return level;
}

std::size_t reachableCells(const Maze& maze, Position start) {
    std::vector<bool> seen(static_cast<std::size_t>(maze.width() * maze.height()), false);
    std::vector<Position> pending{start};
    seen[static_cast<std::size_t>(start.y * maze.width() + start.x)] = true;
    std::size_t count = 0;
    while (!pending.empty()) {
        const Position current = pending.back();
        pending.pop_back();
        ++count;
        for (Direction direction : {Direction::Up, Direction::Down, Direction::Left, Direction::Right}) {
            const Position next = step(current, direction);
            if (maze.isWall(next)) {
                continue;
            }
            const auto index = static_cast<std::size_t>(next.y * maze.width() + next.x);
            if (!seen[index]) {
                seen[index] = true;
                pending.push_back(next);
            }
        }
    }
    return count;
}

void testGeneratedLevels() {
    for (unsigned seed = 0; seed < 200; ++seed) {
        std::mt19937 rng(seed);
        LevelConfig config;
        config.dotCount = 1 + static_cast<int>(seed % 10);
        config.enemyCount = 1 + static_cast<int>((seed / 10) % 10);
        const Level level = generateLevel(config, rng);
        const Maze& maze = level.maze;

        CHECK(maze.width() == config.width && maze.height() == config.height);
        CHECK(!maze.isWall(level.playerStart));

        std::size_t freeCount = 0;
        int dots = 0;
        for (int y = 0; y < maze.height(); ++y) {
            for (int x = 0; x < maze.width(); ++x) {
                const Position position{x, y};
                const bool onBorder = x == 0 || y == 0 || x == maze.width() - 1 || y == maze.height() - 1;
                if (onBorder) {
                    CHECK(maze.isWall(position));
                }
                if (!maze.isWall(position)) {
                    ++freeCount;
                }
                if (maze.at(position) == Cell::Dot) {
                    ++dots;
                }
            }
        }
        CHECK(reachableCells(maze, level.playerStart) == freeCount);

        CHECK(dots == config.dotCount);
        CHECK(level.dotCount == config.dotCount);
        CHECK(maze.at(level.playerStart) != Cell::Dot);

        CHECK(static_cast<int>(level.enemies.size()) == config.enemyCount);
        for (std::size_t i = 0; i < level.enemies.size(); ++i) {
            const Position enemy = level.enemies[i];
            CHECK(!maze.isWall(enemy));
            CHECK(maze.at(enemy) != Cell::Dot);
            CHECK(manhattanDistance(enemy, level.playerStart) >= kEnemySafeDistance);
            for (std::size_t j = i + 1; j < level.enemies.size(); ++j) {
                CHECK(enemy != level.enemies[j]);
            }
        }

        CHECK(GameState(level).status() == GameStatus::Running);
    }
}

void testWallsBlockThePlayer() {
    GameState state(levelFromPicture({
        "#####",
        "#P .#",
        "#####",
    }));
    state.setPlayerDirection(Direction::Up);
    CHECK(state.movePlayer() == GameStatus::Running);
    CHECK((state.player() == Position{1, 1}));
    state.setPlayerDirection(Direction::Left);
    state.movePlayer();
    CHECK((state.player() == Position{1, 1}));
}

void testPlayerKeepsMovingAndWinsOnLastDot() {
    GameState state(levelFromPicture({
        "######",
        "#P. .#",
        "######",
    }));
    CHECK(state.remainingDots() == 2);
    state.setPlayerDirection(Direction::Right);

    CHECK(state.movePlayer() == GameStatus::Running);
    CHECK(state.remainingDots() == 1);
    CHECK(state.maze().at({2, 1}) == Cell::Empty);

    CHECK(state.movePlayer() == GameStatus::Running);
    CHECK(state.movePlayer() == GameStatus::Won);
    CHECK(state.remainingDots() == 0);
    CHECK((state.player() == Position{4, 1}));

    // Nothing moves once the game is over.
    state.setPlayerDirection(Direction::Left);
    CHECK(state.movePlayer() == GameStatus::Won);
    CHECK((state.player() == Position{4, 1}));
}

void testPlayerWalkingIntoEnemyLoses() {
    GameState state(levelFromPicture({
        "#####",
        "#PE.#",
        "#####",
    }));
    state.setPlayerDirection(Direction::Right);
    CHECK(state.movePlayer() == GameStatus::Lost);
}

void testEnemyWalkingIntoPlayerLoses() {
    // The enemy's only way out of the dead end leads onto the player.
    GameState state(levelFromPicture({
        "####",
        "#PE#",
        "#.##",
        "####",
    }));
    std::mt19937 rng(1);
    CHECK(state.moveEnemies(rng) == GameStatus::Lost);
}

void testHeadOnMeetingLoses() {
    // Player and enemy approach each other in a corridor: whoever moves
    // second lands on the other one, they can never pass through each other.
    GameState state(levelFromPicture({
        "######",
        "#P E.#",
        "######",
    }));
    std::mt19937 rng(7);
    state.setPlayerDirection(Direction::Right);
    GameStatus status = GameStatus::Running;
    for (int turn = 0; turn < 10 && status == GameStatus::Running; ++turn) {
        status = state.movePlayer();
        if (status == GameStatus::Running) {
            status = state.moveEnemies(rng);
        }
    }
    CHECK(status == GameStatus::Lost);
}

void testEnemiesFollowCorridorsAndStayApart() {
    GameState state(levelFromPicture({
        "#########",
        "#E     E#",
        "#######.#",
        "#P      #",
        "#########",
    }));
    std::mt19937 rng(3);
    for (int turn = 0; turn < 100 && state.status() == GameStatus::Running; ++turn) {
        const std::vector<Enemy> before = state.enemies();
        state.moveEnemies(rng);
        const std::vector<Enemy>& after = state.enemies();
        CHECK(after[0].position != after[1].position);
        for (std::size_t i = 0; i < after.size(); ++i) {
            CHECK(!state.maze().isWall(after[i].position));
            CHECK(manhattanDistance(before[i].position, after[i].position) <= 1);
        }
    }
    CHECK(state.remainingDots() == 1); // enemies do not eat dots
}

void testEnemyOnStartCellLosesImmediately() {
    Level level = levelFromPicture({
        "####",
        "#P.#",
        "####",
    });
    level.enemies.push_back(level.playerStart);
    CHECK(GameState(level).status() == GameStatus::Lost);
}

} // namespace

int main() {
    testGeneratedLevels();
    testWallsBlockThePlayer();
    testPlayerKeepsMovingAndWinsOnLastDot();
    testPlayerWalkingIntoEnemyLoses();
    testEnemyWalkingIntoPlayerLoses();
    testHeadOnMeetingLoses();
    testEnemiesFollowCorridorsAndStayApart();
    testEnemyOnStartCellLosesImmediately();

    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "All core tests passed\n";
    return 0;
}
