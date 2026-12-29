#pragma once
#include "gtp.hpp"
#include "settings.hpp"
#include <QTimer>
#include <algorithm>

struct MoveHistory {
  Stone first = Stone::Black;
  QList<Move> moves;

  Stone turn() const { return moves.size() % 2 ? opposite(first) : first; }
  void undo(int count) { moves.resize(moves.size() - count); }

  Move lastMove() const { return moves.empty() ? Move{} : moves.last(); }
  bool passed() const { return moves.endsWith(passMove); }
  bool finished() const {
    return moves.endsWith(resignMove) ||
           (passed() && moves.size() >= 2 &&
            moves.at(moves.size() - 2) == passMove);
  }
};

class Go : public QObject {
  static constexpr int startupTimeoutMs = 10000;
  Gtp engine;
  QTimer startup;
  MoveHistory turns;
  GameReplay saved;
  GameHistory record;
  GameResult pendingScore;

public:
  enum class Phase { Busy, Ready, Thinking, Finished, Stopped };

private:
  GoSettings settings;
  Phase phase = Phase::Stopped;
  Stone computer = Stone::White;

  int undoCount() const {
    // Take back a computer reply only if it has already been recorded.
    return computer == Stone::Empty || turn() == computer ? 1 : 2;
  }

  void startEngine(bool restoring) {
    startup.start(startupTimeoutMs);
    engine.started = [this, restoring] { initializeBoard(restoring); };
    engine.start(
        {"--mode", "gtp", "--level", QString::number(settings.level),
         "--boardsize", QString::number(settings.size), "--komi",
         QString::number(settings.komi()),
         settings.rules == Rules::Chinese ? "--chinese-rules"
                                          : "--japanese-rules",
         settings.ko(),
         settings.neverResign ? "--never-resign" : "--resign-allowed"});
  }

  void initializeBoard(bool restoring) {
    const auto command =
        settings.handicap
            ? "fixed_handicap " + QString::number(settings.handicap)
            : QString("clear_board");
    engine.send(command, [this, restoring](QString stones) {
      Position board;
      if (settings.handicap) {
        if (!readPoints(stones, board.black))
          return;
        // SGF setup points must match the engine's fixed handicap.
        if (!saved.handicap.isEmpty() &&
            (board.black.size() != saved.handicap.size() ||
             !std::all_of(saved.handicap.cbegin(), saved.handicap.cend(),
                          [&](QPoint p) { return board.black.contains(p); })))
          return fail("Unsupported handicap placement");
        turns.first = Stone::White;
      }
      if (!turns.moves.empty())
        return replay(0);
      if (restoring || settings.handicap)
        return publishPosition(std::move(board));
      advanceTurn();
    });
  }

  QString playCommand(Stone color, Move move) const {
    Q_ASSERT(move.kind == Move::Pass || move.kind == Move::Place);
    auto v = move.kind == Move::Pass ? QString("PASS")
                                     : gtp::vertex(settings.size, move.point);
    return "play " + gtp::color(color) + " " + v;
  }

  void replay(qsizetype index) {
    if (index == turns.moves.size())
      return refresh();
    Stone color = index % 2 ? opposite(turns.first) : turns.first;
    engine.send(playCommand(color, turns.moves.at(index)),
                [this, index](QString) { replay(index + 1); });
  }

  void applyMove(Move move) {
    if (move.kind == Move::Resign)
      return recordMove(move);
    engine.send(playCommand(turn(), move),
                [this, move](QString) { recordMove(move); });
  }

  void advanceTurn() {
    // Unlike Undo, loading must rebuild every history snapshot, including
    // captures. Play both colors before allowing the computer to move.
    if (!saved.moves.empty()) {
      if (turns.finished())
        return fail("Cannot restore Go position - Start a new game");
      startup.start(startupTimeoutMs);
      return applyMove(saved.moves.takeFirst());
    }
    startup.stop();
    if (turns.finished()) {
      if (turns.lastMove().kind == Move::Resign)
        return showResult(GameResult::resignation(turn()));
      // Use the original score once. Passing again after Undo must rescore.
      if (!saved.result.code.isEmpty()) {
        record.marks = std::exchange(saved.marks, {});
        return showResult(std::exchange(saved.result, {}));
      }
      // GNU Go can assign territory on an empty board after two opening passes.
      if (!settings.handicap && turns.moves.size() == 2)
        return showResult(goResult(settings.komi()));
      if (!setState("Scoring…"))
        return;
      engine.send("final_score", [this](QString score) {
        pendingScore = parseGoScore(score);
        requestScoreMarks(0);
      });
    } else if (turn() == computer) {
      if (!setState(playerName(turn()) + " - Thinking…", Phase::Thinking))
        return;
      engine.send("genmove " + gtp::color(turn()),
                  [this](QString v) { computerMoved(v); });
    } else {
      setState(playerName(turn()) + " to play" +
                   (turns.passed() ? " - Opponent passed" : ""),
               Phase::Ready);
    }
  }

  void showResult(GameResult result) {
    record.result = std::move(result);
    setState(record.result.displayText(), Phase::Finished);
  }

  void showScore(bool haveMarks) {
    if (!haveMarks)
      record.marks = {};
    showResult(std::exchange(pendingScore, {}));
  }

