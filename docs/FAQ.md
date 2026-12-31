# QtGo FAQ

## Why does QtGo open in Gomoku instead of Go?

QtGo opens Gomoku if you chose it last time or if it cannot find GNU Go.
Go needs GNU Go even with two human players. If GNU Go is missing,
QtGo keeps your saved Go preference. See [GNU Go setup](SUPPORT.md#why-is-go-disabled).

## Why didn't QtGo reopen my previous game?

QtGo remembers your settings and starts a fresh game on launch.
To continue later, [save the game](MANUAL.md#saving-and-loading-games)
before quitting and reopen the file with **Game -> Load**.

## Why did White get the first turn?

In Go, a handicap places Black's stones before play begins. White then
moves first. Choose **None** for the handicap to start with an empty
board and Black to play.

## How do I restore the default ko and komi?

In **New game**, select **Japanese** or **Chinese** under **Ruleset**,
even if it is already selected. This restores the default ko and the
komi for your handicap. Choose **Start** to save the new setup.
See [Go rules](MANUAL.md#go) for the differences between ko options.

## Why didn't six stones in a row win?

Standard Gomoku requires exactly five. A line of six or more is called
an overline. It wins in **Freestyle** and is illegal in **Forbidden
overlines**. Choose the variant in **New game**.

## Why does Undo sometimes remove two moves?

Against the computer, Undo takes back your last move and the computer's
reply, if it has played one. With two human players, Undo takes back
one move. The computer's opening move stays on the board.

Passes and resignations count as moves. If you resign, **Undo** gives
you the same turn back. If GNU Go resigns in reply to your move,
**Undo** takes back both moves.

## Why does the estimated score favor the player who resigned?

Resigning gives the other player the win immediately. GNU Go estimates
the lead on the board as it stood when play stopped. Groups may still
be in danger and territory may change hands. The estimate and marks
can help you review the position. Only the win by resignation appears
in the game record.

## Can I try a different move in a finished game?

Yes. Save a copy first. In **History**, select the position before
the move you want to change and choose **Resume from here**.
This [discards later moves and the result](MANUAL.md#continuing-from-an-earlier-move).

For other questions, see the [User Manual](MANUAL.md) or
[troubleshooting guide](SUPPORT.md).
