# Getting help with QtGo

See the [README](../README.md) for installation, game settings and keyboard
shortcuts. The [accessibility guide](ACCESSIBILITY.md) covers keyboard play.

## Why is Go disabled?

Both single-player and two-player Go require GNU Go. Run `gnugo --version`
to check that it is on your PATH. On Arch Linux, install it with
`sudo pacman -S --needed gnugo`. Reopen **New game** to check again.
Gomoku works without GNU Go.

## Still need help?

Search [existing issues](https://github.com/nirogu/qtgo/issues) first.
If you find a bug or want to suggest a feature, [open an issue](https://github.com/nirogu/qtgo/issues/new/choose).
For bugs, include your QtGo version, operating system and steps to reproduce
the problem. For a disputed move, enable **Coordinates** and list the moves
in order.

Report vulnerabilities privately using the [security policy](SECURITY.md).
