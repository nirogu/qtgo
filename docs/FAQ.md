# QtGo FAQ

## Why does QtGo open in Gomoku instead of Go?

QtGo starts in Gomoku when it cannot find GNU Go. Even with two human
players, Go uses the engine to check moves and calculate the final score.
Follow the [GNU Go setup instructions](SUPPORT.md#why-is-go-disabled),
then reopen **New game**. Gomoku works on its own.

## How do I play with a friend?

Open **New game** with `Ctrl+N`, choose two human players and take turns
on the same device. Use **Restart** (`Ctrl+Shift+N`) for a rematch with
the same settings.

## Why did White get the first turn?

In Go, a handicap places Black's stones before play begins. White then
moves first. Choose **None** for the handicap to start with an empty
board and Black to play.

## Why didn't six stones in a row win?

Standard Gomoku requires exactly five. A line of six or more is called
an overline. It wins in **Freestyle** and is illegal in **Forbidden
overlines**. Choose the variant in **New game**.

## Why does Undo sometimes remove two moves?

Against the computer, Undo takes back your last move and the computer's
reply, if it has played one. With two human players, Undo takes back
one move. A Go pass counts as a move. Resignation is final.

## How do I finish a Go game and see the score?

Choose **Pass** or press `P` on your turn. Once both players pass in
succession, GNU Go scores the game. If your opponent plays a stone
after your pass, play continues.

## How do I describe a move in a bug report?

Press `C` to show coordinates. Columns skip I and rows count up from
the bottom. List moves in order, for example Black D4, White E4,
Black D5. Include the board size, rules and any handicap. See
[Getting help](SUPPORT.md) for where to send the report.
