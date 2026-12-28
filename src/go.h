#pragma once
#include "gtp.h"
#include "settings.h"
#include <QTimer>
#include <cmath>

inline QString formatGoResult(double whiteLead) {
  if (whiteLead == 0)
    return "Draw";
  Stone winner = whiteLead > 0 ? Stone::White : Stone::Black;
  double margin = std::abs(whiteLead);
  return playerName(winner) + " wins by " + QString::number(margin) +
         (margin == 1 ? " point" : " points");
}

inline QString formatGoScore(const QString &score) {
  if (score == "0" || score == "0.0")
    return "Draw";
  if (score.startsWith("B+") || score.startsWith("W+")) {
    bool ok;
    double margin = score.mid(2).toDouble(&ok);
    if (ok && std::isfinite(margin) && margin > 0)
      return formatGoResult(score.front() == 'B' ? -margin : margin);
  }
  return "GNU Go score - " + score;
}

struct MoveHistory {
  Stone first = Stone::Black;
  QList<QPoint> moves;

  Stone turn() const { return moves.size() % 2 ? opposite(first) : first; }
  void undo(int count) { moves.resize(moves.size() - count); }

  QPoint lastMove() const { return moves.empty() ? noPoint : moves.last(); }
  bool passed() const { return moves.endsWith(noPoint); }
  bool finished() const {
    return passed() && moves.size() >= 2 &&
           moves.at(moves.size() - 2) == noPoint;
  }
};

class Go : public QObject {
  static constexpr int startupTimeoutMs = 10000;
  Gtp engine;
  QTimer startup;
  MoveHistory turns;

public:
  enum class Phase { Busy, Ready, Thinking, Scored, Finished };

private:
  GoSettings settings;
  Phase phase = Phase::Finished;
  Stone computer = Stone::White;

  int undoCount() const {
    // If the human passed last, there is no computer reply to take back.
    return computer == Stone::Empty || turn() == computer ? 1 : 2;
  }

  void initializeBoard() {
    if (!settings.handicap) {
      engine.send("clear_board", [this](QString) { advanceTurn(); });
      return;
    }
    engine.send("fixed_handicap " + QString::number(settings.handicap),
                [this](QString stones) {
                  Position board;
                  if (!readPoints(stones, board.black))
                    return;
                  turns.first = Stone::White;
                  positionChanged(std::move(board));
                  advanceTurn();
                });
  }

  void advanceTurn() {
    startup.stop();
    if (turns.finished()) {
      // GNU Go can assign territory on an empty board after two opening passes.
      if (!settings.handicap && turns.moves.size() == 2)
        return setState(formatGoResult(settings.komi()), Phase::Scored);
      setState("Scoring…");
      engine.send("final_score", [this](QString score) {
        setState(formatGoScore(score), Phase::Scored);
      });
    } else if (turn() == computer) {
      setState(playerName(turn()) + " - Thinking…", Phase::Thinking);
      engine.send("genmove " + gtp::color(turn()),
                  [this](QString v) { computerMoved(v); });
    } else {
      setState(playerName(turn()) + " to play" +
                   (turns.passed() ? " - Opponent passed" : ""),
               Phase::Ready);
    }
  }

  void computerMoved(QString response) {
    response = response.toUpper();
    if (response == "RESIGN")
      return finish(playerName(turn()) + " resigned");
    if (response == "PASS")
      return recordMove(noPoint);
    auto move = gtp::point(settings.size, response);
    if (move == noPoint)
      return invalidResponse(response);
    recordMove(move);
  }

  void recordMove(QPoint move) {
    turns.moves.append(move);
    refresh();
  }

  void refresh() {
    engine.send("list_stones black", [this](QString black) {
      Position board;
      if (!readPoints(black, board.black))
        return;
      engine.send("list_stones white", [this, board](QString white) mutable {
        if (!readPoints(white, board.white))
          return;
        board.lastMove = turns.lastMove();
        positionChanged(std::move(board));
        advanceTurn();
      });
    });
  }

  void invalidResponse(const QString &value) {
    qWarning() << "Invalid GNU Go vertex:" << value;
    finish("Invalid GNU Go response - Start a new game");
  }

  bool readPoints(const QString &list, QList<QPoint> &result) {
    for (const auto &v : list.simplified().split(' ', Qt::SkipEmptyParts)) {
      auto p = gtp::point(settings.size, v);
      if (p == noPoint) {
        invalidResponse(v);
        return false;
      }
      result.append(p);
    }
    return true;
  }

  void setState(const QString &message, Phase next = Phase::Busy) {
    phase = next;
    status(message, phase);
  }

  void finish(const QString &message) {
    stop();
    setState(message, Phase::Finished);
  }

  void sendMove(QPoint move) {
    if (phase != Phase::Ready)
      return;
    setState(playerName(turn()) + "…");
    auto v =
        move == noPoint ? QString("PASS") : gtp::vertex(settings.size, move);
    engine.send("play " + gtp::color(turn()) + " " + v,
                [this, move](QString) { recordMove(move); });
  }

public:
  std::function<void(QString, Phase)> status;
  std::function<void(Position)> positionChanged;

  Stone turn() const { return turns.turn(); }
  bool inProgress() const {
    return phase != Phase::Scored && phase != Phase::Finished &&
           !turns.moves.empty();
  }
  bool canUndo() const {
    return (phase == Phase::Ready || phase == Phase::Scored) &&
           turns.moves.size() >= undoCount();
  }

  void undo() {
    if (!canUndo())
      return;
    setState("Undoing…");
    int count = undoCount();
    engine.send("gg-undo " + QString::number(count), [this, count](QString) {
      turns.undo(count);
      refresh();
    });
  }

  void resign() {
    if (phase == Phase::Ready)
      finish(playerName(turn()) + " resigned");
  }

  void play(QPoint p) {
    if (onBoard(p, settings.size))
      sendMove(p);
  }

  void pass() { sendMove(noPoint); }

  void stop() {
    startup.stop();
    phase = Phase::Finished;
    engine.stop();
  }

  void start(const GoSettings &options, Stone opponent) {
    settings = options;
    computer = opponent;
    turns = {};
    startup.start(startupTimeoutMs);
    setState("Starting GNU Go…");
    engine.start(
        {"--mode", "gtp", "--level", QString::number(settings.level),
         "--boardsize", QString::number(settings.size), "--komi",
         QString::number(settings.komi()),
         settings.rules == Rules::Chinese ? "--chinese-rules"
                                          : "--japanese-rules",
         settings.ko(),
         settings.neverResign ? "--never-resign" : "--resign-allowed"});
  }

  Go() {
    startup.setSingleShot(true);
    connect(&startup, &QTimer::timeout, this,
            [this] { finish("GNU Go startup timed out - Start a new game"); });
    engine.error = [this](QString message) {
      // Gtp has already stopped the engine.
      startup.stop();
      setState(message, Phase::Finished);
    };
    engine.illegalMove = [this] {
      setState(playerName(turn()) + " - Illegal move", Phase::Ready);
    };
    engine.started = [this] { initializeBoard(); };
  }
};
