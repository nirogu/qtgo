# QtGo architecture

QtGo is a C++20 application built with Qt 6 Widgets. Both games share a
board and window. Go delegates rules and scoring to a GNU Go process.
Gomoku runs entirely inside QtGo.

## Starting a game

[`main.cpp`](../src/main.cpp) parses arguments with `QCommandLineParser`
before creating `QApplication` so help, version and usage errors work
without a display. For graphical launches it creates a per-user `QSettings` store and
passes it to [`MainWindow`](../src/mainwindow.hpp). The window owns the
board, controls, game settings and both game controllers. It restores
the window geometry, coordinates toggle and board appearance, then opens
the optional SGF path with the same loader as **Game -> Load**.
It starts a fresh game only
when no file was supplied or loading failed or was canceled.
If GNU Go is unavailable, the window selects Gomoku for this session
without writing that fallback to the store.

[`gnugo.hpp`](../src/gnugo.hpp) resolves the per-user executable override
or searches `PATH` when no override exists. The window passes the resolved
path to `Go`, which retains it for engine recovery. The path stays outside
game settings and SGF. [`GnuGoDialog`](../src/gnugo_dialog.hpp) verifies
custom selections with the same asynchronous version probe as About.
It saves the preference independently of New game.

[`preferences.hpp`](../src/preferences.hpp) validates saved game options
and uses the defaults in [`settings.hpp`](../src/settings.hpp) for missing
or invalid values. That header also defines the stable names shared by
preferences and SGF files. `GoSettings` holds one ruleset with separate
komi values for even and handicap games. Selecting a ruleset resets both
values and ko. Accepting the dialog saves the game options, including
the active komi and ko. The window saves changes to coordinates, board
theme and stone style immediately and saves the geometry on close.
It passes the same `BoardAppearance` to the live board and History.
These display preferences stay separate from game settings and SGF.

[`NewGameDialog`](../src/new_game_dialog.hpp) edits a copy of the options.
A scroll area keeps the settings separate from the buttons so keyboard
focus can follow fields on small screens.

After confirmation, **Settings -> Restore defaults...** clears the store,
hides coordinates and restores the Honey board with Shaded stones.
The window keeps the active game settings for play, saving and Restart.
It opens New game with a fresh `Settings` until the
player starts a new game. The window records its geometry at reset and
saves it on close only if it changed.

New game and Restart both reach `MainWindow::startGame()`. It resets the
board to the selected size, stops the inactive controller and starts the
selected game. Restart reuses the current settings.

## Menus and board controls

`MainWindow` creates the **Game**, **View**, **Settings** and **Help** menus.
Each menu command owns its shortcut through a `QAction`.
History, New game and Score marks
share those actions with controls below the board. Pass and Undo use
button shortcuts. Quit closes the window through the same save prompt
as the window manager.

**Help -> User Manual** opens a modeless [manual viewer](../src/manual_dialog.hpp).
Qt resources embed the [Markdown manual](MANUAL.md) and its screenshots.
The viewer uses the document headings for topic navigation.

**Help -> About** opens [`AboutDialog`](../src/about_dialog.hpp). It owns
the project and email links and copies system information on request.
It runs `gnugo --version` in a separate process with a two-second timeout
so the check leaves the current game alone.

The controllers report game state to `MainWindow::updateFooter`, which
switches between play, a result and Go score review. A result or engine failure makes
New game available below the board. Every finished Go game starts with
the result and a collapsed **Score details** panel. The panel shows
the move count, rules, komi, any handicap and the computer's color and
level if present. It also holds the resignation estimate, points table,
legend and marks toggle when available. A `QScrollArea` keeps the
score content scrollable independently of the board and footer.
Page Up and Page Down scroll the panel without moving focus.
The View menu and `S` shortcut
control the board marks independently of the panel.

## Following a move

1. [`Board`](../src/board.hpp) turns a click or keyboard selection into a
   `QPoint`. Its preview shows where the player is pointing. The game
   decides whether the move is legal.
2. The window routes the board's `play` callback to `Go::play` or
   `GomokuGame::play`.
3. Both controllers publish board updates through `positionChanged`.
   The window passes each [`Position`](../src/game_types.hpp) to
   `Board::setPosition`. It contains both sets of stones, the last move
   and an optional winning line.
4. Status callbacks update the message and available actions. Gomoku
   passes the preview color with the position so screen readers never
   get the new stones with the previous turn. Go clears the preview
   while GNU Go processes a move and sets it when play is ready again.

