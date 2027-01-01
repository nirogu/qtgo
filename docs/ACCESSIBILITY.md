# Accessibility

[Keyboard shortcuts](MANUAL.md#keyboard-shortcuts) |
[Screen reader support](#explore-the-board-with-a-screen-reader) |
[Report a barrier](#reporting-accessibility-issues)

## Play with the keyboard

In **New game**, use `Tab` and `Shift+Tab` to move between settings and
the arrow keys to change a selection. Press `Space` to expand **Advanced
rules** or **About these rules**. **Start** puts focus on the board.

A black-and-white square marks the cursor. Move with the arrow keys
and press `Space` or `Enter` to play. You can keep exploring while the
computer thinks and after the game ends. If focus moves to a button,
use `Tab` or `Shift+Tab` to return to the board.

With **Score details** open, use `Page Down` and `Page Up` to scroll.
The arrow keys still move the board cursor.

On Windows and Linux, in **Settings -> GNU Go executable...**, press `Alt+B` to browse for
a file or `Alt+A` for automatic detection.

### Reviewing moves

Open **History** with `Ctrl+H` or `Command+Shift+H` on macOS. Focus starts on the latest entry.
Use `Up` and `Down` to hear each move. Press `Tab` to explore the
read-only board and `End` to locate the selected move. Press
`Shift+Tab` to return to the list. The board cursor stays on the same
intersection across moves. Saving keeps your place in the list.

### Searching the manual

Press `F1` from the board, then `Ctrl+F` or `Command+F` on macOS. Enter a search term and
press `Enter` to hear each match in context. Focus stays in the search
field. QtGo announces when the search wraps around or finds no matches.

## Explore the board with a screen reader

Focus the main board and use the arrow keys to explore one intersection
at a time. The board's accessible name gives the game and size. Its
description gives the coordinates and contents of the current intersection,
plus whose turn it is when you can play. For example, after Black plays
in the center of a 19 by 19 board, the description reads "K10, black
stone, last move. White to play".

Coordinates are available even when labels are hidden. Columns skip I,
and rows count up from the bottom. The description also identifies
points on a winning line in Gomoku. In Go, turn on **Score marks** with
`S` when available to include territory and dead stones.

QtGo requests a short announcement when you
move the keyboard cursor. For example, pressing Right from K10 on an
empty board gives "L10, empty". Moving the mouse updates the description
without requesting speech.

## Follow moves with a screen reader

The status below the board includes an accessible description of the
latest move or attempted placement. QtGo also
requests announcements for both players, including the computer. You
can leave the cursor in place and follow play elsewhere on the board.

- A placement gives the color and coordinate, any captures and the next
  turn or result. For example, "Black played C1, capturing 2 stones.
  White to play".
- A rejected move identifies the intersection and explains whether it
  was occupied, illegal in Go or would make a forbidden overline in Gomoku.
- QtGo reports passes, resignations, how many moves Undo removed, when
  the computer is thinking and the game result.

Press `End` on the board to jump to the last move and hear its coordinates
and stone color. Press `End` again to repeat the description. If no one
has played yet or the last move was a pass or a resignation, QtGo
announces that instead and leaves the cursor in place.

Loading a game or resuming from History gives the current status without
announcing each earlier move.

After a Go game, press `D` or activate **Score details** to hear the move
count, settings and available scoring information. QtGo reads Black's
value first in each category. It identifies estimates after resignation
and explains when totals are hidden. Press `D` to close the panel and
again to repeat the announcement.

## Known limitations

Automatic speech depends on the platform and screen reader. We verified
the text generated for speech with Orca 51.2.

## Reporting accessibility issues

[Open a GitHub issue](https://github.com/nirogu/qtgo/issues/new/choose) to
report a barrier or ask for help. Tell us what you were trying to do,
what you expected and what happened. Share any of these details
that you have.

- Steps to reproduce the problem, or a link to the affected documentation.
- Your operating system and QtGo version or commit.
- The game, board size and input method, or your browser for a web page.
- Any assistive technology you used and what it announced or displayed.

Screenshots and recordings are optional. You do not need to disclose
a disability.

Tell us whether the barrier stopped you, required a workaround or made
the task harder. The maintainer uses this information to prioritize
reports and posts updates and available workarounds in the issue.

## Contributor expectations

See the [accessibility checklist](CONTRIBUTING.md#accessibility-checklist)
for testing changes to controls and reporting results.
