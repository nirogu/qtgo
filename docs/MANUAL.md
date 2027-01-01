# QtGo User Manual

Open **Help -> User Manual** or press `F1` from the board. Choose a topic
from the list or press `Ctrl+F` to search. Press `Enter` to find the next
match and `Esc` to close the manual.

## Getting started

Choose **Game -> New game** to switch games, change rules or choose
your color against the computer. Select **Two players** to take turns
on the same board. **Start** replaces the current game and saves your
settings. **Game -> Restart** starts over with the same settings.

On first launch, you play Black against the computer on a 19x19 Go
board if GNU Go is available, or a 15x15 Standard Gomoku board otherwise.
Later launches start a fresh game with your last settings. To continue
a game later, save it and open the file with **Game -> Load**.

### Enabling Go

Windows, macOS and Flatpak releases include GNU Go. Choose **Detect
automatically** to use it. Go needs GNU Go even with two human players.
If Go is disabled on a native Linux installation, install
GNU Go and reopen **New game**, or choose **Locate GNU Go...** and
**Browse...** to select a trusted executable. Choose **OK** when the
version appears. QtGo keeps the path even if you cancel **New game**.

Use **Settings -> GNU Go executable...** to change the path or return to
**Detect automatically**. Changes apply the next time you start,
restart, load or resume a Go game. If GNU Go is missing, QtGo opens
Gomoku without changing your saved game choice.

![New game settings](screenshots/new-game.jpg)

## Playing a game

Click an intersection to play, or move with the arrow keys and press
`Space` or `Enter`. A black-and-white square marks the cursor for both
mouse and keyboard. On your turn, a translucent stone inside the square
previews your move on an empty intersection. You can still move the
cursor while the computer thinks and after the game ends.

A dot marks the last stone played. Press `End` to find it. If the last
move was a pass or resignation, the cursor stays in place.

The status below the board shows whose turn it is or the final result.
Choose **Game -> Resign** on your turn to give your opponent the win.

**Undo** takes back one move in a two-player game. Against the computer,
it takes back your last move and any reply, cancelling a pending reply.
The computer's opening move stays on the board. Passes and resignations
count as moves.

### Changing the board appearance

Under **View**, choose **Board theme** for the board color and **Stone
style** for shaded or flat stones. Both apply to History too. Turn on
**Coordinates** to show labels. Columns skip I and rows count up from
the bottom. QtGo remembers these choices between sessions.

## Go

Surround more territory than your opponent while keeping your stones
alive. Stones of the same color touching horizontally or vertically
form a group. Empty intersections directly beside a stone or group are
its liberties. Fill the last liberty of an opposing group to capture it.

Choose a 9x9, 13x13 or 19x19 board in **Game -> New game**.
Expand **Advanced rules** to change **Ko** and **Komi**, or **About
these rules** to read about your setup.

- **Ruleset** determines scoring. Japanese rules (default) count territory
  and prisoners. Chinese rules count territory and living stones. Select
  either ruleset again to restore its default ko and komi.
- **Ko** limits repeated positions. Japanese rules default to Simple ko
  and Chinese rules to Positional superko. Simple ko prevents an immediate
  recapture that restores the previous board. Positional superko forbids
  recreating any earlier board by placing a stone. Situational superko
  forbids a repeat only if the same player would also be next to move.
  Disabled allows repeats.
- **Handicap** places 2-9 black stones before White plays first. With
  **None** (default), Black plays first on an empty board.
- **Komi** adjusts White's score. It defaults to 6.5 under Japanese rules
  and 7.5 under Chinese rules, or 0.5 with a handicap. QtGo saves the
  ko and komi from your last Go setup.
- **Computer level** sets the computer's strength from 0 to 10 (default 5).
  Check **Computer never resigns** to play out a game even when the engine
  expects to lose. Both options appear only against the computer.

Choose **Pass** when you see no useful move. Two consecutive passes
end the game. If your opponent plays a stone after you pass, play continues.

If a game reaches 1,000 moves without ending, play pauses. Use **Undo**
to return to a position below the limit.

### Reviewing the score

The result below the board shows the winning margin, a draw or a win
by resignation. Choose **Score details** to see the move
count, rules, komi and any handicap. Against GNU Go, the panel also
shows the computer's color and level.

After a resignation, **Estimated score at resignation** shows who GNU Go
thinks was ahead and by how many points. For example, **Black +4.2**
means Black led by about four points, even if Black resigned.

Black and white squares show each player's territory. A red x marks a
dead stone. The stones stay on the board so you can compare the score
with the position. Toggle **Score marks** in **Score details** or the
**View** menu when marks are available.

When QtGo has enough information to count points, the panel includes
a table comparing Black and White. Both rulesets count territory,
including the points under dead opposing stones, and add komi to White.

- **Japanese rules** also count captures during play and dead opposing
  stones left on the board. Each dead stone earns one prisoner point
  in addition to the point for its intersection.
- **Chinese rules** add living stones on the board to territory.

After a resignation the marks and points are estimates. QtGo saves the win by
resignation and requests a fresh estimate when you reopen the game.
If the marks give a different margin from the score or estimate, the
table omits totals.

Choose **Undo and resume** to continue playing from before the last turn.

![White wins by half a point with Score details showing 26 points for Black and 26.5 for White](screenshots/score.jpg)

## Gomoku

Choose a 15x15 (default) or 19x19 board. Five consecutive stones
horizontally, vertically or diagonally win. **Variant** controls what
happens when either player makes a line of six or more stones.

- **Freestyle** - the longer line wins too.
- **Standard** (default) - the move is legal. Only a line of exactly five wins.
- **Forbidden overlines** - the player must choose another move.

