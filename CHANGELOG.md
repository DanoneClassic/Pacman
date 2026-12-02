# Changelog

## 1.0.1 — 2026-12-02

### Added
- Prebuilt binaries are attached to every release: Linux x86_64 and a universal macOS build (Apple Silicon and Intel, macOS 11+).
- GitHub Actions workflow that builds and tests the game on Linux and macOS for every push and pull request.

## 1.0.0 — 2026-12-02

First tagged release: a rewrite of the original prototype.

### Fixed
- Data races between the logic and render threads; all shared state is now guarded by one mutex.
- Enemies almost never caught the player: collisions depended on the moment a frame was being drawn.
- The game hung after a win or a loss until extra keys were pressed, and could leave the terminal in raw mode.
- Non-numeric input at the start caused an endless loop.
- Enemies and dots could be generated on the player's start cell or on top of each other.
- The project did not build with GCC/libstdc++ (a libc++ internal header was included).

### Changed
- The game is faster: the player moves every 150 ms and enemies every 300 ms (was 800 ms for both).
- Enemies walk along corridors and choose a random direction at junctions instead of bumping into walls.
- New look: solid blue walls, `●` player, `▲` enemies, `•` dots and a status line. The screen is redrawn in place instead of scrolling.
- The screen is redrawn only when something changed, as a single write.
- Code is split into `core` (rules, level generator), `io` (terminal, renderer) and `app` (threads).
- Ctrl-C now quits cleanly and restores the terminal.

### Added
- Unit tests for the rules and the level generator (`ctest`).
- `pacman_pcc --version`.

### Removed
- Build artifacts and `.DS_Store` files from the repository.
