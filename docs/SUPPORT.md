# Getting help with QtGo

See the [README](../README.md) for installation, game settings and keyboard
shortcuts. The [accessibility guide](ACCESSIBILITY.md) covers keyboard play.

## Why is Go disabled?

Both single-player and two-player Go require GNU Go. Run `gnugo --version`
to check that it is on your `PATH`.

- On Arch Linux, run `sudo pacman -S --needed gnugo`.
- On Ubuntu, run `sudo apt install gnugo`. If the executable is in
  `/usr/games` and the shell cannot find it, run
  `export PATH="$PATH:/usr/games"` and launch QtGo from that terminal.

Reopen **New game** after installing GNU Go. If you changed `PATH`,
restart QtGo from the updated environment. Gomoku works without GNU Go.

## How do I reset all preferences?

Open **New game** (`Ctrl+N`) and choose **Restore defaults**. Review
the settings and choose **Start** to replace the current game. This
resets both games and hides coordinates. The window size and position
reset on the next launch unless you move or resize the window first.
**Cancel** keeps your game and preferences.

## Still need help?

Search [existing issues](https://github.com/nirogu/qtgo/issues) first.
If you find a bug or want to suggest a feature, [open an issue](https://github.com/nirogu/qtgo/issues/new/choose).
For bugs, include your QtGo version or commit, operating system, installation
method, steps to reproduce, expected result and actual result. For Go,
include the output of `gnugo --version`. For gameplay issues, open **History** (`Ctrl+H`) and
[copy the moves](FAQ.md#how-do-i-describe-a-move-in-a-bug-report) before
changing games. Paste the record into the issue and identify the move
where the problem occurred.

For keyboard or assistive technology issues, see
[reporting accessibility issues](ACCESSIBILITY.md#reporting-accessibility-issues).

Report vulnerabilities privately using the [security policy](SECURITY.md).
