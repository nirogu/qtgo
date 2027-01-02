# QtGo changelog

## [1.7.2] - 2027-01-01

### Added

- [Install QtGo](https://github.com/nirogu/qtgo/blob/v1.7.2/README.md#windows-and-macos)
  on Windows 11 (x86-64) or macOS 26 and newer (Apple Silicon).
  Both installers include GNU Go. Open SGF games directly from File Explorer
  or Finder.
- Read third-party licenses offline in **About**.

### Changed

- The RPM package now targets Fedora 45.
- `SHA256SUMS` now covers all seven installers.

## [1.7.1] - 2026-12-31

### Added

- Install QtGo with Flatpak (including GNU Go) or a native package for
  Debian, Ubuntu, Fedora or Arch Linux. These packages replace the
  standalone Linux binary archive. See the [installation instructions](https://github.com/nirogu/qtgo/blob/v1.7.1/README.md#install-on-linux-x86-64).
- Turn on **Settings -> Stone sounds** to hear a click when either player
  places a stone in Go or Gomoku.
- **Save** updates the current file and **Save As** switches to another
  file. The window title shows the filename and marks unsaved changes
  with an asterisk. Saving after resuming an earlier move or importing
  a game with skipped information asks for a filename again.

### Fixed

- QtGo now finds GNU Go in `/usr/games` and `/usr/local/games` on Linux
  even when the desktop menu launches QtGo without those directories on `PATH`.
- Chinese Go scores now show handicap compensation when it accounts
  for the difference between the board count and the recorded score.
- **History** gives its buttons more room at large font sizes so the
  dialog fits on smaller screens.
- Go games with a recorded point margin or draw open as finished games
  even when the SGF omits the closing passes.
- A failed Undo keeps the finished Go game's score marks when saving.
- Loading an SGF with unsupported score marks no longer shows a partial
  territory overlay.
- Automatically detected GNU Go executables must pass the same check as
  manually selected files before you can confirm them.
- The Go **New game** dialog keeps the same width when you expand or
  collapse **Advanced rules**.

## [1.7] - 2026-12-31

### Added

- Press `End` on the board to jump to the last move. On the **History**
  board, `End` takes you to the stone played in the selected move.
- Press `Tab` from the move list in **History** to explore the read-only
  board with the arrow keys and a screen reader. Press `Shift+Tab` to
  return to the list. The cursor stays on the same intersection across moves.

### Changed

- Coordinate labels on the main board and in **History** now adapt to
  the application font size and the space between intersections.
- Stone previews are less transparent. A black-and-white square marks
  the cursor for both mouse and keyboard users, including around previews.
- Simplified game setup, settings, confirmation dialogs and score
  details to reduce unnecessary information.
- When loading SGF files, long lists of skipped information are now
  available under **Show Details**.
- Streamlined the documentation, expanded the offline manual and
  refreshed screenshots to match the current interface.

### Fixed

- **Score details** scrolls in short windows so the board and game
  controls stay visible. Use `Page Down` and `Page Up` to read the panel.
- Screen readers now announce matches in the offline manual, including
  when the search starts over or finds no matches.
- Screen readers now announce the settings and available score breakdown
  when you open **Score details** after a Go game.
- Screen readers can now read the full question in confirmation dialogs,
  including when you have unsaved moves.
- After a Gomoku move, screen readers no longer report the previous
  player's turn alongside the new stone.
- The keyboard cursor stays visible on the main board while the computer
  thinks and after the game ends.

## [1.6] - 2026-12-30

### Added

- Use the arrow keys to explore the main Go or Gomoku board with a screen
  reader. QtGo reports the coordinates, stone color or empty intersection,
  last move, visible score marks and winning line at the cursor. QtGo
  also requests spoken updates as you move the cursor.
- Follow both players' moves with a screen reader, including computer
  replies and captures away from the cursor. QtGo
  requests announcements for moves, rejected placements, turns, passes,
  Undo and game results.

### Changed

- QtGo now requires Qt 6.8 or newer.

### Fixed

- Unfinished Go games pause at 1,000 moves so the full record can still be
  saved. Use Undo or History to continue from an earlier position.
- Undo now works even when GNU Go has discarded older moves in a long game.

## [1.5] - 2026-12-30

### Added

- Open a saved Go or Gomoku game with `qtgo game.sgf`. On Linux, you can
  also choose QtGo from your file manager's **Open With** menu for SGF files.
- Run `qtgo --help` (`-h`) for usage or `qtgo --version` (`-v`) for the
  version. Both commands work without a display or GNU Go.
- Choose **Settings -> GNU Go executable...** to use GNU Go outside your
  `PATH`. If Go is disabled, choose **Locate GNU Go...** in **New game**
  to enable it without restarting QtGo. QtGo remembers the path.
- Choose **View -> Board theme** for Honey, Maple, Walnut or Slate and
  **View -> Stone style** for Shaded or Flat stones. Changes take effect
  immediately. QtGo remembers your choices for Go, Gomoku and History.

### Changed

- **Restore defaults...** moved from **New game** to **Settings** (`Alt+S`).
  QtGo now asks for confirmation before resetting preferences. Your current
  game continues with the same rules and players.

## [1.4] - 2026-12-29

### Added

- Open **Help -> User Manual** or press `F1` from the board to read the
  offline guide while playing. Choose a topic or press `Ctrl+F` to search.
- Choose **Help -> Report issue** to open QtGo's GitHub issue templates
  in your browser.
- In **New game**, set **Gomoku level** to Beginner, Easy, Normal
  (default), Hard or Expert. QtGo remembers the Go and Gomoku levels
  separately and saves the selected level in SGF files.
- After two passes or a resignation in Go, open **Score details** (`D`)
  to review the move count and game settings. When available, the panel
  breaks down each player's points under Japanese or Chinese rules.
- After a resignation, review GNU Go's estimated lead, territory and
  dead stones when available. History and SGF keep the win by resignation.

### Changed

- The README now focuses on features, installation and getting started.
  Find detailed gameplay instructions, screenshots and keyboard shortcuts
  in the [User Manual](https://github.com/nirogu/qtgo/blob/v1.4/docs/MANUAL.md).
- After a Go or Gomoku game ends, **Game -> Restart** (`Ctrl+Shift+N`)
  starts a rematch without asking for confirmation. Press `Ctrl+S` first
  to keep the result.
- The Go endgame view now shows just the result and controls below the
  board. Find the rules, komi and **Score marks** toggle in **Score details**.
  Press `S` to toggle marks even with the panel closed.

## [1.3] - 2026-12-29

### Added

- Save Go and Gomoku games as SGF files with `Ctrl+S` and load them with
  `Ctrl+O`. For external files, QtGo follows the first game's main line
  and reports skipped comments and variations.
- Open **History** with `Ctrl+H` during or after a game to step through
  moves. Press `Ctrl+C` to copy the full game as plain text or `Ctrl+S`
  to save it as SGF without losing your place.
- Choose **Resume from here** in History to play from an earlier position.
  Confirming discards later moves and any result.
- Undo a resignation with `Ctrl+Z` to resume play.
- QtGo remembers game settings, player choices, coordinate visibility
  and window size and position between sessions. Choose **Restore defaults**
  in **New game** to reset these preferences.
- Open **Help -> About** to check the QtGo and Qt versions, see the
  license name, visit the GitHub repository or email the author.
- For bug reports, choose **Copy system info** in the About dialog.
  This copies version and platform details to the clipboard, including
  the GNU Go version when available.

### Changed

- QtGo offers to save unfinished games with unsaved moves before you
  replace them, resign or quit. It skips the prompt if the only move
  is the computer's opening move.
- **Save and resign** saves the position before resignation. Save again
  after the game ends to keep the result.
- Loaded Go scores are labeled **Saved score**. QtGo reports skipped
  score marks that conflict with the board.
- Restarting always asks for confirmation, even after a game ends.
- Find game commands in **Game** and display options in **View**.
  The controls below the board change when a game ends. Press `Ctrl+Q`
  to quit.
- Expand **Advanced rules** in Go setup to edit ko and komi, or
  **About these rules** to read how the selected rules work. On small
  screens, scroll through the settings while the buttons stay in view.
- Building from source now uses CMake 3.20 or newer. Ninja presets cover
  development, release, sanitizer and coverage builds. See the
  [build instructions](https://github.com/nirogu/qtgo/blob/v1.3/README.md#build-from-source)
  for the new commands.
- The release workflow now checks version metadata, tests the Linux
  archive and verifies Arch package installation and removal.

### Fixed

- Keep the board preview aligned with the move played by `Space` or
  `Enter` when the pointer leaves the grid. After an invalid move,
  the status still shows whose turn it is.
- Reject missing, extra or duplicate handicap stones from GNU Go.
- Prevent saving over the SGF file being loaded. If the computer plays
  while you choose a file, **History** tells you the save predates the move.
- Keep the moves shown in **History** available to save if GNU Go stops
  unexpectedly.
- Prevent integer overflow when allocating a Gomoku board.
- Limit the CMake uninstall target to files installed locally from
  the same build directory.

## [1.2] - 2026-12-27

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

## [1.1] - 2026-12-26

### Added

- Restart a game with the same settings, including colors and handicap.
- Show board coordinates and preview moves with the mouse or arrow keys.
- Use keyboard shortcuts for game controls.
- Resign from a Gomoku game.

### Changed

- Gomoku now runs without GNU Go. When GNU Go is unavailable, QtGo starts
  a 15x15 Standard Gomoku game and disables Go in **New game**.
- Go results now display the score in plain language.

## [1.0] - 2026-12-26

Initial release with Go and Gomoku against the computer or a local opponent.

[1.7.2]: https://github.com/nirogu/qtgo/compare/v1.7.1...v1.7.2
[1.7.1]: https://github.com/nirogu/qtgo/compare/v1.7...v1.7.1
[1.7]: https://github.com/nirogu/qtgo/compare/v1.6...v1.7
[1.6]: https://github.com/nirogu/qtgo/compare/v1.5...v1.6
[1.5]: https://github.com/nirogu/qtgo/compare/v1.4...v1.5
[1.4]: https://github.com/nirogu/qtgo/compare/v1.3...v1.4
[1.3]: https://github.com/nirogu/qtgo/compare/v1.2...v1.3
[1.2]: https://github.com/nirogu/qtgo/compare/v1.1...v1.2
[1.1]: https://github.com/nirogu/qtgo/compare/v1.0...v1.1
[1.0]: https://github.com/nirogu/qtgo/releases/tag/v1.0