  // The score is authoritative even if an optional status list is unavailable.
  void requestScoreMarks(size_t index) {
    static constexpr struct {
      const char *name;
      QList<QPoint> ScoreMarks::*points;
    } lists[] = {{"black_territory", &ScoreMarks::blackTerritory},
                 {"white_territory", &ScoreMarks::whiteTerritory},
                 {"dead", &ScoreMarks::dead}};
    if (index == std::size(lists))
      return showScore(true);
    engine.send(
        QString("final_status_list ") + lists[index].name,
        [this, index](QString list) {
          if (!readPoints(list, record.marks.*lists[index].points, false))
            return showScore(false);
          requestScoreMarks(index + 1);
        },
        [this] { showScore(false); });
  }

  void computerMoved(QString response) {
    response = response.toUpper();
    if (response == "RESIGN")
      return recordMove(resignMove);
    if (response == "PASS")
      return recordMove(passMove);
    auto move = gtp::point(settings.size, response);
    if (move == noPoint)
      return invalidResponse(response);
    recordMove(Move::place(move));
  }

  void recordMove(Move move) {
    turns.moves.append(move);
    if (move.kind == Move::Resign) {
      // GTP has no resignation move to undo. Replay on Undo instead.
      engine.stop();
      auto board = record.positions.last();
      board.lastMove = move;
      return publishPosition(std::move(board));
    }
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
        publishPosition(std::move(board));
      });
    });
  }

  void invalidResponse(const QString &value) {
    qWarning() << "Invalid GNU Go vertex:" << value;
    fail("Invalid GNU Go response - Start a new game");
  }

  bool readPoints(const QString &list, QList<QPoint> &result,
                  bool required = true) {
    for (const auto &v : list.simplified().split(' ', Qt::SkipEmptyParts)) {
      auto p = gtp::point(settings.size, v);
      if (p == noPoint) {
        if (required)
          invalidResponse(v);
        return false;
      }
      result.append(p);
    }
    return true;
  }

  // Position and status callbacks can synchronously stop or replace the engine.
  void publishPosition(Position board) {
    const auto session = engine.generation();
    record.update(turns.moves.size(), board);
    positionChanged(std::move(board));
    if (session == engine.generation())
      advanceTurn();
  }

  // Return whether the caller can continue using the same engine session.
  bool setState(const QString &message, Phase next = Phase::Busy) {
    const auto session = engine.generation();
    if (next != Phase::Finished) {
      record.marks = {};
      pendingScore = {};
    }
    phase = next;
    status(message, phase);
    return session == engine.generation();
  }

  void fail(const QString &message) {
    stop();
    setState(message, Phase::Stopped);
  }

  void sendMove(Move move) {
    if (phase != Phase::Ready)
      return;
    if (!setState(playerName(turn()) + "…"))
      return;
    applyMove(move);
  }

public:
  std::function<void(QString, Phase)> status;
  std::function<void(Position)> positionChanged;

  const GameHistory &history() const { return record; }
  Stone turn() const { return turns.turn(); }
  bool scored() const { return phase == Phase::Finished && turns.passed(); }
  const ScoreMarks &scoreMarks() const { return record.marks; }
  bool inProgress() const {
    return phase != Phase::Finished && phase != Phase::Stopped &&
           !turns.moves.empty();
  }
  bool canUndo() const {
    return (phase == Phase::Ready || phase == Phase::Thinking ||
            phase == Phase::Finished) &&
           turns.moves.size() >= undoCount();
  }

  void undo() {
    if (!canUndo())
      return;
    const bool thinking = phase == Phase::Thinking;
    int count = undoCount();
    if (!setState("Undoing…"))
      return;
    if (thinking || !engine.isActive()) {
      // Replay if genmove is pending or the engine stopped.
      turns.undo(count);
      return startEngine(true);
    }
    engine.send("gg-undo " + QString::number(count), [this, count](QString) {
      turns.undo(count);
      refresh();
    });
  }

  void resign() { sendMove(resignMove); }

  void play(QPoint p) {
    if (onBoard(p, settings.size))
      sendMove(Move::place(p));
  }

  void pass() { sendMove(passMove); }

  void stop() {
    startup.stop();
    phase = Phase::Stopped;
    engine.stop();
  }

  void start(const GoSettings &options, Stone opponent,
             GameReplay replay = {}) {
    settings = options;
    computer = opponent;
    turns = {};
    record = {};
    saved = std::move(replay);
    if (setState("Starting GNU Go…"))
      startEngine(false);
  }

  Go() {
    startup.setSingleShot(true);
    connect(&startup, &QTimer::timeout, this,
            [this] { fail("GNU Go startup timed out - Start a new game"); });
    engine.error = [this](QString message) {
      // Gtp has already stopped the engine.
      startup.stop();
      if (!pendingScore.text.isEmpty())
        return showScore(false);
      if (phase == Phase::Finished)
        return;
      setState(message, Phase::Stopped);
    };
    engine.illegalMove = [this] {
      if (startup.isActive())
        return fail("Cannot restore Go position - Start a new game");
      setState(playerName(turn()) + " - Illegal move", Phase::Ready);
    };
  }
};
