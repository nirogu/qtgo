#pragma once
#include "go_score.hpp"
#include "gtp.hpp"
#include <QSet>
#include <QTimer>
#include <algorithm>
#include <optional>

class Go : public QObject {
  // Engine turns can lead the published history while refreshing stones.
  struct GoTurns {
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

  static constexpr int startupTimeoutMs = 10000;
  Gtp engine;
  QString executable;
  QTimer startupTimeout;
  GoTurns turns;
  GameReplay pendingReplay;
  GameHistory record;
  GameResult pendingResult;
  QString estimateCode;
  std::optional<GoScore> details;

public:
  enum class Phase { Busy, Ready, Thinking, MoveLimit, Finished, Stopped };

private:
  GoSettings settings;
  Phase phase = Phase::Stopped;
  Stone computer = Stone::White;

  int undoCount() const {
    // Take back a computer reply only if it has already been recorded.
    return computer == Stone::Empty || turn() == computer ? 1 : 2;
  }

  void startEngine(bool restoring) {
    startupTimeout.start(startupTimeoutMs);
    engine.started = [this, restoring] { initializeBoard(restoring); };
    engine.start({"--mode", "gtp", "--level", QString::number(settings.level),
                  "--boardsize", QString::number(settings.size), "--komi",
                  QString::number(settings.komi()),
                  settings.rules == Rules::Chinese ? "--chinese-rules"
                                                   : "--japanese-rules",
                  settings.ko,
                  settings.neverResign ? "--never-resign" : "--resign-allowed"},
                 executable);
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
        const QSet<QPoint> unique(board.black.cbegin(), board.black.cend());
        if (board.black.size() != settings.handicap ||
            unique.size() != settings.handicap)
          return fail("Invalid GNU Go handicap - Start a new game");
        // SGF setup points must match the engine's fixed handicap.
        if (!pendingReplay.handicap.isEmpty() &&
            !std::ranges::is_permutation(board.black, pendingReplay.handicap))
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
    auto v = move.kind == Move::Pass
                 ? QString("PASS")
                 : boardCoordinate(settings.size, move.point);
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
    if (!pendingReplay.moves.empty())
      return restoreNextMove();
    startupTimeout.stop();
    if (turns.finished() || !pendingReplay.result.code.isEmpty())
      return finishGame();
    // A final pass or resignation can finish on the last available move.
    // Otherwise pause before either player can exceed the SGF limit.
    if (turns.moves.size() >= GameHistory::maxMoves) {
      setState(QString("%1-move limit reached - Undo to continue")
                   .arg(GameHistory::maxMoves),
               Phase::MoveLimit);
      return;
    }
    if (turn() == computer)
      return requestComputerMove();
    setState(playerName(turn()) + " to play" +
                 (turns.passed() ? " - Opponent passed" : ""),
             Phase::Ready);
  }

  void restoreNextMove() {
    // Unlike Undo, loading must rebuild every snapshot, including captures.
    if (turns.finished() || turns.moves.size() >= GameHistory::maxMoves)
      return fail("Cannot restore Go position - Start a new game");
    startupTimeout.start(startupTimeoutMs);
    applyMove(pendingReplay.moves.takeFirst());
  }

  void requestComputerMove() {
    if (setState(playerName(turn()) + " - Thinking...", Phase::Thinking))
      engine.send("genmove " + gtp::color(turn()),
                  [this](QString v) { computerMoved(v); });
  }

  void finishResignation() {
    const auto result = GameResult::resignation(turn());
    const auto &board = record.positions.last();
    if (board.black.empty() && board.white.empty()) {
      estimateCode = goResult(settings.komi()).code;
      return showResult(result, true);
    }
    if (!setState(result.text + " - Estimating score..."))
      return;
    // The resignation stands even if GNU Go exits during the estimate.
    pendingResult = result;
    engine.send(
        "estimate_score",
        [this](const QString &reply) {
          // GNU Go appends bounds and can report a tie as W+0.0.
          const auto score = reply.section(' ', 0, 0);
          estimateCode = score == "W+0.0" || score == "B+0.0"
                             ? "0"
                             : parseGoScore(score).code;
          if (estimateCode == "?")
            return finishReview(false);
          requestScoreMarks(0);
        },
        [this] { finishReview(false); });
  }

  void finishGame() {
    if (turns.lastMove().kind == Move::Resign)
      return finishResignation();
    // Even a saved game cannot award territory after two opening passes.
    if (turns.finished() && !settings.handicap && turns.moves.size() == 2) {
      auto score = goResult(settings.komi());
      score.imported = score.code == pendingReplay.result.code;
      pendingReplay = {};
      return showResult(score, true);
    }
    // Use the original score once. Passing again after Undo must rescore.
    if (!pendingReplay.result.code.isEmpty()) {
      if (pendingReplay.marks.consistentWith(record.positions.last()))
        record.marks = std::move(pendingReplay.marks);
      return showResult(std::exchange(pendingReplay.result, {}),
                        !record.marks.empty());
    }
    if (!setState("Scoring..."))
      return;
    engine.send("final_score", [this](QString score) {
      pendingResult = parseGoScore(score);
      requestScoreMarks(0);
    });
  }

