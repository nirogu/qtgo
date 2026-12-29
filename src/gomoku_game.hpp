#pragma once
#include "gomoku_ai.hpp"
#include <QTimer>
#include <functional>
#include <utility>

class GomokuGame : public QObject {
  static constexpr int replyDelayMs = 280;
  Gomoku game;
  GameHistory record;
  Stone computer = Stone::Empty;
  QTimer reply;

  void updateGame() {
    record.update(game.moveCount(), game.position());
    resume();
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
    restore(settings, opponent, {});
    resume();
  }

  // Validate the complete game before replacing the live board or its timer.
  bool restore(const GomokuSettings &settings, Stone opponent,
               const QList<Move> &moves) {
    Gomoku restored(settings.size, settings.overlines);
    GameHistory history;
    for (auto move : moves) {
      if ((move.kind == Move::Resign && restored.turn() == opponent) ||
          !restored.play(move))
        return false;
      history.positions.append(restored.position());
    }
    stop();
    computer = opponent;
    game = std::move(restored);
    record = std::move(history);
    return true;
  }

  // Restore already recorded every position, including the last one.
  void resume() {
    positionChanged(record.positions.last());
    if (game.finished()) {
      const auto winner = game.winner();
      if (game.resigned())
        record.result = GameResult::resignation(winner);
      else if (winner == Stone::Empty)
        record.result = {"Draw", "0"};
      else
        record.result = {playerName(winner) + " wins",
                         winner == Stone::Black ? "B+" : "W+"};
      status(record.result.text);
    } else if (game.turn() == computer) {
      reply.start(replyDelayMs);
      status(playerName(computer) + " - Thinking…");
    } else
      status(playerName(game.turn()) + " to play");
  }

  void play(QPoint p) {
    if (game.turn() == computer)
      return;
    if (game.play(p))
      updateGame();
    else if (game.inside(p) && !game.finished())
      status(game.at(p) == Stone::Empty ? "More than five - Try another point"
                                        : "Occupied - Try another point");
  }

  const GameHistory &history() const { return record; }
  Stone turn() const { return game.turn(); }
  bool inProgress() const { return game.moveCount() > 0 && !game.finished(); }

  bool canPlay() const { return game.turn() != computer && !game.finished(); }

  void resign() {
    if (game.turn() != computer && game.play(resignMove))
      updateGame();
  }

  bool canUndo() const {
    // The computer's opening move must stay on the board.
    return game.moveCount() > (computer == Stone::Black ? 1u : 0u);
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
