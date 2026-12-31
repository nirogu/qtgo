# QtGo User Manual

Open **Help -> User Manual** or press `F1` from the board. Choose a topic
from the list or press `Ctrl+F` to search. Press `Enter` to find the next
match and `Esc` to close the manual.

## Getting started

On first launch, QtGo starts a 19x19 Go game if it finds GNU Go.
Otherwise it starts a 15x15 Standard Gomoku game. You play Black
against the computer and move first. On later launches, QtGo starts
a fresh game with your last settings.

Go uses GNU Go to check moves and score games, even with two human
players. If GNU Go is missing, QtGo opens Gomoku and keeps your saved
Go settings.

Use **Game -> New game** to switch between Go and Gomoku. QtGo checks
for GNU Go each time you open the dialog. If Go is disabled, install
GNU Go and reopen the dialog, or choose **Locate GNU Go...** and **Browse...**
to select an existing executable. Choose only a trusted file. QtGo runs
it with `--version` and shows the detected version. Choose **OK** to save
the path and enable Go immediately.

Use **Settings -> GNU Go executable...** to change the path or return to
**Detect automatically (PATH)**. Changes apply the next time you start,
restart, load or resume a Go game. The path stays on this computer and
is saved even if you cancel **New game**.

In **New game**, choose your game and settings. Under **Players**, pick
your color against the computer or choose **Two players** to share the
board. **Start** replaces the current game and saves your settings.
**Cancel** keeps the current game and settings.

![New game settings](screenshots/new-game.jpg)

## Playing a game

Click an intersection to play, or move with the arrow keys and press
`Space` or `Enter`. A black-and-white square marks the cursor for both
mouse and keyboard. On your turn, a translucent stone inside the square
previews your move on an empty intersection. You can still move the
cursor while the computer thinks and after the game ends.

The game checks whether the move is legal when you play it. A dot marks
the last move. Press `End` to jump to that stone. The cursor stays in
place at the start of a game, after a pass or after a resignation.

The bottom of the window shows whose turn it is. Use **History** to
review moves, **Undo** to take back a move or **Pass** to skip a turn
in Go. When the game ends, the result and a **New game** button appear
below the board.

Choose **View -> Coordinates** to toggle labels in either game. Columns
skip I and rows count up from the bottom. QtGo remembers this choice
between sessions.

Choose **View -> Board theme** to change the board color. **Honey** is
the golden default. **Maple** is lighter, **Walnut** is dark brown with
light lines, and **Slate** is blue-gray.

Choose **View -> Stone style** for **Shaded** stones (the default) or
**Flat** stones in solid black and white. Both choices take effect
immediately and carry over to History, new games and later sessions.

**Game -> Restart** clears the move history and starts a fresh game
with the same settings, including player colors and any handicap.
QtGo asks for confirmation only while the game is unfinished.
After the game ends, save the result before restarting if you want to keep it.

Choose **Game -> Resign** on your turn and confirm to give your opponent
the win. **Undo** takes back one move in local play or your last move
and any computer reply. Passes and resignations count as moves.

## Go

Choose a 9x9, 13x13 or 19x19 board in **Game -> New game**.
Expand **Advanced rules** to change **Ko** and **Komi**. Their values
remain visible when you collapse the section. Expand **About these rules**
for an explanation of your current setup.

- **Ruleset** determines scoring. Japanese rules (default) count territory
  and prisoners. Chinese rules count territory and living stones. Select
  either ruleset again to restore its default ko and komi.
- **Ko** limits repeated positions. Japanese rules default to Simple ko
  and Chinese rules to Positional superko. Situational
  superko also considers whose turn it is. Disabled allows repeated positions.
- **Handicap** places 2-9 black stones before White plays first. With
  **None** (default), Black plays first on an empty board.
- **Komi** adjusts White's score. It defaults to 6.5 under Japanese rules
  and 7.5 under Chinese rules, or 0.5 with a handicap. QtGo saves the
  ko and komi from your last Go setup.
- **GNU Go level** sets the computer's strength from 0 to 10 (default 5).
  Check **GNU Go never resigns** to play out a game even when the engine
  expects to lose. Both options appear only against the computer.

Choose **Pass** to skip your turn. Two consecutive passes end the game.

### Reviewing the score

The result below the board shows the winning margin, a draw or a win
by resignation. Choose **Score details** or press `D` to see the move
count, rules, komi and any handicap. Against GNU Go, the panel also
shows the computer's color and level. Press `D` again to close it.

After a resignation, **Estimated score at resignation** shows who GNU Go
thinks was ahead and by how many points. For example, **Black +4.2**
means Black led by about four points, even if Black resigned.

Black and white squares show each player's territory. A red x marks a
dead stone. The stones stay on the board so you can compare the score
with the position. Toggle **Score marks** in **Score details** or the
**View** menu when marks are available. The `S` shortcut works with
the panel open or closed.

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
Gomoku uses a built-in opponent and works without GNU Go.

![Gomoku game](screenshots/gomoku.jpg)

## Saving and loading games

Choose **Game -> Save** to save the game in Smart Game Format (`.sgf`).
Choose **Game -> Load** to reopen the file. If an unfinished game has
unsaved moves, QtGo offers to save before you replace it, resign or quit.
**Cancel** keeps the current game open. Save finished games manually to
keep the result.

When opening an external SGF file, QtGo follows the first game's main
line and tells you about skipped information such as comments and side
variations. Save to a new file to keep the original intact. Files without QtGo's
computer player setting open as two-player games.

## Reviewing games

Choose **History** below the board or **View -> History** during play or
after the game ends. Select a move to see the board just after it,
or choose **First** to see the starting position, including any handicap
stones. Use **Previous** and **Next** to step through moves and **Last**
to jump to the latest one. Close the dialog to return to the game.

From the move list, press `Tab` to explore the read-only board. Use the
arrow keys to move the cursor and `Home` to center it. Press `End` to
jump to the stone played in the selected move. Press `Shift+Tab` to
return to the move list. If you choose another move and press `Tab`
again, the cursor stays on the same intersection.

To try a different continuation, select an earlier move or **Start** in
the list, then choose **Resume from here**. **Yes** keeps the selected
position and discards all later moves and any result. **No** (the default)
keeps the full game open in History. The rules, players and handicap stay
the same. If the computer is next, it plays automatically.

**Copy moves** puts the settings, numbered moves and any result
on the clipboard as plain text. Copying or saving includes the full game,
even when you select an earlier move. **Undo** removes moves from the
record.

![Move history with navigation below the board and a move list on the right](screenshots/history.jpg)

## Restoring defaults

Choose **Settings -> Restore defaults...** and confirm with **Restore defaults**.
QtGo restores automatic GNU Go detection, hides coordinates and switches
to Honey with Shaded stones immediately. The next time you open **New game**,
both games have their default options. Your current game continues
with the same rules and players. The window size and position reset on
the next launch unless you move or resize the window first. **Cancel**
keeps all preferences unchanged.

## Keyboard shortcuts

Menus show shortcuts beside their commands. Hover over a control below
the board to see its shortcut.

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

Choose **Help -> Report issue** to open GitHub in your browser and select
an issue template.

Choose **Help -> About** to check the QtGo and Qt versions. Select **QtGo on GitHub**
to open the project repository or right-click the link to copy its URL.
For bug reports, choose **Copy system info** and paste the details
into the issue.

For more help, see the [FAQ](https://github.com/nirogu/qtgo/blob/main/docs/FAQ.md)
or [troubleshooting guide](https://github.com/nirogu/qtgo/blob/main/docs/SUPPORT.md)
online.
