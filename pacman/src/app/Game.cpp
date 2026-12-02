#include "Game.h"

#include <cctype>
#include <thread>
#include <utility>

#include "../io/Renderer.h"

namespace {

Direction directionForKey(char key) {
    switch (std::tolower(static_cast<unsigned char>(key))) {
        case 'w': return Direction::Up;
        case 's': return Direction::Down;
        case 'a': return Direction::Left;
        case 'd': return Direction::Right;
        default:  return Direction::None;
    }
}

} // namespace

Game::Game(GameState state, std::mt19937 rng) : state_(std::move(state)), rng_(rng) {}

GameStatus Game::run() {
    GameStatus result;
    {
        const Terminal terminal;
        running_ = state_.status() == GameStatus::Running;

        std::thread inputThread(&Game::inputLoop, this, std::cref(terminal));
        std::thread logicThread(&Game::logicLoop, this);
        std::thread renderThread(&Game::renderLoop, this, std::cref(terminal));

        inputThread.join();
        logicThread.join();
        renderThread.join();

        result = state_.status();
        if (result != GameStatus::Running) {
            // Let the player see the final position before the screen is restored.
            std::this_thread::sleep_for(kFinalFramePause);
        }
    }
    return result;
}

void Game::inputLoop(const Terminal& terminal) {
    while (running_) {
        if (Terminal::interrupted()) {
            requestStop();
            break;
        }

        const KeyEvent event = terminal.readKey(kInputPoll);
        if (event.kind == KeyEvent::Kind::InputClosed) {
            requestStop();
            break;
        }
        if (event.kind != KeyEvent::Kind::Key) {
            continue;
        }

        if (std::tolower(static_cast<unsigned char>(event.key)) == 'q') {
            requestStop();
            break;
        }
        const Direction direction = directionForKey(event.key);
        if (direction != Direction::None) {
            std::lock_guard<std::mutex> lock(mutex_);
            state_.setPlayerDirection(direction);
        }
    }
}

void Game::logicLoop() {
    auto nextTick = std::chrono::steady_clock::now();
    std::unique_lock<std::mutex> lock(mutex_);

    for (int tick = 1; running_; ++tick) {
        nextTick += kTick;
        // Sleeps until the next tick, but wakes up immediately on stop.
        if (changed_.wait_until(lock, nextTick, [this] { return !running_.load(); })) {
            break;
        }

        const Position before = state_.player();
        GameStatus status = state_.movePlayer();
        bool changed = state_.player() != before;
        if (status == GameStatus::Running && tick % kTicksPerEnemyMove == 0) {
            status = state_.moveEnemies(rng_);
            changed = true;
        }

        if (status != GameStatus::Running) {
            running_ = false;
            changed = true;
        }
        if (changed) {
            dirty_ = true;
            changed_.notify_all();
        }
    }
}

void Game::renderLoop(const Terminal& terminal) {
    Renderer renderer;
    std::unique_lock<std::mutex> lock(mutex_);

    while (true) {
        changed_.wait(lock, [this] { return dirty_ || !running_; });
        if (!dirty_) {
            break; // stopped and the screen is already up to date
        }

        dirty_ = false;
        const bool isLastFrame = !running_;
        const GameState snapshot = state_;

        // Draw without holding the lock so that slow output never stalls the game.
        lock.unlock();
        terminal.write(renderer.compose(snapshot));
        if (isLastFrame) {
            break;
        }
        lock.lock();
    }
}

void Game::requestStop() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        running_ = false;
    }
    changed_.notify_all();
}
