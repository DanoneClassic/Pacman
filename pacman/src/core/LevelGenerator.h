#ifndef PACMAN_PCC_CORE_LEVEL_GENERATOR_H
#define PACMAN_PCC_CORE_LEVEL_GENERATOR_H

#include <random>
#include <vector>

#include "Maze.h"
#include "Types.h"

struct LevelConfig {
    int width = 40;
    int height = 12;
    int dotCount = 5;
    int enemyCount = 3;
};

struct Level {
    Maze maze;                     // walls, corridors and dots
    Position playerStart;
    std::vector<Position> enemies;
    int dotCount = 0;              // number of dots actually placed in the maze
};

// Enemies never start closer to the player than this (Manhattan distance).
inline constexpr int kEnemySafeDistance = 6;

// Builds a random perfect maze (every corridor cell is reachable) and places
// dots and enemies on distinct cells, none of them on the player's start cell.
Level generateLevel(const LevelConfig& config, std::mt19937& rng);

#endif //PACMAN_PCC_CORE_LEVEL_GENERATOR_H
