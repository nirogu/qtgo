# Getting help with QtGo

See the [README](../README.md) for installation and the [User Manual](MANUAL.md)
for game settings and shortcuts. Press `F1` from the board for the offline manual. The [accessibility guide](ACCESSIBILITY.md) covers keyboard play and
[screen reader support](ACCESSIBILITY.md#explore-the-board-with-a-screen-reader).

## Why is Go disabled?

Both single-player and two-player Go require GNU Go. QtGo normally looks
for `gnugo` on its `PATH`, which may differ from your terminal's.

If you have GNU Go, open **Settings -> GNU Go executable...** and choose
**Browse...**. Select the trusted executable itself, such as `/usr/games/gnugo`.
QtGo runs `--version` to check it. If verification fails, check that you
selected an executable file with permission to run, rather than an archive
or source folder. Choose **OK** when the version appears.

If the file moves, select it again or choose **Detect automatically (PATH)**.
A saved path takes priority even when the file is missing.

You can also install GNU Go with your package manager.

- On Arch Linux, run `sudo pacman -S --needed gnugo`.
- On Ubuntu, run `sudo apt install gnugo`. If the executable is in
  `/usr/games` and the shell cannot find it, run
  `export PATH="$PATH:/usr/games"` and launch QtGo from that terminal.

Reopen **Game -> New game** after installing GNU Go. If you changed `PATH`,
restart QtGo from the updated environment. Gomoku works without GNU Go.

## Where are the game and display controls?

Open **Game** (`Alt+G`) for New game, Restart, Load, Save, Resign and
Quit. Open **View** (`Alt+V`) for Coordinates, History, Board theme
and Stone style. Score marks appear there after two passes or a
resignation when marks are available.
Open **Settings** (`Alt+S`) to choose GNU Go or restore defaults.
In **New game**, choose a one-player option to see **Gomoku level** or
**GNU Go level**.
Only Go offers **GNU Go never resigns**.

## Why can't I see the points table or its totals?

After a Go game, press `D` to open **Score details**. The move count
and game settings are always available. On a nonempty board, QtGo
needs territory and dead stone information from GNU Go or the saved
game to show the points table. If those marks are missing or invalid,
QtGo omits the table.

## Why won't my game load?

Use **Game -> Load** or `Ctrl+O` to open a saved SGF file.
For Go, [check that GNU Go is available](#why-is-go-disabled).

QtGo reads SGF FF[4] games with supported rules and board sizes.

- Go supports 9x9, 13x13 and 19x19, Japanese or Chinese rules and
  GNU Go's fixed handicap placements.
- Gomoku supports 15x15 and 19x19 with Standard, Freestyle or Forbidden
  overlines rules.

QtGo follows the first branch of the first game. It reports skipped
details such as other games, variations, annotations and player names.
Save under a new name to preserve those details in the original file.
**Saved score** identifies a Go score read from the file. QtGo skips
territory and dead stone marks that conflict with the final position.
If QtGo can't replay the moves or reproduce the setup, it explains the
problem and keeps the current game open.

QtGo saves and loads up to 1,000 moves per game, including passes and
resignations. Files are limited to 1 MiB and 128 levels of variation nesting.

## How do I reset all preferences?

Choose **Settings -> Restore defaults...** and confirm with **Restore defaults**.
QtGo hides coordinates and switches to Honey with Shaded stones immediately.
The next time you open **New game**, both games have their default
options. Your current game continues with the same rules and players.
The window size and position reset on
the next launch unless you move or resize the window first. **Cancel**
keeps all preferences unchanged.

## Still need help?

Search [existing issues](https://github.com/nirogu/qtgo/issues) first.
To report a bug or suggest a feature, choose **Help -> Report issue**
or [open an issue](https://github.com/nirogu/qtgo/issues/new/choose).
For bugs, choose **Help -> About -> Copy system info** and paste
the details into the issue. This includes the QtGo, Qt and GNU Go versions,
operating system, CPU architecture and display platform. If QtGo won't open,
list the versions you know and your operating system. Include the installation
method, steps to reproduce, expected result and actual result.

For gameplay issues, open **History** (`Ctrl+H`) and
[copy the moves](FAQ.md#how-do-i-describe-a-move-in-a-bug-report) before
changing games. Paste the record into the issue and identify the move
where the problem occurred.

For keyboard or assistive technology issues, see
[reporting accessibility issues](ACCESSIBILITY.md#reporting-accessibility-issues).

Report vulnerabilities privately using the [security policy](SECURITY.md).
