#ifndef PACMAN_PCC_CORE_GAME_STATE_H
#define PACMAN_PCC_CORE_GAME_STATE_H

#include <random>
#include <vector>

#include "LevelGenerator.h"
#include "Maze.h"
#include "Types.h"

struct Enemy {
    Position position;
    Direction heading = Direction::None;
};

// The rules of the game. No I/O and no threads: callers are responsible for
// synchronisation and for deciding how often each kind of move happens.
class GameState {
public:
    explicit GameState(Level level);

    void setPlayerDirection(Direction direction) { playerDirection_ = direction; }

    // Moves the player one cell in the current direction (walls block the move).
    GameStatus movePlayer();
    // Moves every enemy one cell. Enemies follow corridors and only turn back
    // in dead ends; at junctions the direction is chosen at random.
    GameStatus moveEnemies(std::mt19937& rng);

    GameStatus status() const { return status_; }
    const Maze& maze() const { return maze_; }
    Position player() const { return player_; }
    const std::vector<Enemy>& enemies() const { return enemies_; }
    int remainingDots() const { return remainingDots_; }

private:
    bool isEnemyAt(Position position) const;

    Maze maze_;
    Position player_;
    Direction playerDirection_ = Direction::None;
    std::vector<Enemy> enemies_;
    int remainingDots_;
    GameStatus status_ = GameStatus::Running;
};

#endif //PACMAN_PCC_CORE_GAME_STATE_H
