# Getting help with QtGo

See the [README](../README.md) for installation and the [User Manual](MANUAL.md)
for game settings and shortcuts. Press `F1` from the board for the offline manual. The [accessibility guide](ACCESSIBILITY.md) covers keyboard play.

## Why is Go disabled?

Both single-player and two-player Go require GNU Go. Run `gnugo --version`
to check that it is on your `PATH`.

- On Arch Linux, run `sudo pacman -S --needed gnugo`.
- On Ubuntu, run `sudo apt install gnugo`. If the executable is in
  `/usr/games` and the shell cannot find it, run
  `export PATH="$PATH:/usr/games"` and launch QtGo from that terminal.

Reopen **Game → New game** after installing GNU Go. If you changed `PATH`,
restart QtGo from the updated environment. Gomoku works without GNU Go.

## Where are the game and display controls?

Open **Game** (`Alt+G`) for New game, Restart, Load, Save, Resign and
Quit. Open **View** (`Alt+V`) for Coordinates and History. Score marks
appear there after two passes or a resignation when marks are available.
In **New game**, choose a one-player option to see **Gomoku level** or
**GNU Go level**.
Only Go offers **GNU Go never resigns**.

## Why are the estimate or score marks missing after resignation?

If GNU Go cannot estimate the position in time, the win by resignation
still stands. The score can appear without marks if GNU Go cannot supply
the territory or dead stone lists. On an empty board, the estimate uses
komi alone. Save and reopen the finished game to request a fresh estimate.

## Why can't I see the points table or its totals?

After a Go game, press `D` to open **Score details**. The move count
and game settings are always available. On a nonempty board, QtGo
needs territory and dead stone information from GNU Go or the saved
game to show the points table. If those marks are missing or invalid,
QtGo omits the table.

Incomplete marks in a saved game can give a different margin from
the saved score. After a resignation, GNU Go can also estimate a
different lead from the one implied by its marks. In either case,
QtGo hides the totals and keeps the original result.

## Why did QtGo keep my game open?

When QtGo asks to save before leaving a game, **Cancel** or `Esc` stops
the action. If you choose **Save** and cancel the file dialog or the
write fails, the game also stays open. Try saving again in a writable
folder. Choose **Discard** or **Resign without saving** only if you want
to continue without saving.

If you are loading another game, save your current game under a different
name. QtGo prevents you from overwriting the file you selected to load.

If the computer plays while you choose a file, the saved game includes
the moves up to when the file dialog opened. QtGo asks again if the new
move still needs saving.

## Why won't my game load?

Use **Game → Load** or `Ctrl+O` to open a saved SGF file.
For Go, [check that GNU Go is available](#why-is-go-disabled).

QtGo reads SGF FF[4] games with supported rules and board sizes.

- Go supports 9×9, 13×13 and 19×19, Japanese or Chinese rules and
  GNU Go’s fixed handicap placements.
- Gomoku supports 15×15 and 19×19 with Standard, Freestyle or Forbidden
  overlines rules.

QtGo follows the first branch of the first game. It reports skipped
details such as other games, variations, annotations and player names.
Save under a new name to preserve those details in the original file.
**Saved score** identifies a Go score read from the file. QtGo skips
territory and dead stone marks that conflict with the final position.
If QtGo can’t replay the moves or reproduce the setup, it explains the
problem and keeps the current game open.

QtGo saves and loads up to 1,000 moves per game, including passes and
resignations. Files are limited to 1 MiB and 128 levels of variation nesting.

## Why can't I resume from History?

**Resume from here** is available only when you select a position before
the latest move. Choose **Previous** to step back or **First** to select
the starting position. If the game has no moves, there is no earlier
position.

For Go, QtGo starts a new GNU Go process to replay the moves. If you
cancel or the replay fails, QtGo keeps the current game. If the engine
won't start, [check your GNU Go installation](#why-is-go-disabled).

## How do I reset all preferences?

Open **Game → New game** (`Ctrl+N`) and choose **Restore defaults**. Review
the settings and choose **Start** to replace the current game. This
resets both games and hides coordinates. The window size and position
reset on the next launch unless you move or resize the window first.
**Cancel** keeps your game and preferences.

## Still need help?

Search [existing issues](https://github.com/nirogu/qtgo/issues) first.
To report a bug or suggest a feature, choose **Help → Report issue**
or [open an issue](https://github.com/nirogu/qtgo/issues/new/choose).
For bugs, choose **Help → About → Copy system info** and paste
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
