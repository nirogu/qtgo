# QtGo changelog

## Unreleased

### Added

- Save Go and Gomoku games as SGF files with `Ctrl+S` and load them with
  `Ctrl+O`. For external files, QtGo follows the first game’s main line
  and reports skipped comments and variations.
- Open **History** with `Ctrl+H` during or after a game to step through
  moves using the controls below the review board. Press `Ctrl+C` there
  to copy the full game as plain text.
- Choose **Resume from here** in History to play from an earlier position.
  Confirming discards later moves and any result.
- Undo a resignation with `Ctrl+Z` to resume play.
- QtGo remembers game settings, player choices, coordinate visibility
  and window size and position between sessions.
- Open **Help → About** to check the QtGo and Qt versions, see the
  license name, visit the GitHub repository or email the author.
- For bug reports, choose **Copy system info** in the About dialog.
  This copies version and platform details to the clipboard, including
  the GNU Go version when available.

### Changed

- QtGo offers to save unsaved moves in an unfinished game before you
  replace it, resign or quit.
- Restarting always asks for confirmation, even after a game ends.
- Find game commands in **Game** and display options in **View**.
  The controls below the board change when a game ends. Press `Ctrl+Q`
  to quit.
- Expand **Advanced rules** in Go setup to edit ko and komi, or
  **About these rules** to read how the selected rules work.
- Build QtGo with CMake 3.20 or newer. The Ninja presets provide separate
  development, release, sanitizer and coverage builds. See the
  [build instructions](README.md#build-from-source) for the new commands.

### Fixed

- Prevent integer overflow when allocating a Gomoku board.
- Limit the CMake uninstall target to files installed locally from
  the same build directory.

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
