#include <charconv>
#include <iostream>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <utility>

#include "app/Game.h"
#include "core/GameState.h"
#include "core/LevelGenerator.h"

#ifndef PACMAN_VERSION
#define PACMAN_VERSION "dev"
#endif

namespace {

constexpr int kMinCount = 1;
constexpr int kMaxCount = 10;

std::optional<int> parseInt(std::string_view text) {
    const auto first = text.find_first_not_of(" \t\r");
    if (first == std::string_view::npos) {
        return std::nullopt;
    }
    const auto last = text.find_last_not_of(" \t\r");
    text = text.substr(first, last - first + 1);

    int value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc() || end != text.data() + text.size()) {
        return std::nullopt;
    }
    return value;
}

// Asks until a number within [min, max] is entered. Empty on end of input.
std::optional<int> askNumber(std::string_view what, int min, int max) {
    std::cout << "Enter number of " << what << " (" << min << " - " << max << ")\n";
    std::string line;
    while (std::getline(std::cin, line)) {
        const std::optional<int> value = parseInt(line);
        if (value && *value >= min && *value <= max) {
            return value;
        }
        std::cout << "Please enter a whole number from " << min << " to " << max << "\n";
    }
    return std::nullopt;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string_view(argv[1]) == "--version") {
        std::cout << "pacman_pcc " << PACMAN_VERSION << "\n";
        return 0;
    }

    std::cout << "Hello, this is Pacman\n";

    LevelConfig config;
    const std::optional<int> dots = askNumber("points", kMinCount, kMaxCount);
    if (!dots) {
        return 1;
    }
    const std::optional<int> enemies = askNumber("enemies", kMinCount, kMaxCount);
    if (!enemies) {
        return 1;
    }
    config.dotCount = *dots;
    config.enemyCount = *enemies;

    std::random_device seedSource;
    std::mt19937 rng(seedSource());
    GameState state(generateLevel(config, rng));

    Game game(std::move(state), std::mt19937(seedSource()));
    switch (game.run()) {
        case GameStatus::Won:
            std::cout << "YOU WIN\n";
            break;
        case GameStatus::Lost:
            std::cout << "YOU DIED\n";
            break;
        case GameStatus::Running:
            break; // the player quit
    }
    std::cout << "Goodbye\n";
    return 0;
}
