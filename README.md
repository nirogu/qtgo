# <img src="desktop/qtgo.svg" width="32" height="32" alt=""> QtGo

[![CI](https://github.com/nirogu/qtgo/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/nirogu/qtgo/actions/workflows/ci.yml)
[![Latest release](https://img.shields.io/github/v/release/nirogu/qtgo)](https://github.com/nirogu/qtgo/releases/latest)
[![License: ISC](https://img.shields.io/badge/license-ISC-blue)](LICENSE)

Play Go or Gomoku against the computer or take turns with a friend
on the same board. Review moves, try a different continuation and
save games in Smart Game Format (SGF).

![Go game](docs/screenshots/go.jpg)

- **Go** supports three board sizes, Japanese and Chinese rules, and
  handicap games. Both one- and two-player games require
  [GNU Go](https://github.com/nirogu/qtgo/blob/main/docs/SUPPORT.md#why-is-go-disabled).
- **Gomoku** includes five computer levels and three variants
  (Standard, Freestyle and Forbidden overlines).

[Linux release](#run-the-linux-release-x86-64) |
[Arch Linux](#install-on-arch-linux-x86_64) |
[Build from source](#build-from-source) |
[Playing QtGo](#playing-qtgo)

## Run the Linux release (x86-64)

Download the Linux archive and its `.sha256` file from
[Releases](https://github.com/nirogu/qtgo/releases). Check the release
notes for the target Ubuntu version. Install the Qt 6 Widgets and Multimedia runtime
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

## Build from source

Use a C++20 compiler, CMake 3.20 or newer, Ninja and the Qt 6 Widgets and Multimedia
development files (Qt 6.8 or newer). On Arch Linux, run
`sudo pacman -S --needed gcc cmake ninja qt6-base qt6-multimedia`.

From the project root, build and launch the optimized application.

```sh
cmake --preset release
cmake --build --preset release
./build/release/qtgo
```

See how to [install or remove a local build](docs/CONTRIBUTING.md#install-or-remove-a-local-build).

## Playing QtGo

In **Game -> New game**, choose **Play as Black**, **Play as White**
or **Two players**.
Click an intersection to play, or use the arrow keys and press `Space`.
Press `F1` for the offline manual.

Run `qtgo` to start a fresh game or `qtgo game.sgf` to open a saved game.
On Linux, you can also select QtGo from your file manager's **Open With** menu.

- [User Manual](docs/MANUAL.md) | [Keyboard shortcuts](docs/MANUAL.md#keyboard-shortcuts)
- [FAQ](docs/FAQ.md) | [Troubleshooting and support](docs/SUPPORT.md) | [Accessibility](docs/ACCESSIBILITY.md)

## Contributing

- [Contributing guide](docs/CONTRIBUTING.md) | [Architecture](docs/ARCHITECTURE.md)
- [Packaging](docs/CONTRIBUTING.md#packaging) | [Changelog](CHANGELOG.md)

## License

QtGo is released under the [ISC license](LICENSE). See [AUTHORS](AUTHORS) for credits.
Citation details are in [CITATION.cff](CITATION.cff).
