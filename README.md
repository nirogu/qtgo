# <img src="desktop/qtgo.svg" width="32" height="32" alt=""> QtGo

[![CI](https://github.com/nirogu/qtgo/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/nirogu/qtgo/actions/workflows/ci.yml)
[![Latest release](https://img.shields.io/github/v/release/nirogu/qtgo)](https://github.com/nirogu/qtgo/releases/latest)
[![License: ISC](https://img.shields.io/badge/license-ISC-blue)](LICENSE)

Play Go or Gomoku against the computer or take turns with a friend
on the same board, with this desktop application.

![Go game](docs/screenshots/go.jpg)

- **Go:** Choose a 9x9, 13x13 or 19x19 board, Japanese or Chinese rules,
  handicap and computer strength. After two passes or a resignation,
  press `D` for **Score details** to review game settings, moves played
  and each player's points when available.
- **Gomoku:** Choose a 15x15 or 19x19 board and one of five computer levels,
  Beginner to Expert. Play Standard, Freestyle or Forbidden overlines.
- **Game review and replay:** Step through moves, try a different continuation
  and save or load games in Smart Game Format (SGF).
- **Keyboard play:** Use the arrow keys to move the cursor and
  press `Space` to play. You can still explore the board after the game ends.

Gomoku has a built-in opponent. Both single-player and two-player Go
require [GNU Go](https://github.com/nirogu/qtgo/blob/main/docs/SUPPORT.md#why-is-go-disabled).
QtGo looks for `gnugo` on your `PATH` by default. If it's installed elsewhere,
choose **Settings -> GNU Go executable...** or **Locate GNU Go...** in **New game**.

## Getting started

Choose **Game -> New game** to select a game, rules and players.
Click an intersection to play, or use the arrow keys and press `Space`.

Choose **View -> Board theme** for Honey, Maple, Walnut or Slate and
**View -> Stone style** for Shaded or Flat stones. QtGo remembers your
choices for both games and move history.

Choose **Settings -> Restore defaults...** to reset preferences without
ending the current game.

Read the **[User Manual](docs/MANUAL.md)** for game settings, scoring,
move history and keyboard shortcuts. Open it offline with **Help -> User
Manual** or `F1`. Press `Ctrl+F` to search and `Enter` to step through
matches.

### Command line

Run `qtgo` to start a fresh game with your saved settings or
`qtgo game.sgf` to open a saved game. Quote paths with spaces, for
example `qtgo "my game.sgf"`. On Linux, you can also choose QtGo
from your file manager's **Open With** menu for SGF files.

Use `qtgo --help` (`-h`) for usage or `qtgo --version` (`-v`) for the
version. Both work without a display or GNU Go.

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

The archive includes the executable, license and README. For linked
documents, see the [online README](https://github.com/nirogu/qtgo#readme).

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
development files (Qt 6.8 or newer). On Arch Linux, run
`sudo pacman -S --needed gcc cmake ninja qt6-base`.

From the project root, build and launch the optimized application.

```sh
cmake --preset release
cmake --build --preset release
./build/release/qtgo
```

To enable Go on Arch Linux, run `sudo pacman -S --needed gnugo`.
See the contributing guide to [install or remove a local build](docs/CONTRIBUTING.md#install-or-remove-a-local-build)
or [build and run tests](docs/CONTRIBUTING.md#build-and-test).

## Documentation

- [User Manual](docs/MANUAL.md) - [FAQ](docs/FAQ.md) - [Accessibility](docs/ACCESSIBILITY.md)
- [Support and troubleshooting](docs/SUPPORT.md) - [Changelog](CHANGELOG.md)
- [Contributing](docs/CONTRIBUTING.md) - [Architecture](docs/ARCHITECTURE.md) - [Packaging](docs/CONTRIBUTING.md#packaging)

## License

QtGo is released under the [ISC license](LICENSE). See [AUTHORS](AUTHORS) for credits.
Citation details are in [CITATION.cff](CITATION.cff).
