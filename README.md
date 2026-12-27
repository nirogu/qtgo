# QtGo

[![CI](https://github.com/nirogu/qtgo/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/nirogu/qtgo/actions/workflows/ci.yml)
[![Latest release](https://img.shields.io/github/v/release/nirogu/qtgo)](https://github.com/nirogu/qtgo/releases/latest)
[![License: ISC](https://img.shields.io/badge/license-ISC-blue)](LICENSE)

Play Go or Gomoku against the computer or a friend with this desktop application.

Gomoku has a built-in opponent. Both single-player and two-player Go
require GNU Go (`gnugo` on your `PATH`).

![Go game](docs/screenshots/go.jpg)

## Install on Arch Linux (x86_64)

With `base-devel` installed, run the following as a regular user from the project root.

```sh
make dist
(cd arch && makepkg -Ccfsi)
```

Launch **QtGo** from the application menu or run `qtgo`.

The package lists GNU Go as an optional runtime dependency. Building
with the full test suite installs it as a test dependency.

## Build and run locally

Use a C++20 compiler, Make, pkg-config and Qt 6.4 or newer. On Arch Linux, run

```sh
sudo pacman -S --needed gcc make pkgconf qt6-base
make
./qtgo
```

To enable Go on Arch Linux, run `sudo pacman -S --needed gnugo`.
With GNU Go installed, run `make check-all` for the full test suite.
Without it, run `make check check-widgets`.

## Usage

QtGo starts a 19×19 Go game when it finds GNU Go. Otherwise it starts
a 15×15 Standard Gomoku game. In both cases you play Black against
the computer and move first.

QtGo checks for GNU Go each time you open **New game**. If Go is
disabled, install GNU Go and reopen the dialog.

Click an intersection to play. The mouse and arrow keys
both preview your stone on empty intersections and outline occupied
ones. The game checks whether the move is legal when you play it.
A dot marks the last move.

Use the **Coordinates** checkbox below the board to toggle labels in
either game. Columns skip I and rows count up from the bottom. The
setting lasts until you quit.

**New game** lets you switch to Gomoku, change settings or play with
another human. The dialog opens with your previous settings.

**Restart** starts a fresh game with the same settings, including player
colors and any handicap. If a game is in progress, QtGo asks before
discarding your moves. After a game ends, Restart starts play immediately.

**Undo** takes back one move in local play or your last move and any
computer reply. In either game, choose **Resign** on your turn to
concede. Once you confirm, you can’t undo the resignation.

![New game screen](docs/screenshots/new-game.jpg)

### Keyboard shortcuts

Hover over a button or the Coordinates checkbox to see its shortcut.

| Key | Action |
| --- | --- |
| Arrow keys | Move the board cursor |
| `Home` | Center the board cursor |
| `Space` or `Enter` | Play at the cursor when the board has focus |
| `P` | Pass in Go |
| `Ctrl+R` | Open the resignation confirmation |
| `Ctrl+Z` | Undo |
| `Ctrl+N` | Open New game |
| `Ctrl+Shift+N` | Restart with the same settings |
| `C` | Toggle coordinates |
| `Tab` or `Shift+Tab` | Move between controls |
| `Enter` in New game | Start with the selected settings |
| `Esc` in a dialog | Cancel and return to the game |

### Go

Choose a 9×9, 13×13 or 19×19 board, rules and komi. In either player
mode, choose a handicap of 2–9 stones to place Black’s stones before
White plays first. Choose **None** for an empty board with Black to
play.

Komi defaults to 6.5 under Japanese rules and 7.5 under Chinese rules.
With a handicap, both default to 0.5. QtGo remembers your adjustments
separately for even and handicap games under each ruleset until you
quit.

Choose **Pass** to skip your turn. Two consecutive passes end the game
and GNU Go calculates the score. Passes count as moves for Undo.

### Gomoku

![Gomoku game](docs/screenshots/gomoku.jpg)

Choose a 15×15 (default) or 19×19 board. Five consecutive stones
horizontally, vertically or diagonally win. **Variant** controls what
happens when either player makes a line of six or more stones.

- **Freestyle** — the longer line wins too.
- **Standard** (default) — the move is legal. Only a line of exactly five wins.
- **Forbidden overlines** — the player must choose another move.

If the next player has no legal move, the game is a draw.
Gomoku uses a built-in opponent and works without GNU Go.

## Help

See the [FAQ](docs/FAQ.md) for game rules and common questions, the
[accessibility guide](docs/ACCESSIBILITY.md) for keyboard play, or
[support](docs/SUPPORT.md) for troubleshooting and bug reports.

## Cleanup

Run `make clean` to remove the application and test executables. Run
`make distclean` to also remove all local package versions, source
archives and makepkg working directories under `arch/`. The PKGBUILD
is preserved.

## Repackage local changes

After editing packaged files, regenerate the source archive with GNU tar
and update its checksum with `updpkgsums` from `pacman-contrib`.

```sh
make dist
(cd arch && updpkgsums && makepkg -Ccf)
```

Keep the updated `arch/PKGBUILD` with the source changes.

## Contributing

See the [contributing guide](docs/CONTRIBUTING.md) for how to report
bugs, run tests and submit changes. The [architecture guide](docs/ARCHITECTURE.md)
traces a move from the board to each game engine.

## License

QtGo is released under the [ISC license](LICENSE). See [AUTHORS](AUTHORS) for credits.
