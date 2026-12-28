# QtGo changelog

## Unreleased

### Changed

- Build QtGo with CMake 3.20 or newer. The Ninja presets provide separate
  development, release, sanitizer and coverage builds. See the
  [build instructions](README.md#build-from-source) for the new commands.

## [1.2] — 2026-12-27

### Added

- Review Go territory and dead stones after scoring. Press `S` to toggle
  the marks or `Ctrl+Z` to resume play.
- Undo your move while GNU Go is thinking.
- Resume a scored Go game with Undo.
- Install a desktop software catalog entry and a manual page (`man 6 qtgo`)
  with `make install` and the Arch package.

### Fixed

- Score an empty Go board using komi alone when both players pass at
  the start of the game.

## [1.1] — 2026-12-26

### Added

- Restart a game with the same settings, including colors and handicap.
- Show board coordinates and preview moves with the mouse or arrow keys.
- Use keyboard shortcuts for game controls.
- Resign from a Gomoku game.

### Changed

- Gomoku now runs without GNU Go. When GNU Go is unavailable, QtGo starts
  a 15x15 Standard Gomoku game and disables Go in **New game**.
- Go results now display the score in plain language.

## [1.0] — 2026-12-26

Initial release with Go and Gomoku against the computer or a local opponent.

[1.2]: https://github.com/nirogu/qtgo/compare/v1.1...v1.2
[1.1]: https://github.com/nirogu/qtgo/compare/v1.0...v1.1
[1.0]: https://github.com/nirogu/qtgo/releases/tag/v1.0
