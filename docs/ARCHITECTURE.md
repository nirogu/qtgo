# QtGo architecture

QtGo is a C++20 application built with Qt 6 Widgets. Both games share a
board and window. Go delegates rules and scoring to a GNU Go process.
Gomoku runs entirely inside QtGo. See [Build and test](CONTRIBUTING.md#build-and-test)
for the test suites and [the manual](MANUAL.md) for player controls.

## Starting a game

[`main.cpp`](../src/main.cpp) parses arguments before creating
`QApplication` so help, version and usage errors work without a display.
It passes a per-user `QSettings` store to [`MainWindow`](../src/mainwindow.hpp),
which owns both controllers and the shared board. After restoring display
preferences, the window opens any supplied SGF file through the normal
loader. Otherwise, or if loading fails or is canceled, it starts a fresh
game. Falling back to Gomoku leaves the saved game choice intact.

[`gnugo.hpp`](../src/gnugo.hpp) resolves the per-user executable override
first. Without an override, Windows and macOS look beside QtGo for the
bundled engine before searching `PATH`. Linux searches `PATH` and the system
games directories. The window passes the resolved
path to `Go`, which retains it for engine recovery. The path stays outside
game settings and SGF. [`GnuGoDialog`](../src/gnugo_dialog.hpp) verifies
custom selections with the same asynchronous version probe as About.
It saves the preference independently of New game.

[`preferences.hpp`](../src/preferences.hpp) validates saved options against
the defaults in [`settings.hpp`](../src/settings.hpp), which also defines
stable names for preferences and SGF. Selecting a ruleset resets ko and
both komi values in `GoSettings` (even and handicap games).

The window saves display choices immediately and geometry on close.
History shares the live board's `BoardAppearance`. Display preferences
stay outside SGF.

[`NewGameDialog`](../src/new_game_dialog.hpp) edits a copy of the options.
Accepting it and restarting both call `MainWindow::startGame()`, which
resets the board, stops the inactive controller and starts the selected
game. Restart reuses the active settings.

Restoring defaults clears the store and resets the display immediately.
The active game keeps its settings for play, saving and Restart. New game
uses fresh defaults. The window saves geometry on close only if it has
changed since the reset.

## Window and dialogs

`MainWindow` shares menu actions with the corresponding board controls.
Closing the window and quitting from the menu both use `confirmLeave`.
On macOS, Finder file-open events wait for modal dialogs to finish and use
the same load and unsaved-move checks as the Game menu.

The modeless [manual viewer](../src/manual_dialog.hpp) builds its topic
list from headings in the embedded [manual](MANUAL.md). Its screenshots
are Qt resources too. [`AboutDialog`](../src/about_dialog.hpp) probes
the GNU Go version in a separate process to avoid interrupting play.

Controller callbacks drive `MainWindow::updateFooter`. A finished Go game
adds a scrollable [score panel](../src/score_details.hpp) below the board.
Score marks can remain visible on the board when the panel is closed.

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

**Accessible feedback**

Keyboard activation and the board's accessible description use the same
intersection. Navigation and manual score mark toggles announce the point,
its contents and any visible marks.

`MainWindow` compares move counts at completed status updates. A decrease
indicates Undo. For a new placement it compares the last two positions to
count captures. For a rejected move it retains the submitted point even
if the cursor moved during validation. Loading and resuming reset the
baseline to the restored move count.

The status label exposes this feedback as its accessible description.
The board announces it with the turn or result, suppressing intermediate
refreshes, automatic score marks and temporary engine messages.

### Go

[`Go`](../src/go.hpp) coordinates engine requests. Its private
`GoTurns` tracks moves accepted by the engine. These can be one move
ahead of the published history until both stone lists arrive.
[`Gtp`](../src/gtp.hpp) runs GNU Go through `QProcess`, converts coordinates
for the Go Text Protocol and handles replies, timeouts and process errors.

`Go::play` rejects occupied points locally. `Go::applyMove` sends human
and replayed placements and passes with `play`. Computer turns use
`genmove`. After acceptance, `list_stones` for each color refreshes the
board with captures applied. Two passes trigger `final_score`, except
when both players pass on their first turn without a handicap. The
controller scores that empty board using komi alone.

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

The [built-in opponent](../src/gomoku_ai.hpp) ranks moves by scoring
five-point windows for attack and defense, breaking ties by distance to
the center. Beginner samples top candidates and Easy takes the best one.
Higher levels use selective negamax with alpha-beta pruning. Iterative
deepening preserves the last completed search result when time runs out.
When changing overline rules, check both move legality and how the
opponent scores longer lines.

## Move history and review

Each controller stores a [`GameHistory`](../src/game_types.hpp) snapshot
at index zero for the opening setup and at each move number for the
resulting position and move. Updating an earlier index truncates later
positions and clears the result. Go snapshots include captures, so
review needs no engine requests. Only the live board shows score marks.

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

History delegates saving to the main window. [`saveSgf`](../src/sgf_dialog.hpp)
captures the full `GameRecord` before opening the file dialog and writes
it with `QSaveFile`.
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
