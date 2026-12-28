# QtGo architecture

QtGo is a C++20 application built with Qt 6 Widgets. Both games share a
board and window. Go delegates rules and scoring to a GNU Go process.
Gomoku runs entirely inside QtGo.

## Starting a game

[`main.cpp`](../src/main.cpp) starts the Qt event loop and shows
[`MainWindow`](../src/mainwindow.hpp). The window owns the board, controls,
game settings and both game controllers. It selects Gomoku at startup
if GNU Go is unavailable.

[`NewGameDialog`](../src/newgame.hpp) edits the options defined in
[`settings.hpp`](../src/settings.hpp). New game and Restart both reach
`MainWindow::startGame()`. It resets the board to the selected size,
stops the inactive controller and starts the selected game. Restart
reuses the current settings.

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
4. Separate status callbacks update the message, available actions and
   preview color. For example, Go enables Pass only in the ready phase.

### Go

[`Go`](../src/go.hpp) tracks turn history and coordinates engine requests.
[`Gtp`](../src/gtp.hpp) runs GNU Go through `QProcess`, converts coordinates
for the Go Text Protocol and handles replies, timeouts and process errors.

For a human move, `Go::sendMove` sends `play` and records the move on
success. A refresh requests `list_stones` for each color, so the board
reflects captures. The controller requests `genmove` on a computer turn
and `final_score` after two consecutive passes, except when both players
pass on their first turn without a handicap. In that case the controller
scores the empty board using komi alone. Local two-player games still
use the engine for move validation and scoring.

During `Thinking`, GNU Go cannot process `gg-undo` until `genmove` returns.
Undo restarts the engine with the same settings, restores any handicap
stones and replays the retained moves and passes using `play`. This
rebuilds captures and ko history without generating new computer moves.
The board updates once the position is restored.

After `final_score`, the controller requests `final_status_list` for
`black_territory`, `white_territory` and `dead` in sequence. The board
draws these `ScoreMarks` separately from the stones. If a list is
unavailable or malformed, QtGo discards the partial marks and keeps
the score. The empty-board shortcut skips these requests.

The `Scored` phase keeps GNU Go running so Undo can use `gg-undo` to
resume play. It removes the last pass, or both passes if the computer
passed second. If the engine stopped after returning the score, Undo
restarts it and replays the retained moves. Resignation and engine errors
before a score is available enter `Finished`, where Undo is unavailable.

### Gomoku

[`Gomoku`](../src/gomoku.hpp) implements legal moves, overline rules and
win detection. [`GomokuGame`](../src/gomoku_game.hpp) manages turns and
schedules computer replies with a Qt timer. The
[built-in opponent](../src/gomoku_ai.hpp) scores candidate moves using
five-point lines for attack and defense. When changing overline rules,
check both move legality and how the opponent evaluates longer lines.

## Tests

See [Build and test](CONTRIBUTING.md#build-and-test) for the test suites
and commands for each area.
