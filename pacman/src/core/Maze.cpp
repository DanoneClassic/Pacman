#include "Maze.h"

#include <cstddef>
#include <stdexcept>

Maze::Maze(int width, int height) : width_(width), height_(height) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("Maze dimensions must be positive");
    }
    cells_.assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), Cell::Wall);
}

bool Maze::contains(Position position) const {
    return position.x >= 0 && position.x < width_ && position.y >= 0 && position.y < height_;
}

bool Maze::isWall(Position position) const {
    return !contains(position) || cells_[index(position)] == Cell::Wall;
}

Cell Maze::at(Position position) const {
    return contains(position) ? cells_[index(position)] : Cell::Wall;
}

void Maze::set(Position position, Cell cell) {
    if (!contains(position)) {
        throw std::out_of_range("Maze::set: position is outside the maze");
    }
    cells_[index(position)] = cell;
}
