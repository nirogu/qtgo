# QtGo architecture

QtGo is a C++20 application built with Qt 6 Widgets. Both games share a
board and window. Go delegates rules and scoring to a GNU Go process.
Gomoku runs entirely inside QtGo.

## Starting a game

[`main.cpp`](../src/main.cpp) starts the Qt event loop and shows
[`MainWindow`](../src/mainwindow.h). The window owns the board, controls,
game settings and both game controllers. It selects Gomoku at startup
if GNU Go is unavailable.

[`NewGameDialog`](../src/newgame.h) edits the options defined in
[`settings.h`](../src/settings.h). New game and Restart both reach
`MainWindow::startGame()`. It resets the board to the selected size,
stops the inactive controller and starts the selected game. Restart
reuses the current settings.

## Following a move

1. [`Board`](../src/board.h) turns a click or keyboard selection into a
   `QPoint`. Its preview shows where the player is pointing. The game
   decides whether the move is legal.
2. The window routes the board's `play` callback to `Go::play` or
   `GomokuGame::play`.
3. Both controllers publish board updates through `positionChanged`.
   The window passes each [`Position`](../src/game_types.h) to
   `Board::setPosition`. It contains both sets of stones, the last move
   and an optional winning line.
4. Separate status callbacks update the message, available actions and
   preview color. For example, Go enables Pass only in the ready phase.

### Go

[`Go`](../src/go.h) tracks turn history and coordinates engine requests.
[`Gtp`](../src/gtp.h) runs GNU Go through `QProcess`, converts coordinates
for the Go Text Protocol and handles replies, timeouts and process errors.

For a human move, `Go::sendMove` sends `play` and records the move on
success. A refresh requests `list_stones` for each color, so the board
reflects captures. The controller requests `genmove` on a computer turn
and `final_score` after two consecutive passes. Local two-player games
still use the engine for move validation and scoring.

### Gomoku

[`Gomoku`](../src/gomoku.h) implements legal moves, overline rules and
win detection. [`GomokuGame`](../src/gomoku_game.h) manages turns and
schedules computer replies with a Qt timer. The
[built-in opponent](../src/gomoku_ai.h) scores candidate moves using
five-point lines for attack and defense. When changing overline rules,
check both move legality and how the opponent evaluates longer lines.

## Testing a change

| Area | Test file | Command |
| --- | --- | --- |
| Rules, settings and move selection | [tests.cpp](../tests/tests.cpp) | `make check` |
| Board input, dialogs and controls | [widgets.cpp](../tests/widgets.cpp) | `make check-widgets` |
| GNU Go interaction | [integration.cpp](../tests/integration.cpp) | `make check-integration` |

Run `make check-all` with GNU Go installed to build the application and
run all three suites. See the [contributing guide](CONTRIBUTING.md) for
formatting and static analysis.
