# Getting help with QtGo

[Windows and macOS](../README.md#windows-and-macos) | [Linux](../README.md#install-on-linux-x86-64) |
[Keyboard shortcuts](MANUAL.md#keyboard-shortcuts) |
[Accessibility](ACCESSIBILITY.md) | [Report a problem](#still-need-help)

## Why is Go disabled?

Windows, macOS and Flatpak releases include GNU Go. Choose
**Settings -> GNU Go executable...**
and **Detect automatically** to use it. Windows and macOS check beside
the application executable before searching `PATH`.
To run a custom executable from
your system, use a native QtGo package.

Both single-player and two-player Go require GNU Go. On Linux, automatic
detection checks `PATH`, then `/usr/games` and `/usr/local/games`.

If you have GNU Go, open **Settings -> GNU Go executable...** and choose
**Browse...**. Select the trusted executable itself, such as `/usr/games/gnugo`.
Choose **OK** when the version appears. If verification fails, check
that you have permission to run the selected file.

If the file moves, select it again or choose **Detect automatically**.
A saved path takes priority even when the file is missing.

You can also install GNU Go with your package manager.

- On Arch Linux, run `sudo pacman -S --needed gnugo`.
- On Fedora, run `sudo dnf install gnugo`.
- On Debian or Ubuntu, run `sudo apt install gnugo`.

Reopen **Game -> New game** after installing GNU Go. Gomoku works without it.

## What if GNU Go stops responding?

Save the game before closing QtGo. If the engine has stopped, you can
still save the moves shown in **History**. [Check the GNU Go path](#why-is-go-disabled),
then reopen the saved file with **Game -> Load**. If the problem recurs,
[report it](#still-need-help) with the move where play stopped.

## Why did play pause at 1,000 moves?

An unfinished Go game pauses at the move limit. Save a copy to keep
the full record, then choose **Undo** to continue from an earlier turn.

## Why can't I see the points table or its totals?

Open **Score details** after a Go game.

- **No table.** On a nonempty board, QtGo needs valid territory and
  dead stone marks from GNU Go or the saved file to count points.
- **Table without totals.** The marks give a different margin from the
  recorded score or resignation estimate. See [how points are counted](MANUAL.md#reviewing-the-score).

## Why won't my game load?

For Go, [check that GNU Go is available](#why-is-go-disabled).

QtGo reads SGF FF[4] games with supported [Go](MANUAL.md#go) or
[Gomoku](MANUAL.md#gomoku) rules and board sizes. Go handicap stones
must match GNU Go's fixed placements. Files can contain up to 1,000
moves per game (including passes and resignations) and be up to 1 MiB.

QtGo follows the first branch of the first game. It reports skipped
details such as other games, variations, annotations and player names.
Save under a new name to preserve those details in the original file.
**Saved score** identifies a Go score read from the file. QtGo skips
territory and dead stone marks that conflict with the final position.
If QtGo can't replay the moves or reproduce the setup, it explains the
problem and keeps the current game open.

## How do I reset all preferences?

Choose **Settings -> Restore defaults...**. This clears any custom
GNU Go path. [See which settings change](MANUAL.md#restoring-defaults).

## Still need help?

Search [existing issues](https://github.com/nirogu/qtgo/issues) first.
To report a bug or suggest a feature, choose **Help -> Report issue**
or [open an issue](https://github.com/nirogu/qtgo/issues/new/choose).
For bugs, choose **Help -> About -> Copy system info** and paste
the details into the issue. This includes the QtGo, Qt and GNU Go versions,
operating system, CPU architecture and display platform. If QtGo won't open,
list the versions you know and your operating system. Include the installation
method, steps to reproduce, expected result and actual result.

For gameplay issues, choose **History -> Copy moves** before changing
games. Paste the record into the issue and identify the move number.
Rejected moves are absent from the record, so include their coordinates
from **View -> Coordinates**.

For keyboard or assistive technology issues, see
[reporting accessibility issues](ACCESSIBILITY.md#reporting-accessibility-issues).

Report vulnerabilities privately using the [security policy](SECURITY.md).