If the next player has no legal move, the game is a draw.

Gomoku works without GNU Go. Against the computer, choose **Computer
level** in **New game**. The levels are Beginner, Easy, Normal (default),
Hard and Expert.

![Gomoku game](screenshots/gomoku.jpg)

## Saving and loading games

Choose **Game -> Save** to keep a game in Smart Game Format (`.sgf`).
The first save asks for a filename. Later saves update the file shown
in the window title. An asterisk means the game has unsaved changes.
Choose **Game -> Save As** to switch to a new file and keep the old one.

After **Resume from here** or a load that skipped information, **Save**
asks for a filename again. Choose a different name to keep the original.

Use **Game -> Load** to continue or review it without changing your
startup settings. If the computer was thinking when you saved, it
takes its turn after loading. Go games require GNU Go.

QtGo offers to save unsaved moves before you replace an unfinished
game, resign or quit. There is no prompt if the only move is the
computer's opening move. **Save and resign** saves the position before
resignation. **Save finished games manually** to keep the result.

Other SGF editors may discard computer settings and dead stone marks.
Keep the original file if you plan to resume in QtGo.

When opening an external SGF file, QtGo follows the first game's main
line and tells you about skipped information such as comments and side
variations. Choose **Show Details** to see longer lists. Save to a new
file to keep the original intact. Files without QtGo's computer player
setting open as two-player games.

## Reviewing games

Choose **History** below the board or **View -> History** during play or
after the game ends. Select a move to see the board just after it,
or choose **First** to see the starting position, including any handicap
stones. Use **Previous** and **Next** to step through moves and **Last**
to jump to the latest one. Close the dialog to return to the game.

Press `Tab` from the move list to explore the read-only board. The
cursor stays on the same intersection as you step through moves.
Press `Shift+Tab` to return to the list.

### Continuing from an earlier move

Save first if you want to keep the original game. Select the position
just before the move you want to replace. For example, to replace move
12, select move 11. Choose **First** to change the opening move.

Choose **Resume from here** and confirm to discard all later moves and
any result. The rules, players and handicap stay the same. If the
computer is next, it plays automatically.

**Copy moves** puts the settings, numbered moves and any result
on the clipboard as plain text. Copying or saving includes the full game,
even when you select an earlier move. **Undo** removes moves from the
record.

![Move history with navigation below the board and a move list on the right](screenshots/history.jpg)

## Stone sounds

Turn on **Settings -> Stone sounds** to hear a click when either player
places a stone in Go or Gomoku. Passes, undo and game review stay silent.
Sounds are off by default. QtGo remembers your choice between games.

## Restoring defaults

Choose **Settings -> Restore defaults...** and confirm with **Restore defaults**.
QtGo restores automatic GNU Go detection, hides coordinates, silences stone sounds and switches
to Honey with Shaded stones immediately. The next time you open **New game**,
both games have their default options. Your current game continues
with the same rules and players. The window size and position reset on
the next launch unless you move or resize the window first.

## Keyboard shortcuts

Menus show shortcuts beside their commands. Hover over a control below
the board to see its shortcut. On macOS, use Command for Ctrl. Open
History with `Command+Shift+H`, since `Command+H` hides the app. About and
Quit are in the QtGo menu. Alt menu shortcuts apply to Windows and Linux.
On Windows, `Alt+F4` also closes the window.

| Key | Action |
| --- | --- |
| Arrow keys | Move the board cursor |
| `Home` | Center the board cursor |
| `End` on the board | Jump to the last move in the displayed position |
| `Space` or `Enter` | Play at the cursor on the main board |
| `P` | Pass in Go |
| `S` | Toggle score marks after a Go game |
| `D` | Show or hide score details after a Go game |
| `Page Down` or `Page Up` | Scroll through Score details |
| `Ctrl+R` | Open the resignation confirmation |
| `Ctrl+Z` | Undo and resume play |
| `Ctrl+S` on the board or in History | Save the full game as SGF |
| `Ctrl+Shift+S` on the board or in History | Save As |
| `Ctrl+O` | Load an SGF game |
| `Ctrl+H` | Open move history |
| `Up` or `Down` in the move list | Review the previous or next move |
| `Home` or `End` in the move list | Show the starting or latest position |
| `Tab` from the move list | Explore the read-only board in History |
| `Shift+Tab` from the History board | Return to the selected move |
| `Ctrl+C` in History | Copy moves |
| `Ctrl+N` | Open New game |
| `Ctrl+Shift+N` | Restart with the same settings |
| `Ctrl+Q` | Quit QtGo |
| `C` | Toggle coordinates |
| `Tab` or `Shift+Tab` | Move between controls |
| `Space` on a section in Go setup | Expand or collapse the section |
| `Enter` in New game | Start with the selected settings |
| `Esc` in a dialog | Cancel and return to the game |
| `Alt+G` | Open the Game menu |
| `Alt+V` | Open the View menu |
| `F1` | Open the User Manual |
| `Ctrl+F` in the manual | Find text |
| `Alt+S` | Open the Settings menu |
| `Alt+H` | Open the Help menu |

## Getting help

Choose **Help -> Report issue** to report a problem on GitHub.
Include the details from **Help -> About -> Copy system info**.
For a gameplay problem, use **Copy moves** in History and identify
the move where the problem occurred.

For more help, see the [FAQ](https://github.com/nirogu/qtgo/blob/main/docs/FAQ.md)
or [troubleshooting guide](https://github.com/nirogu/qtgo/blob/main/docs/SUPPORT.md)
online.