The main board's accessible description uses the same active point as
keyboard activation. It combines the shared board coordinate format,
position and visible score marks with the current preview color. The
focused board requests short intersection announcements
for keyboard navigation and manual score mark toggles.

`MainWindow` compares the published move count with the count at the
previous completed status update. A new placement uses the two most recent
positions to count captured stones. A decrease indicates Undo. For a rejected
placement the window keeps the submitted point even if the cursor moved
while GNU Go checked the move. Loading and resuming start with the restored
move count.

The status label exposes this feedback as its accessible description.
The window combines it with the turn or result in one
board announcement. Position refreshes, automatic score marks and temporary
GNU Go busy messages do not trigger separate announcements.

### Go

[`Go`](../src/go.hpp) coordinates engine requests. Its private
`GoTurns` tracks moves accepted by the engine. These can be one move
ahead of the published history until both stone lists arrive.
[`Gtp`](../src/gtp.hpp) runs GNU Go through `QProcess`, converts coordinates
for the Go Text Protocol and handles replies, timeouts and process errors.

During human turns, `Go::play` identifies occupied intersections from the
published position. For other moves and loading, `Go::applyMove` sends placements and
passes with `play` and records each move on success. A refresh requests
`list_stones` for each color so the board reflects captures.
The controller requests `genmove` on a computer turn
and `final_score` after two consecutive passes, except when both players
pass on their first turn without a handicap. In that case the controller
scores the empty board using komi alone. Local two-player games still
use the engine for move validation and scoring.

After checking for a result, `Go` pauses an unfinished game at
`GameHistory::maxMoves`, the same limit used for SGF. The `MoveLimit`
phase allows Undo, History and Save and prevents a computer reply.

During `Thinking`, GNU Go cannot process `gg-undo` until `genmove` returns.
Undo restarts the engine with the same settings, restores any handicap
stones and replays the retained moves and passes using `play`. This
rebuilds captures and ko history without generating new computer moves.
Undo also uses this replay if GNU Go rejects `gg-undo` after discarding
older moves. The board updates once the position is restored.

On resignation the controller keeps the win by resignation as the result
and asks GNU Go for `estimate_score`. It reads the lead before the bounds
in the reply. An empty board uses komi alone. A failed or invalid estimate
leaves the result intact.

After `final_score` or a valid engine estimate, the controller requests
`final_status_list` for
`black_territory`, `white_territory` and `dead` in sequence. The board
draws these `ScoreMarks` separately from the stones. If a list is
unavailable or malformed, QtGo discards the partial marks and keeps
the score. The empty-board shortcut skips these requests.

[`GoScore`](../src/go_score.hpp) derives each side's points from the
published positions, rules and marks. It counts decreases in stone counts
as captures. It adds vacated intersections to territory once, including
when imported territory already covers dead stones. Japanese rules add
prisoners, Chinese rules add living stones and both apply komi to White.
The controller builds the breakdown after successful status requests,
from consistent saved marks or for the empty board. Leaving `Finished`
clears it. [`ScoreDetails`](../src/score_details.hpp) displays it on
demand. Totals appear only if their margin matches the score or estimate.
Opening the table makes no engine requests and leaves SGF unchanged.

Both a score and a resignation enter `Finished`. Undo uses `gg-undo` if
GNU Go is running. Resignation copies the current stones and stops the
engine after estimation because there is no corresponding GTP move to undo.
Whenever the engine has stopped after a result, Undo restarts it and replays
the retained moves. Engine errors before a result enter `Stopped`.
Save remains available if the published history contains moves. A move
whose board refresh failed is excluded from the saved file.

### Gomoku

[`Gomoku`](../src/gomoku.hpp) implements legal moves, overline rules and
win detection. A resignation gives the opponent a win without placing a
stone or creating a winning line. [`GomokuGame`](../src/gomoku_game.hpp)
manages turns and starts a single worker on a copy of the board. The
280 ms reply timer runs alongside the search. The GUI thread plays the
move once both finish. Undo, restart and successful restore cancel the
old worker and discard pending or queued replies.

The [built-in opponent](../src/gomoku_ai.hpp) scores five-point windows
equally for attack and defense. An unopposed window with one to four
stones contributes 10, 100, 1,000 or 10,000 points. Candidate ranking
adds the values of all such windows through the move. Distance to the
center breaks ties. A four has the same weight for either player.

