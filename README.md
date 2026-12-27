# QtGo

Play Go or Gomoku against the computer or a friend with this desktop application.

![Go game](docs/screenshots/go.jpg)

## Install on Arch Linux (x86_64)

With `base-devel` installed, run the following as a regular user from the project root.

```sh
make dist
(cd arch && makepkg -Ccfsi)
```

Launch **QtGo** from the application menu or run `qtgo`.

## Build and run locally

Use a C++20 compiler, Make, pkg-config and Qt 6.4 or newer. On Arch Linux, run

```sh
sudo pacman -S --needed gcc make pkgconf qt6-base gnugo
make
make check-all
./qtgo
```

## Usage

QtGo starts a 19×19 Go game with you as Black against GNU Go. Black
moves first. Click an intersection or use the arrow keys and Space or
Enter. The mouse and arrow keys both preview your stone on empty
intersections and outline occupied ones. The game checks whether the
move is legal when you play it. A dot marks the last move.

Use the **Coordinates** checkbox below the board or press **C** to toggle
labels in either game. Columns skip I and rows count up from the bottom.
The setting lasts until you quit.

**New game** (Ctrl+N) lets you switch to Gomoku, change settings or play
with another human. Press Enter to start with the previous settings or
Escape to keep playing.

In either game, choose **Resign** on your turn to concede. Once you
confirm, the game ends and you can’t undo the resignation.

![New game screen](docs/screenshots/new-game.jpg)

### Go

Choose a 9×9, 13×13 or 19×19 board, rules and komi. In either player
mode, choose a handicap of 2–9 stones to place Black’s stones before
White plays first. Choose **None** for an empty board with Black to
play.

Komi defaults to 6.5 under Japanese rules and 7.5 under Chinese rules.
With a handicap, both default to 0.5. QtGo remembers your adjustments
separately for even and handicap games under each ruleset until you
quit.

**Undo** (Ctrl+Z) takes back one move in local play or your last move
and the computer’s reply. Passes count as moves.

### Gomoku

![Gomoku game](docs/screenshots/gomoku.jpg)

Choose a 15×15 (default) or 19×19 board. Five consecutive stones
horizontally, vertically or diagonally win. **Variant** controls what
happens when either player makes a line of six or more stones.

- **Freestyle** — the longer line wins too.
- **Standard** (default) — the move is legal. Only a line of exactly five wins.
- **Forbidden overlines** — the player must choose another move.

If the next player has no legal move, the game is a draw. **Undo**
(Ctrl+Z) takes back one local move or your move and any computer reply.
Gomoku uses a built-in opponent and works without GNU Go.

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
bugs, run tests and submit changes.

## License

This project is released under the [ISC license](LICENSE).