  void showResult(GameResult result, bool canCount) {
    // GTP has no resignation move to undo. Replay on Undo instead.
    if (turns.lastMove().kind == Move::Resign)
      engine.stop();
    record.result = std::move(result);
    if (canCount)
      details.emplace(record, settings,
                      turns.lastMove() == resignMove ? estimateCode
                                                     : record.result.code);
    setState(record.result.displayText(), Phase::Finished);
  }

  void finishReview(bool haveMarks) {
    if (!haveMarks || !record.marks.consistentWith(record.positions.last())) {
      record.marks = {};
      haveMarks = false;
    }
    showResult(std::exchange(pendingResult, {}), haveMarks);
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
      return finishReview(true);
    engine.send(
        QString("final_status_list ") + lists[index].name,
        [this, index](QString list) {
          if (!readPoints(list, record.marks.*lists[index].points, false))
            return finishReview(false);
          requestScoreMarks(index + 1);
        },
        [this] { finishReview(false); });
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
    if (move.kind == Move::Resign)
      return publishPosition(record.positions.last());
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
    board.lastMove = turns.lastMove();
    record.setPositionAt(turns.moves.size(), board);
    if (positionChanged)
      positionChanged(std::move(board));
    if (session == engine.generation())
      advanceTurn();
  }

  // Return whether the caller can continue using the same engine session.
  bool setState(const QString &message, Phase next = Phase::Busy) {
    const auto session = engine.generation();
    if (next != Phase::Finished) {
      pendingResult = {};
      estimateCode.clear();
      details.reset();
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
    if (!setState(playerName(turn()) + "..."))
      return;
    applyMove(move);
  }

public:
  std::function<void(QString, Phase)> status;
  std::function<void(Position)> positionChanged;

  const GameHistory &history() const { return record; }
  Stone turn() const { return turns.turn(); }
  bool busy() const { return phase == Phase::Busy; }
  const std::optional<GoScore> &scoreDetails() const { return details; }

  QString scoreSummary() const {
    if (phase != Phase::Finished)
      return {};
    const auto moves = record.moveCount() == 1
                           ? QString("1 move")
                           : QString("%1 moves").arg(record.moveCount());
    if (turns.lastMove() != resignMove)
      return turns.finished() ? "Both players passed  -  " + moves : moves;
    if (estimateCode.isEmpty() || estimateCode == "?")
      return "Score estimate unavailable  -  " + moves;
    const auto color =
        estimateCode.startsWith('B') ? Stone::Black : Stone::White;
    const auto lead = estimateCode == "0"
                          ? QString("Draw")
                          : playerName(color) + " " + estimateCode.mid(1);
    return "Estimated score at resignation  -  " + lead + "  -  " + moves;
  }

  bool canUndo() const {
    return (phase == Phase::Ready || phase == Phase::Thinking ||
            phase == Phase::MoveLimit || phase == Phase::Finished) &&
           turns.moves.size() >= undoCount();
  }

  void undo() {
    if (!canUndo())
      return;
    const bool thinking = phase == Phase::Thinking;
    const int count = undoCount();
    if (!setState("Undoing..."))
      return;
    // GNU Go can discard old moves from its undo history in long games.
    auto replayUndo = [this, count] {
      turns.undo(count);
      startEngine(true);
    };
    if (thinking || !engine.isActive())
      return replayUndo();
    engine.send(
        "gg-undo " + QString::number(count),
        [this, count](QString) {
          turns.undo(count);
          refresh();
        },
        replayUndo);
  }

  void resign() { sendMove(resignMove); }

  void play(QPoint p) {
    if (phase != Phase::Ready || !onBoard(p, settings.size))
      return;
    const auto &board = record.positions.last();
    if (board.black.contains(p) || board.white.contains(p)) {
      setState(playerName(turn()) + " to play - Occupied", Phase::Ready);
      return;
    }
    sendMove(Move::place(p));
  }

  void pass() { sendMove(passMove); }

  void stop() {
    startupTimeout.stop();
    phase = Phase::Stopped;
    engine.stop();
  }

  void start(const GoSettings &options, Stone opponent, GameReplay replay = {},
             const QString &program = "gnugo") {
    executable = program;
    settings = options;
    computer = opponent;
    turns = {};
    record = {};
    pendingReplay = std::move(replay);
    if (setState("Starting GNU Go..."))
      startEngine(false);
  }

  Go() {
    startupTimeout.setSingleShot(true);
    connect(&startupTimeout, &QTimer::timeout, this,
            [this] { fail("GNU Go startup timed out - Start a new game"); });
    engine.error = [this](QString message) {
      // Gtp has already stopped the engine.
      startupTimeout.stop();
      if (!pendingResult.text.isEmpty())
        return finishReview(false);
      if (phase == Phase::Finished)
        return;
      setState(message, Phase::Stopped);
    };
    engine.illegalMove = [this] {
      // Startup covers both file restoration and replay after Undo.
      if (startupTimeout.isActive())
        return fail("Cannot restore Go position - Start a new game");
      setState(playerName(turn()) + " to play - Illegal move", Phase::Ready);
    };
  }
};