Beginner samples the best four moves and Easy plays the highest-ranked
move. Normal, Hard and Expert use selective
negamax with alpha-beta pruning. They search up to two, three and four
moves ahead, considering up to six, eight and ten candidates per turn,
respectively. Negamax checks for a win, loss or draw after each move.
At the depth limit, it adds the current player's window values and
subtracts the opponent's.
Iterative deepening keeps the best move from the last completed depth
if the search reaches its 180 ms budget. When changing overline rules,
check both legality and how the opponent scores longer lines.

## Move history and review

Each controller keeps a [`GameHistory`](../src/game_types.hpp) for the
current game. Index zero is the starting board. At each published move
number the controller stores a snapshot of the position and the `Move`
that produced it (placement, pass or resignation). Undo takes back one
human move and any computer reply. Updating an earlier index truncates later
positions and clears the result. Go records the refreshed stone lists
so review includes captures without making new GTP requests. Only the
live board displays score marks.

[`HistoryDialog`](../src/history_dialog.hpp) displays the snapshots on
a separate board. It leaves `Board::play` unset so the cursor and
intersection announcements work without placing stones. Selecting a move
updates the position without resetting the cursor.
The window refreshes the list if a computer
reply or score arrives during review. It follows the latest move unless
the player selected an earlier one. [`GameRecord`](../src/game_record.hpp)
formats the full history as plain text or [SGF FF[4]](https://www.red-bean.com/sgf/properties.html).
Go handicap stones are setup points. Passes use empty move values as
specified by the [SGF Go rules](https://www.red-bean.com/sgf/go.html).
Resignation appears as a numbered move in History and plain text.
SGF stores it in `RE[B+R]` or `RE[W+R]` alone. The reader checks the
winner against the turn order and appends the resignation for replay.
QtGo omits the estimate and its marks from SGF and recalculates them
when replay reaches the resignation.

**Resume from here** asks for confirmation on an earlier position.
After the dialog closes, `GameHistory::replayThrough` collects the opening
handicap and each move through the selected one, including passes. It
leaves the result and score marks empty. `MainWindow::restoreGame` uses
the same controller replay as loading an SGF file, without writing a file.

## Saving and loading

The `Ctrl+S` shortcut in History activates the main window's **Save**
action. [`saveSgf`](../src/sgf_dialog.hpp) captures the full `GameRecord`
before opening the file dialog and writes it with `QSaveFile`.
`MainWindow` retains the selected load path while `loadSgf` checks the
file type, performs a bounded read and reports errors. A save during
load cannot overwrite that file.

`MainWindow` remembers the moves, result code and score marks from the
last successful save or load. A fresh game clears this snapshot.
Comparing moves handles Undo, Resume and different continuations of the
same length. Before closing, restarting or replacing a game, `confirmLeave`
waits for pending Go validation or scoring and offers to save changed
games still in progress. It skips finished games, empty games and an
automatic computer opening alone. After saving it checks again for new
moves if play continues. Discard leaves the snapshot alone so a failed load still protects
the current game. Resignation has a separate confirmation with an option
to save the position before resigning.

Standard SGF properties hold the game type, size,
rules or Gomoku variant, komi, handicap, moves, result and territory.
QtGo adds the following private properties.

| Property | Meaning |
| --- | --- |
| `QC` | Computer color (`black`, `white` or `none`) in either game |
| `QK` | Go ko rule (`simple`, `positional`, `situational` or `disabled`) |
| `QL` | GNU Go level (0 to 10) or Gomoku level (`beginner`, `easy`, `normal`, `hard`, `expert`) |
| `QN` | GNU Go never resigns (`1` on, `0` off) |
| `QD` | Dead stones on the final node, alongside `TB` and `TW` territory |
| `QS` | GNU Go score text when the result code is `?` |

[`SgfReader`](../src/sgf_reader.hpp) follows the first branch of the
first game. It reports skipped information and rejects unsupported setups.
Only `QC` selects the computer player. Without it, both players are human.
Player names and comments never change the game settings. Loading leaves
startup preferences alone.

For both Load and Resume, the controller checks legality and rebuilds
the history. Gomoku replays into a temporary board before replacing its
state. After the window switches boards, `GomokuGame::publishState`
displays the position and schedules any computer reply.

For Go, the window starts a separate controller and lets the player
cancel while GNU Go checks the moves. Each move refreshes the stones to
reconstruct captures. Only after a successful replay does the window
switch controllers.
A pending computer turn starts after replay unless the game has ended.
After two passes, Go labels a restored score and checks imported marks
against the final position. An opening pair of passes without a handicap
always uses komi alone and clears all marks. Undo clears the result and
marks so the next pair of passes scores the new position.

## Tests

See [Build and test](CONTRIBUTING.md#build-and-test) for the test suites
and commands for each area.
