#ifndef PACMAN_PCC_CORE_TYPES_H
#define PACMAN_PCC_CORE_TYPES_H

#include <cstdlib>

struct Position {
    int x = 0;
    int y = 0;

    friend constexpr bool operator==(Position a, Position b) { return a.x == b.x && a.y == b.y; }
    friend constexpr bool operator!=(Position a, Position b) { return !(a == b); }
};

enum class Direction { None, Up, Down, Left, Right };

enum class Cell : unsigned char { Wall, Empty, Dot };

enum class GameStatus { Running, Won, Lost };

constexpr Position step(Position from, Direction direction) {
    switch (direction) {
        case Direction::Up:    return {from.x, from.y - 1};
        case Direction::Down:  return {from.x, from.y + 1};
        case Direction::Left:  return {from.x - 1, from.y};
        case Direction::Right: return {from.x + 1, from.y};
        case Direction::None:  break;
    }
    return from;
}

constexpr Direction opposite(Direction direction) {
    switch (direction) {
        case Direction::Up:    return Direction::Down;
        case Direction::Down:  return Direction::Up;
        case Direction::Left:  return Direction::Right;
        case Direction::Right: return Direction::Left;
        case Direction::None:  break;
    }
    return Direction::None;
}

inline int manhattanDistance(Position a, Position b) {
    return std::abs(a.x - b.x) + std::abs(a.y - b.y);
}

#endif //PACMAN_PCC_CORE_TYPES_H
