# <img src="desktop/qtgo.svg" width="32" height="32" alt=""> QtGo

[![CI](https://github.com/nirogu/qtgo/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/nirogu/qtgo/actions/workflows/ci.yml)
[![Latest release](https://img.shields.io/github/v/release/nirogu/qtgo)](https://github.com/nirogu/qtgo/releases/latest)
[![License: ISC](https://img.shields.io/badge/license-ISC-blue)](LICENSE)

Play Go or Gomoku against the computer or a friend with this desktop application.

Gomoku has a built-in opponent. Both single-player and two-player Go
require GNU Go (`gnugo` on your `PATH`).

![Go game](docs/screenshots/go.jpg)

## Run the Linux release (x86-64)

Download the Linux archive and its `.sha256` file from
[Releases](https://github.com/nirogu/qtgo/releases). Check the release
notes for the target Ubuntu version. Install the Qt 6 Widgets runtime
and Qt platform plugins. Replace `<version>` with the release number
without the leading `v`, then run these commands in the download directory.

```sh
name="qtgo-v<version>-linux-x86_64"
sha256sum -c "$name.tar.gz.sha256" &&
  tar -xzf "$name.tar.gz" &&
  "./$name/qtgo"
```

The archive contains the executable, license and README. For screenshots
and linked guides, open the [online README](https://github.com/nirogu/qtgo#readme).
See [GNU Go setup](https://github.com/nirogu/qtgo/blob/main/docs/SUPPORT.md#why-is-go-disabled)
to enable Go.

## Install on Arch Linux (x86_64)

With `base-devel` installed, run the following as a regular user from the project root.

```sh
./scripts/create-source-archive.sh
(cd arch && makepkg -Ccfsi)
```

Launch **QtGo** from the application menu or run `qtgo`.

The package lists GNU Go as an optional runtime dependency. Building
with the full test suite installs it as a test dependency.

## Build from source

Use a C++20 compiler, CMake 3.20 or newer, Ninja and the Qt 6 Widgets
development files (Qt 6.4 or newer). On Arch Linux, run
`sudo pacman -S --needed gcc cmake ninja qt6-base`.

From the project root, build and launch the optimized application.

```sh
cmake --preset release
cmake --build --preset release
./build/release/qtgo
```

To enable Go on Arch Linux, run `sudo pacman -S --needed gnugo`.
For a debug build with tests, see [Build and test](docs/CONTRIBUTING.md#build-and-test).

### Install or remove a local build

Run `cmake --install build/release --prefix "$HOME/.local"` to install
the executable, desktop entry, icon, AppStream metadata, license and manual
for your account. Launch `~/.local/bin/qtgo` and read the manual with
`man -l ~/.local/share/man/man6/qtgo.6`.

Run `cmake --build --preset release --target uninstall` to remove the
most recent local installation. Keep the build directory until you
uninstall. Staging a package with `DESTDIR` clears that build's local
uninstall record. Use your package manager to remove packaged installations.

## Usage

QtGo starts a 19x19 Go game when it finds GNU Go. Otherwise it starts
a 15x15 Standard Gomoku game. In both cases you play Black against
the computer and move first. QtGo remembers your last settings and
they are chosen over these starting defaults.

Use **Game → New game** to switch between Go and Gomoku. QtGo checks
for GNU Go each time you open the dialog. If Go is disabled, install
GNU Go and reopen the dialog.

Click an intersection to play. The cursor previews your stone on empty
intersections and outlines occupied ones. The game checks whether the
move is legal when you play it. A dot marks the last move.

The bottom of the window shows whose turn it is. Use **History** to
review moves, **Undo** to take back a move or **Pass** to skip a turn
in Go. When the game ends, the result and a **New game** button appear
below the board.

Choose **View → Coordinates** to toggle labels in either game. Columns
skip I and rows count up from the bottom. QtGo remembers this choice
between sessions.

In **New game**, choose your game and settings. Under **Players**, pick
your color against the computer or choose **Two players** to share the
board. **Start** replaces the current game and saves your settings.
**Cancel** keeps the current game and settings.

Choose **Restore defaults** in **New game** to reset the options for
both games. You can adjust them before choosing **Start**, which also
hides coordinates. The window keeps its current size and position until
you quit. QtGo uses the defaults on the next launch unless you move or
resize the window first. **Cancel** discards the reset.

**Game → Restart** clears the move history and starts a fresh game
with the same settings, including player colors and any handicap.
QtGo asks for confirmation even after a game ends.

Choose **Game → Resign** on your turn and confirm to give your opponent
the win. **Undo** takes back one move in local play or your last move
and any computer reply. Passes and resignations count as moves.

![New game screen](docs/screenshots/new-game.jpg)

### Save and load a game

Choose **Game → Save** to save the game in Smart Game Format (`.sgf`).
Choose **Game → Load** to reopen the file. If an unfinished game has
unsaved moves, QtGo offers to save before you replace it, resign or quit.
**Cancel** keeps the current game open. Save finished games manually to
keep the result.

When opening an external SGF file, QtGo follows the first game’s main
line and tells you about skipped information such as comments and side
variations. Save to a new file to keep the original intact. See [SGF
support](docs/SUPPORT.md#why-wont-my-game-load) for limitations.

### Review, resume and share a game

Choose **History** below the board or **View → History** during play or
after the game ends. Select a move to see the board just after it,
or choose **First** to see the starting position, including any handicap
stones. Use **Previous** and **Next** to step through moves and **Last**
to jump to the latest one. Close the dialog to return to the game.

To try a different continuation, select an earlier move or **Start** in
the list, then choose **Resume from here**. **Yes** keeps the selected
position and discards all later moves and any result. **No** (the default)
keeps the full game open in History. The rules, players and handicap stay
the same. If the computer is next, it plays automatically.

**Copy moves** puts the settings, numbered moves and any result
on the clipboard as plain text. Copying or saving includes the full game,
even when you select an earlier move. **Undo** removes moves from the
record.

![Move history with navigation below the board and a move list on the right](docs/screenshots/history.jpg)

### Keyboard shortcuts

Menus show shortcuts beside their commands. Hover over a control below
the board to see its shortcut.

| Key | Action |
| --- | --- |
| Arrow keys | Move the board cursor |
| `Home` | Center the board cursor |
| `Space` or `Enter` | Play at the cursor when the board has focus |
| `P` | Pass in Go |
| `S` | Toggle score marks after a Go game |
| `Ctrl+R` | Open the resignation confirmation |
| `Ctrl+Z` | Undo and resume play |
| `Ctrl+S` on the board or in History | Save the full game as SGF |
| `Ctrl+O` | Load an SGF game |
| `Ctrl+H` | Open move history |
| `Up` or `Down` in the move list | Review the previous or next move |
| `Home` or `End` in the move list | Show the starting or latest position |
| `Ctrl+C` in History | Copy moves |
| `Ctrl+N` | Open New game |
| `Ctrl+Shift+N` | Restart with the same settings |
| `Ctrl+Q` | Quit QtGo |
| `C` | Toggle coordinates |
| `Tab` or `Shift+Tab` | Move between controls |
| `Space` on a section in Go setup | Expand or collapse the section |
| `Enter` in New game | Start with the selected settings |
| `Esc` in a dialog | Cancel and return to the game |
| `Alt+G` | Open the Game menu |
| `Alt+V` | Open the View menu |
| `Alt+H` | Open the Help menu |

### Go

Choose a 9x9, 13x13 or 19x19 board in **Game → New game**.
Expand **Advanced rules** to change **Ko** and **Komi**. Their values
remain visible when you collapse the section. Expand **About these rules**
for an explanation of your current setup.

- **Ruleset** determines scoring. Japanese rules (default) count territory
  and prisoners. Chinese rules count territory and living stones. Select
  either ruleset again to restore its default ko and komi.
- **Ko** limits repeated positions. Japanese rules default to Simple ko
  and Chinese rules to Positional superko. See the [ko options](docs/FAQ.md#what-do-the-ko-options-mean).
- **Handicap** places 2–9 black stones before White plays first. With
  **None** (default), Black plays first on an empty board.
- **Komi** adjusts White’s score. It defaults to 6.5 under Japanese rules
  and 7.5 under Chinese rules, or 0.5 with a handicap. QtGo saves the
  ko and komi from your last Go setup.
- **GNU Go level** sets the computer’s strength from 0 to 10 (default 5).
  Check **GNU Go never resigns** to play out a game even when the engine
  expects to lose. Both options appear only against the computer.

Choose **Pass** to skip your turn. Two consecutive passes end the game
and show the result, rules and komi.

#### Reviewing the score

Black and white squares show each player's territory. A red x marks a
dead stone. The stones stay on the board so you can compare the score
with the position. Toggle **Score marks** below the board or in the
**View** menu. Both controls appear only when there are marks to display.

Choose **Undo and resume** to continue playing.

![Go result with territory squares and the Score marks control](docs/screenshots/score.jpg)

### Gomoku

![Gomoku game](docs/screenshots/gomoku.jpg)

Choose a 15x15 (default) or 19x19 board. Five consecutive stones
horizontally, vertically or diagonally win. **Variant** controls what
happens when either player makes a line of six or more stones.

- **Freestyle** — the longer line wins too.
- **Standard** (default) — the move is legal. Only a line of exactly five wins.
- **Forbidden overlines** — the player must choose another move.

If the next player has no legal move, the game is a draw.
Gomoku uses a built-in opponent and works without GNU Go.

## Help

Choose **Help → About** to check the QtGo and Qt versions. Select **QtGo on GitHub**
to open the project repository or right-click the link to copy its URL.
For bug reports, choose **Copy system info** and paste the details
into the issue.

See the [FAQ](docs/FAQ.md) for game rules and common questions, the
[accessibility guide](docs/ACCESSIBILITY.md) for keyboard play, or
[support](docs/SUPPORT.md) for troubleshooting and bug reports.

For release history, see the [changelog](CHANGELOG.md).

## Contributing

See the [contributing guide](docs/CONTRIBUTING.md) for how to report
bugs, run tests and submit changes. The [architecture guide](docs/ARCHITECTURE.md)
traces a move from the board to each game engine. See
[packaging](docs/CONTRIBUTING.md#packaging) to rebuild the Arch package
after local changes.

## License

QtGo is released under the [ISC license](LICENSE). See [AUTHORS](AUTHORS) for credits.
Citation details are in [CITATION.cff](CITATION.cff).
