#include "Terminal.h"

#include <cerrno>
#include <cstddef>

#include <poll.h>
#include <unistd.h>

namespace {

constexpr std::string_view kEnterScreen = "\033[?1049h\033[?25l\033[2J\033[H"; // alt screen, hide cursor
constexpr std::string_view kLeaveScreen = "\033[0m\033[?25h\033[?1049l";       // reset, show cursor, main screen

volatile sig_atomic_t gInterrupted = 0;

extern "C" void onTerminationSignal(int) {
    gInterrupted = 1;
}

} // namespace

Terminal::Terminal() {
    gInterrupted = 0;

    struct sigaction action {};
    action.sa_handler = onTerminationSignal;
    sigemptyset(&action.sa_mask);
    sigaction(SIGINT, &action, &savedSigint_);
    sigaction(SIGTERM, &action, &savedSigterm_);

    if (tcgetattr(STDIN_FILENO, &savedSettings_) == 0) {
        hasSavedSettings_ = true;
        struct termios raw = savedSettings_;
        raw.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO);
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    }

    write(kEnterScreen);
}

Terminal::~Terminal() {
    write(kLeaveScreen);
    if (hasSavedSettings_) {
        tcsetattr(STDIN_FILENO, TCSANOW, &savedSettings_);
    }
    sigaction(SIGINT, &savedSigint_, nullptr);
    sigaction(SIGTERM, &savedSigterm_, nullptr);
}

KeyEvent Terminal::readKey(std::chrono::milliseconds timeout) const {
    struct pollfd input {STDIN_FILENO, POLLIN, 0};
    const int ready = poll(&input, 1, static_cast<int>(timeout.count()));
    if (ready <= 0) {
        return {}; // timeout or interrupted by a signal
    }

    char key = '\0';
    const ssize_t bytesRead = read(STDIN_FILENO, &key, 1);
    if (bytesRead == 1) {
        return {KeyEvent::Kind::Key, key};
    }
    if (bytesRead == 0 && !hasSavedSettings_) {
        return {KeyEvent::Kind::InputClosed, '\0'}; // end of a piped input
    }
    if (bytesRead < 0 && errno != EINTR && errno != EAGAIN) {
        return {KeyEvent::Kind::InputClosed, '\0'};
    }
    return {};
}

void Terminal::write(std::string_view text) const {
    std::size_t written = 0;
    while (written < text.size()) {
        const ssize_t result = ::write(STDOUT_FILENO, text.data() + written, text.size() - written);
        if (result < 0) {
            if (errno == EINTR) {
                continue;
            }
            return;
        }
        written += static_cast<std::size_t>(result);
    }
}

bool Terminal::interrupted() {
    return gInterrupted != 0;
}
