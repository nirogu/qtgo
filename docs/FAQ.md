# QtGo FAQ

## Why does QtGo open in Gomoku instead of Go?

QtGo opens Gomoku if you chose it last time or if it cannot find GNU Go.
The automatic switch keeps your saved Go preference. Even with two human
players, Go uses the engine to check moves and calculate the final score.
If you already have GNU Go, open **Game -> New game** and choose
**Locate GNU Go...** to select it. Otherwise, follow the [GNU Go setup instructions](SUPPORT.md#why-is-go-disabled),
then reopen **Game -> New game**. Gomoku works on its own.

## How do I play with a friend?

Open **New game** with `Ctrl+N`, choose two human players and take turns
on the same device. Use **Game -> Restart** (`Ctrl+Shift+N`) for a rematch
with the same settings.

## Why did White get the first turn?

In Go, a handicap places Black's stones before play begins. White then
moves first. Choose **None** for the handicap to start with an empty
board and Black to play.

## How do I restore the default ko and komi?

In **New game**, select **Japanese** or **Chinese** under **Ruleset**,
even if it is already selected. This restores the default ko and the
komi for your handicap. Choose **Start** to save the new setup.
To reset all preferences while keeping your current game, choose
**Settings -> Restore defaults...**. See
[How do I reset all preferences?](SUPPORT.md#how-do-i-reset-all-preferences).

## What do the Ko options mean?

In **Game -> New game**, select Go and expand **Advanced rules** to
change **Ko**. Expand **About these rules** to see how the selected
option affects play.

- **Simple** prevents an immediate recapture that restores the previous board.
- **Positional superko** prevents playing a stone that recreates any earlier
  board position.
- **Situational superko** prevents a repeat only if the same player would
  also be next to move.
- **Disabled** allows repeated positions, including immediate recaptures.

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

## How do I finish a Go game and see the score?

Choose **Pass** or press `P` on your turn. Once both players pass in
succession, QtGo shows the score. If your opponent plays a stone
after your pass, play continues.

## Why does the estimated score favor the player who resigned?

Resigning gives the other player the win immediately. GNU Go estimates
the lead on the board as it stood when play stopped. Groups may still
be in danger and territory may change hands. The estimate and marks
can help you review the position. Only the win by resignation appears
in the game record.

## How do I review the score or continue playing?

Choose **Score details** or press `D` to review the move count, rules,
komi, handicap and computer level. The panel also shows the estimate
after resignation and a breakdown of each player's points when available.
Use `Page Down` and `Page Up` to scroll through the panel.

Under Japanese rules, **Captures** counts stones removed during play.
**Dead opposing stones** counts prisoners still on the board. Their
intersections also count as territory. Under Chinese rules the table
counts territory and living stones. Both rulesets apply komi to White.

Choose **Undo and resume** or press `Ctrl+Z` to take back the last
pass or resignation and continue playing. If the computer ended the
game in reply to your move, this also takes back your move.

## Can I review a game without undoing moves?

Open **History** (`Ctrl+H`) and select any move.
**First** shows the opening setup. **Last** shows the latest position.
Press `Tab` from the move list to explore the board with the arrow keys.
Press `End` on the board to jump to the stone played in the selected move.
Press `Shift+Tab` to return to the selected move.
Close the dialog to return to the latest position.

## Can I try a different move in a finished game?

Yes. Open **History** and select the position just before the move you
want to change. For example, to replace move 12, select move 11. Choose
**First** to change the opening move. If you want to keep the original
game, press `Ctrl+S` before continuing.

Choose **Resume from here** and confirm. QtGo discards the later moves
and the result. If it's the computer's turn, it plays automatically.
You can also do this during a game.

## How do I continue a game later?

Choose **Game -> Save** (`Ctrl+S`) during play or **Save** when QtGo asks
before you leave an unfinished game. QtGo skips the save prompt if the
game is unchanged since the last save or load, the board has no moves
or only the computer has played its opening move. **Save and resign**
saves the position before resignation. Save a finished game manually
if you want to keep the result.

Use **Game -> Load** (`Ctrl+O`) to open the `.sgf` file. If you saved
while the computer was thinking, it takes its turn when you load the game.
You can also reopen a finished game to review it. If GNU Go stops
unexpectedly, you can still save the moves shown in **History**.

In **History**, `Ctrl+S` saves the same full game, even when you are
reviewing an earlier move. QtGo stores computer settings and dead stone
marks in extra SGF properties. Other viewers may remove them when
saving edits, so keep the original file if you want to resume in QtGo.

## How do I describe a move in a bug report?

First choose **Help -> About -> Copy system info** and paste the
details into the issue. Then open **History**, choose **Copy moves** and
paste the record separately.
It includes the setup, all moves still in the game and the result if
available. Mention the move number and what went wrong. If QtGo rejected
a move, add its coordinates yourself. Press `C` on the main board to
show labels. See [Getting help](SUPPORT.md) for where to send the report.
