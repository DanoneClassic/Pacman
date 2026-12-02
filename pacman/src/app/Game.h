#ifndef PACMAN_PCC_APP_GAME_H
#define PACMAN_PCC_APP_GAME_H

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <random>

#include "../core/GameState.h"
#include "../io/Terminal.h"

// Runs one game session on three threads:
//   input  - reads the keyboard and steers the player,
//   logic  - advances the game on a fixed tick,
//   render - redraws the screen whenever the state has changed.
// The shared state is protected by a single mutex.
class Game {
public:
    Game(GameState state, std::mt19937 rng);

    // Blocks until the game is over. Returns GameStatus::Running if the
    // player quit before winning or losing.
    GameStatus run();

private:
    static constexpr std::chrono::milliseconds kTick{150};
    static constexpr int kTicksPerEnemyMove = 2; // enemies move every 300 ms
    static constexpr std::chrono::milliseconds kInputPoll{50};
    static constexpr std::chrono::milliseconds kFinalFramePause{1000};

    void inputLoop(const Terminal& terminal);
    void logicLoop();
    void renderLoop(const Terminal& terminal);
    void requestStop();

    std::mutex mutex_;
    std::condition_variable changed_; // signalled on a new frame and on stop
    GameState state_;                 // guarded by mutex_
    bool dirty_ = true;               // guarded by mutex_: state_ differs from the screen
    std::atomic<bool> running_{false}; // written only while holding mutex_
    std::mt19937 rng_;                // used by the logic thread only
};

#endif //PACMAN_PCC_APP_GAME_H
