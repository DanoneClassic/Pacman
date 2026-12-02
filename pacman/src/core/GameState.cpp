#include "GameState.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

namespace {

constexpr std::array<Direction, 4> kDirections{
    Direction::Up, Direction::Down, Direction::Left, Direction::Right};

} // namespace

GameState::GameState(Level level)
    : maze_(std::move(level.maze)),
      player_(level.playerStart),
      remainingDots_(level.dotCount) {
    enemies_.reserve(level.enemies.size());
    for (Position position : level.enemies) {
        enemies_.push_back({position, Direction::None});
    }
    if (isEnemyAt(player_)) {
        status_ = GameStatus::Lost;
    } else if (remainingDots_ == 0) {
        status_ = GameStatus::Won;
    }
}

GameStatus GameState::movePlayer() {
    if (status_ != GameStatus::Running) {
        return status_;
    }

    const Position target = step(player_, playerDirection_);
    if (!maze_.isWall(target)) {
        player_ = target;
    }

    if (isEnemyAt(player_)) {
        status_ = GameStatus::Lost;
    } else if (maze_.at(player_) == Cell::Dot) {
        maze_.set(player_, Cell::Empty);
        if (--remainingDots_ == 0) {
            status_ = GameStatus::Won;
        }
    }
    return status_;
}

GameStatus GameState::moveEnemies(std::mt19937& rng) {
    if (status_ != GameStatus::Running) {
        return status_;
    }

    for (Enemy& enemy : enemies_) {
        const Direction back = opposite(enemy.heading);

        std::array<Direction, 4> options{};
        std::size_t optionCount = 0;
        bool canGoBack = false;
        for (Direction direction : kDirections) {
            const Position target = step(enemy.position, direction);
            if (maze_.isWall(target) || isEnemyAt(target)) {
                continue;
            }
            if (direction == back) {
                canGoBack = true;
            } else {
                options[optionCount++] = direction;
            }
        }

        if (optionCount > 0) {
            std::uniform_int_distribution<std::size_t> pick(0, optionCount - 1);
            enemy.heading = options[pick(rng)];
        } else if (canGoBack) {
            enemy.heading = back;
        } else {
            continue; // boxed in by walls and other enemies: wait a turn
        }

        enemy.position = step(enemy.position, enemy.heading);
        if (enemy.position == player_) {
            status_ = GameStatus::Lost;
            break;
        }
    }
    return status_;
}

bool GameState::isEnemyAt(Position position) const {
    return std::any_of(enemies_.begin(), enemies_.end(),
                       [position](const Enemy& enemy) { return enemy.position == position; });
}
