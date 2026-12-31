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

[Install on Linux](#install-on-linux-x86-64) |
[Build from source](#build-from-source) |
[Playing QtGo](#playing-qtgo)

## Install on Linux (x86-64)

Download the [latest release](https://github.com/nirogu/qtgo/releases/latest) for your system.
Run the matching command in your download directory, replacing `FILE` with
the downloaded filename.

| System | Package | Install |
| --- | --- | --- |
| Linux with Flatpak | `.flatpak` | `flatpak install --user ./FILE` |
| Debian 13 | `debian13` DEB | `sudo apt install ./FILE` |
| Ubuntu 26.04 | `ubuntu26.04` DEB | `sudo apt install ./FILE` |
| Fedora 44 | `.fc44.x86_64.rpm` | `sudo dnf install ./FILE` |
| Arch Linux | `.pkg.tar.zst` | `sudo pacman -U ./FILE` |

Launch **QtGo** from the application menu. Flatpak includes GNU Go.
For other packages, [install or select GNU Go](docs/SUPPORT.md#why-is-go-disabled)
if Go is disabled.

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

With a native installation, run `qtgo` to start a fresh game or `qtgo game.sgf`
to open a saved game.
On Linux, you can also select QtGo from your file manager's **Open With** menu.

- [User Manual](docs/MANUAL.md) | [Keyboard shortcuts](docs/MANUAL.md#keyboard-shortcuts)
- [FAQ](docs/FAQ.md) | [Troubleshooting and support](docs/SUPPORT.md) | [Accessibility](docs/ACCESSIBILITY.md)

## Contributing

- [Contributing guide](docs/CONTRIBUTING.md) | [Architecture](docs/ARCHITECTURE.md)
- [Packaging](docs/CONTRIBUTING.md#packaging) | [Changelog](CHANGELOG.md)

## License

QtGo is released under the [ISC license](LICENSE). See [AUTHORS](AUTHORS) for credits.
Citation details are in [CITATION.cff](CITATION.cff).
