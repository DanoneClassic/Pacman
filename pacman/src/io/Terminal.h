#ifndef PACMAN_PCC_IO_TERMINAL_H
#define PACMAN_PCC_IO_TERMINAL_H

#include <chrono>
#include <string_view>

#include <signal.h>
#include <termios.h>

struct KeyEvent {
    enum class Kind { None, Key, InputClosed };

    Kind kind = Kind::None;
    char key = '\0';
};

// RAII guard for the interactive terminal mode: unbuffered input without echo,
// alternate screen and a hidden cursor. Everything is restored on destruction,
// including after Ctrl-C (SIGINT/SIGTERM only raise a flag, see interrupted()).
class Terminal {
public:
    Terminal();
    ~Terminal();

    Terminal(const Terminal&) = delete;
    Terminal& operator=(const Terminal&) = delete;

    // Waits for a key press for at most `timeout`.
    KeyEvent readKey(std::chrono::milliseconds timeout) const;
    void write(std::string_view text) const;

    static bool interrupted();

private:
    bool hasSavedSettings_ = false;
    struct termios savedSettings_ {};
    struct sigaction savedSigint_ {};
    struct sigaction savedSigterm_ {};
};

#endif //PACMAN_PCC_IO_TERMINAL_H
