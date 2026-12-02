#ifndef PACMAN_PCC_CORE_MAZE_H
#define PACMAN_PCC_CORE_MAZE_H

#include <vector>

#include "Types.h"

// Rectangular grid of cells. A freshly created maze consists of walls only.
class Maze {
public:
    Maze(int width, int height);

    int width() const { return width_; }
    int height() const { return height_; }

    bool contains(Position position) const;
    // Everything outside the grid counts as a wall.
    bool isWall(Position position) const;

    Cell at(Position position) const;
    void set(Position position, Cell cell);

private:
    int index(Position position) const { return position.y * width_ + position.x; }

    int width_;
    int height_;
    std::vector<Cell> cells_;
};

#endif //PACMAN_PCC_CORE_MAZE_H
