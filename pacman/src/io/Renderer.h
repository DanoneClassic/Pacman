#ifndef PACMAN_PCC_IO_RENDERER_H
#define PACMAN_PCC_IO_RENDERER_H

#include <string>
#include <vector>

#include "../core/GameState.h"

// Turns a game state into one string of text and ANSI escape codes that
// redraws the whole screen. Buffers are reused between frames.
class Renderer {
public:
    const std::string& compose(const GameState& state);

private:
    enum class Sprite : unsigned char { Empty, Wall, Dot, Player, Enemy };

    std::vector<Sprite> sprites_;
    std::string frame_;
};

#endif //PACMAN_PCC_IO_RENDERER_H
