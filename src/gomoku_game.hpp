#pragma once
#include "gomoku_ai.hpp"
#include <QTimer>
#include <functional>

class GomokuGame : public QObject {
  static constexpr int replyDelayMs = 280;
  Gomoku game;
  Stone computer = Stone::Empty;
  bool resigned = false;
  QTimer reply;

  void updateGame() {
    positionChanged(game.position());
    if (game.winner() != Stone::Empty)
      status(playerName(game.winner()) + " wins");
    else if (game.finished())
      status("Draw");
    else if (game.turn() == computer) {
      reply.start(replyDelayMs);
      status(playerName(computer) + " - Thinking…");
    } else
      status(playerName(game.turn()) + " to play");
  }

public:
  std::function<void(Position)> positionChanged;
  std::function<void(QString)> status;

  GomokuGame() {
    reply.setSingleShot(true);
    connect(&reply, &QTimer::timeout, this, [this] {
      game.play(computerMove(game));
      updateGame();
    });
  }

  void stop() { reply.stop(); }

  void start(const GomokuSettings &settings, Stone opponent) {
    stop();
    computer = opponent;
    resigned = false;
    game = Gomoku(settings.size, settings.overlines);
    updateGame();
  }

  void play(QPoint p) {
    if (resigned || game.turn() == computer)
      return;
    if (game.play(p))
      updateGame();
    else if (game.inside(p) && !game.finished())
      status(game.at(p) == Stone::Empty ? "More than five - Try another point"
                                        : "Occupied - Try another point");
  }

  Stone turn() const { return game.turn(); }
  bool inProgress() const {
    return !resigned && game.moveCount() > 0 && !game.finished();
  }

  bool canResign() const {
    return !resigned && game.turn() != computer && !game.finished();
  }

  void resign() {
    if (!canResign())
      return;
    resigned = true;
    status(playerName(game.turn()) + " resigned");
  }

  bool canUndo() const {
    // The computers opening move must stay on the board.
    return !resigned && game.moveCount() > (computer == Stone::Black ? 1u : 0u);
  }

  void undo() {
    if (!canUndo())
      return;
    reply.stop();
    game.undo();
    if (game.turn() == computer)
      game.undo();
    updateGame();
  }
};
