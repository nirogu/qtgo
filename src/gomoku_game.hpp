#pragma once
#include "gomoku_ai.hpp"
#include <QTimer>
#include <functional>
#include <thread>
#include <utility>

class GomokuGame : public QObject {
  static constexpr int replyDelayMs = 280;
  Gomoku game;
  GameHistory record;
  Stone computer = Stone::Empty;
  GomokuLevel level = GomokuLevel::Normal;
  QTimer reply;
  QPoint pending = noPoint;
  std::jthread worker;

  // Run the search during the usual pause between turns. Only the GUI
  // thread can publish a move, once both the timer and search have finished.
  void scheduleReply() {
    stop();
    reply.start(replyDelayMs);
    worker = std::jthread(
        [this, board = game, skill = level](std::stop_token token) mutable {
          const auto point = computerMove(std::move(board), skill, token);
          QMetaObject::invokeMethod(
              this,
              [this, token, point] {
                if (token.stop_requested())
                  return;
                pending = point;
                playReply();
              },
              Qt::QueuedConnection);
        });
  }

  void playReply() {
    if (!reply.isActive() && pending != noPoint &&
        game.play(std::exchange(pending, noPoint)))
      updateGame();
  }

  void updateGame() {
    record.setPositionAt(game.moveCount(), game.position());
    publishState();
  }

public:
  std::function<void(Position)> positionChanged;
  std::function<void(QString)> status;

  GomokuGame() {
    reply.setSingleShot(true);
    connect(&reply, &QTimer::timeout, this, &GomokuGame::playReply);
  }

  void stop() {
    worker.request_stop();
    reply.stop();
    pending = noPoint;
  }

  void start(const GomokuSettings &settings, Stone opponent) {
    restore(settings, opponent, {});
    publishState();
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
    level = settings.level;
    game = std::move(restored);
    record = std::move(history);
    return true;
  }

  // Restore already recorded every position, including the last one.
  void publishState() {
    if (positionChanged)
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
      scheduleReply();
      status(playerName(computer) + " - Thinking...");
    } else
      status(playerName(game.turn()) + " to play");
  }

  void play(QPoint p) {
    if (game.turn() == computer)
      return;
    if (game.play(p))
      updateGame();
    else if (game.inside(p) && !game.finished())
      status(playerName(turn()) + (game.at(p) == Stone::Empty
                                       ? " to play - More than five"
                                       : " to play - Occupied"));
  }

  const GameHistory &history() const { return record; }
  Stone turn() const { return game.turn(); }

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
    stop();
    game.undo();
    if (game.turn() == computer)
      game.undo();
    updateGame();
  }
};
