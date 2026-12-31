#include "fake_gnugo.hpp"
#include "game_record.hpp"
#include "go.hpp"
#include "helpers.hpp"
#include "sgf_reader.hpp"
#include <QCoreApplication>
#include <QEventLoop>
#include <cassert>
#include <utility>

static void checkEngineError(const QByteArray &command,
                             const QByteArray &response,
                             const QString &expected, int handicap = 0) {
  FakeGnuGo engine(command, response);
  QEventLoop loop;
  Go go;
  QString result;
  go.positionChanged = [](Position) { qFatal("Unexpected board update"); };
  go.status = [&](QString message, Go::Phase phase) {
    assert(phase != Go::Phase::Ready);
    if (phase == Go::Phase::Stopped) {
      result = message;
      loop.quit();
    }
  };
  go.start(GoSettings{.handicap = handicap}, Stone::Black);
  waitForReply(loop);
  assert(result == expected && !go.history().inProgress() && !go.canUndo());
  const auto args = engine.arguments();
  assert(args.contains("--resign-allowed") && !args.contains("--never-resign"));
}

static void checkComputerResignation(Stone computer) {
  FakeGnuGo engine(computer == Stone::Black ? "genmove black" : "genmove white",
                   "= RESIGN");
  QEventLoop loop;
  Go go;
  Position board;
  Go::Phase phase{};
  go.positionChanged = [&](Position position) { board = std::move(position); };
  go.status = [&](QString, Go::Phase next) {
    phase = next;
    if (phase != Go::Phase::Busy && phase != Go::Phase::Thinking)
      loop.quit();
  };
  go.start(GoSettings{.size = 9}, computer);
  waitForReply(loop);
  if (computer == Stone::White) {
    assert(phase == Go::Phase::Ready);
    go.play({3, 5});
    waitForReply(loop);
  }
  const auto &history = go.history();
  assert(phase == Go::Phase::Finished && !history.inProgress());
  assert(history.result.code == (computer == Stone::Black ? "W+R" : "B+R"));
  assert(board.lastMove == resignMove);
  if (computer == Stone::Black) {
    assert(go.scoreSummary() ==
           "Estimated score at resignation  -  White +6.5  -  1 move");
    assert(go.scoreDetails() && go.scoreDetails()->matches);
    assert(history.marks.empty());
    assert(!go.canUndo() && history.positions.size() == 2);
    return;
  }
  assert(go.scoreSummary() ==
         "Estimated score at resignation  -  White +4.2  -  2 moves");
  assert(go.scoreDetails() && go.scoreDetails()->estimated &&
         !go.scoreDetails()->matches);
  assert(!history.marks.empty() && go.canUndo() &&
         history.positions.size() == 3);
  go.undo();
  waitForReply(loop);
  assert(phase == Go::Phase::Ready && go.turn() == Stone::Black);
  assert(history.positions.size() == 1 && history.result.code.isEmpty());
  assert(history.marks.empty());
}

static void checkResignationEstimate(const QByteArray &command,
                                     const QByteArray &response,
                                     const QString &expected,
                                     bool expectMarks = false) {
  FakeGnuGo engine(command, response);
  QEventLoop loop;
  Go go;
  Go::Phase phase{};
  go.status = [&](QString, Go::Phase next) {
    phase = next;
    if (phase != Go::Phase::Busy)
      loop.quit();
  };
  go.start(GoSettings{.size = 9, .handicap = 2}, Stone::Empty);
  waitForReply(loop);
  go.resign();
  waitForReply(loop);
  const auto &history = go.history();
  assert(phase == Go::Phase::Finished && go.canUndo());
  assert(history.result.code == "B+R" && !history.marks.empty() == expectMarks);
  assert(go.scoreSummary() == expected + "  -  1 move");
  assert(go.scoreDetails().has_value() == expectMarks);
  go.undo();
  assert(go.scoreSummary().isEmpty() && !go.scoreDetails());
  waitForReply(loop);
  assert(phase == Go::Phase::Ready && go.turn() == Stone::White);
  assert(history.positions.size() == 1 && history.result.code.isEmpty());
}

static void checkEngineResponses() {
  static QtMessageHandler previous;
  previous = qInstallMessageHandler([](QtMsgType type,
                                       const QMessageLogContext &context,
                                       const QString &message) {
    if (type == QtWarningMsg &&
        (message == R"(Invalid GNU Go vertex: "Z99")" ||
         message == R"(GNU Go response: "? unknown command")"))
      return;
    previous(type, context, message);
  });
  const QString invalid = "Invalid GNU Go response - Start a new game";
  checkEngineError("genmove black", "= Z99", invalid);
  checkEngineError("fixed_handicap 2", "= D4 Z99", invalid, 2);
  for (auto reply : {"=", "= D4", "= D4 Q16 K10", "= D4 D4"})
    checkEngineError("fixed_handicap 2", reply,
                     "Invalid GNU Go handicap - Start a new game", 2);
  checkEngineError("list_stones black", "= D4 Z99", invalid);
  checkEngineError("list_stones white", "= Z99", invalid);
  checkEngineError("clear_board", "? unknown command",
                   "GNU Go error - Start a new game");
  qInstallMessageHandler(previous);

  checkEngineError("clear_board", {}, "GNU Go stopped - Start a new game");
}

static void checkOpeningPasses(const GoSettings &settings,
                               const QString &expected,
                               Stone computer = Stone::Empty) {
  QEventLoop loop;
  Go go;
  Go::Phase phase{};
  QString status;
  go.positionChanged = [&](Position board) {
    assert(board.black.size() == settings.handicap && board.white.empty());
  };
  go.status = [&](QString message, Go::Phase next) {
    phase = next;
    status = message;
    if (phase == Go::Phase::Ready || phase == Go::Phase::Finished ||
        phase == Go::Phase::Stopped)
      loop.quit();
  };
  go.start(settings, computer);
  waitForReply(loop);
  assert(phase == Go::Phase::Ready && !go.canUndo());
  if (computer == Stone::Empty) {
    go.pass();
    waitForReply(loop);
    assert(phase == Go::Phase::Ready && go.canUndo());
  }
  go.pass();
  waitForReply(loop);
  const auto &history = go.history();
  assert(phase == Go::Phase::Finished && go.canUndo() && !history.inProgress());
  assert(status == expected);
  assert(history.result.text == expected && history.positions.size() == 3);
  assert(history.positions.first().black.size() == settings.handicap);
  assert(history.positions.at(1).lastMove == passMove);
  assert(history.positions.last().lastMove == passMove);
  assert(history.marks.empty());
  // Only the opening pair without handicap has a known score breakdown.
  assert(go.scoreDetails().has_value() == (settings.handicap == 0));
  go.play({4, 4});
  go.pass();
  go.resign();
  assert(phase == Go::Phase::Finished && status == expected);

  go.undo();
  assert(phase == Go::Phase::Busy && !go.canUndo());
  waitForReply(loop);
  assert(phase == Go::Phase::Ready && go.turn() != computer);
  assert(go.canUndo() == (computer == Stone::Empty));
  assert(history.result.text.isEmpty() && history.result.code.isEmpty());
  assert(history.positions.size() == (computer == Stone::White ? 1 : 2));
  if (computer == Stone::White) {
    // The computer replied to Black's pass, so both passes are gone.
    assert(!history.inProgress() && status == "Black to play");
  } else {
    // Only the second pass was undone, even if the computer passed first.
    assert(history.inProgress() && status.contains("Opponent passed"));
    assert(go.turn() == (settings.handicap ? Stone::Black : Stone::White));
  }
}

static void checkOpeningScores() {
  GoSettings settings{.size = 9};
  checkOpeningPasses(settings, "White wins by 6.5 points");
  for (Stone computer : {Stone::Black, Stone::White}) {
    FakeGnuGo engine("genmove " + gtp::color(computer).toLatin1(), "= pass");
    checkOpeningPasses(settings, "White wins by 6.5 points", computer);
  }
  settings = {.size = 9, .rules = Rules::Chinese};
  checkOpeningPasses(settings, "White wins by 7.5 points");
  settings.setKomi(0);
  checkOpeningPasses(settings, "Draw");
  settings.setKomi(-1);
  checkOpeningPasses(settings, "Black wins by 1 point");

  // Handicap stones are on the board even when both players pass immediately.
  settings.handicap = 2;
  // A rejected list, malformed vertex or engine exit discards partial marks
  // but must leave the score and Undo available.
  for (const auto &response : {"? unknown command", "= J9 Z99", ""}) {
    FakeGnuGo engine("final_status_list white_territory", response);
    checkOpeningPasses(settings, "Black wins by 12.5 points");
  }
}

static void checkRestartWhileThinking() {
  QEventLoop loop;
  Go go;
  const GoSettings settings{.size = 9, .level = 0};
  Go::Phase currentPhase{};
  go.status = [&](QString, Go::Phase phase) {
    currentPhase = phase;
    if (phase != Go::Phase::Busy &&
        (phase != Go::Phase::Thinking || go.canUndo()))
      loop.quit();
  };
  go.start(settings, Stone::Black);
  waitForReply(loop);
  assert(currentPhase == Go::Phase::Ready && go.turn() == Stone::White &&
         go.history().moveCount() == 1 && !go.canUndo());

  go.pass();
  waitForReply(loop);
  assert(currentPhase == Go::Phase::Thinking && go.canUndo());
  go.start(settings, Stone::Empty);
  waitForReply(loop);
  assert(currentPhase == Go::Phase::Ready && go.turn() == Stone::Black &&
         !go.canUndo());
}

static void checkRestartFromStatus() {
  // A status callback can replace the game while an operation is starting.
  // The interrupted operation must never send a command to the new engine.
  for (const QString &interrupt :
       {QString("Starting GNU Go..."), QString("White..."),
        QString("Undoing..."), QString("Scoring...")}) {
    QEventLoop loop;
    Go go;
    bool restarted = false;
    go.status = [&](const QString &message, Go::Phase phase) {
      if (!restarted && message == interrupt) {
        restarted = true;
        go.start(GoSettings{.size = 9}, Stone::Empty);
      } else if (phase == Go::Phase::Ready) {
        loop.quit();
      } else {
        assert(phase == Go::Phase::Busy);
      }
    };
    go.start(GoSettings{.size = 9, .handicap = 2}, Stone::Empty);
    waitForReply(loop);
    if (!restarted) {
      go.pass();
      waitForReply(loop);
    }
    if (!restarted) {
      if (interrupt == "Undoing...")
        go.undo();
      else
        go.pass();
      waitForReply(loop);
    }
    assert(restarted && go.turn() == Stone::Black && !go.canUndo());
    assert(go.history().moveCount() == 0 &&
           go.history().positions.first().black.empty());
    go.play({4, 4});
    waitForReply(loop);
    assert(go.history().moveCount() == 1 && go.turn() == Stone::White);
    assert(go.history().positions.last().black == QList<QPoint>({{4, 4}}));
  }
}

static void checkScoringAndUndo() {
  QEventLoop loop;
  Go go;
  const GoSettings settings{.size = 9, .level = 0};
  Go::Phase currentPhase{};
  QString status;
  int stones = 0;
  go.positionChanged = [&](Position p) {
    stones = p.black.size() + p.white.size();
  };
  go.status = [&](QString message, Go::Phase phase) {
    currentPhase = phase;
    status = message;
    if (phase == Go::Phase::Ready || phase == Go::Phase::Finished ||
        phase == Go::Phase::Stopped)
      loop.quit();
  };

  go.start(settings, Stone::Empty);
  waitForReply(loop);
  assert(!go.history().inProgress());
  go.undo();
  go.play({settings.size, 0});
  assert(currentPhase == Go::Phase::Ready && status == "Black to play");
  go.play({4, 0});
  waitForReply(loop);
  go.play({4, 0});
  assert(status == "White to play - Occupied");
  assert(currentPhase == Go::Phase::Ready && go.turn() == Stone::White &&
         stones == 1);
  go.play({5, 0});
  waitForReply(loop);
  assert(currentPhase == Go::Phase::Ready && go.turn() == Stone::Black &&
         stones == 2);
  go.play({5, 0});
  assert(status == "Black to play - Occupied" && stones == 2);
  assert(go.turn() == Stone::Black && go.history().moveCount() == 2);
  // Fill columns E and F. Black surrounds 36 points and White surrounds 27.
  for (int y = 1; y < settings.size; ++y) {
    go.play({4, y});
    waitForReply(loop);
    go.play({5, y});
    waitForReply(loop);
  }
  assert(stones == 18);
  go.pass();
  waitForReply(loop);
  go.pass();
  waitForReply(loop);
  assert(currentPhase == Go::Phase::Finished && go.canUndo() &&
         !go.history().inProgress());
  assert(status == "Black wins by 2.5 points");
  assert(go.history().result.code == "B+2.5");
  const auto &marks = go.history().marks;
  assert(marks.blackTerritory.size() == 36 &&
         marks.whiteTerritory.size() == 27);
  assert(marks.blackTerritory.contains({0, 0}) &&
         marks.whiteTerritory.contains({8, 8}) && marks.dead.empty());

  go.undo();
  assert(!marks.empty());
  waitForReply(loop);
  assert(marks.empty());
  assert(currentPhase == Go::Phase::Ready && stones == 18 &&
         go.history().inProgress());
  assert(status == "White to play - Opponent passed");
  go.pass();
  waitForReply(loop);
  assert(currentPhase == Go::Phase::Finished &&
         status == "Black wins by 2.5 points");
  assert(marks.blackTerritory.size() == 36);
  go.undo();
  waitForReply(loop);
  // White B5 is dead inside Black's territory but remains on the board.
  go.play({1, 4});
  waitForReply(loop);
  assert(stones == 19 && status == "Black to play");
  go.pass();
  waitForReply(loop);
  go.pass();
  waitForReply(loop);
  assert(status == "Black wins by 3.5 points" && stones == 19);
  assert(marks.dead.size() == 1 && marks.dead.first() == QPoint(1, 4));
  assert(marks.blackTerritory.size() == 35 &&
         !marks.blackTerritory.contains({1, 4}));
  const auto &details = go.scoreDetails();
  assert(details && details->matches && !details->estimated);
  assert(details->black.territory == 36 && details->black.deadOpponents == 1);
  assert(details->black.total(settings.rules) == 37 &&
         details->white.total(settings.rules) == 33.5);
  go.undo();
  assert(!details);
  waitForReply(loop);
  go.undo();
  waitForReply(loop);
  assert(stones == 19 && marks.empty());
  go.resign();
  waitForReply(loop);
  assert(currentPhase == Go::Phase::Finished &&
         status == "White wins by resignation");
  assert(go.scoreSummary().startsWith(
      "Estimated score at resignation  -  Black +"));
  assert(marks.dead.contains({1, 4}));
  assert(details && details->estimated);
  assert(go.canUndo() && !go.history().inProgress());
  assert(go.history().result.code == "W+R");
  assert(go.history().positions.last().lastMove == resignMove && stones == 19);
  go.undo();
  waitForReply(loop);
  assert(currentPhase == Go::Phase::Ready && status == "Black to play");
  assert(stones == 19 && go.history().result.code.isEmpty() && marks.empty());
}

static auto quitWhenReady(QEventLoop &loop, QString *status = nullptr) {
  return [&loop, status](QString message, Go::Phase phase) {
    if (phase == Go::Phase::Stopped)
      qFatal("%s", qPrintable(message));
    if (phase == Go::Phase::Ready) {
      if (status)
        *status = message;
      loop.quit();
    }
  };
}

static void checkComputerPass() {
  FakeGnuGo engine("genmove black", "= pass");
  Go go;
  QEventLoop loop;
  QString status;
  int updates = 0;
  go.status = quitWhenReady(loop, &status);
  go.positionChanged = [&](Position board) {
    ++updates;
    assert(board.black.empty() && board.white.empty() &&
           board.lastMove == passMove);
  };
  go.start(GoSettings{.neverResign = true}, Stone::Black);
  waitForReply(loop);
  const auto args = engine.arguments();
  assert(args.contains("--never-resign") && !args.contains("--resign-allowed"));
  assert(updates == 1 && go.turn() == Stone::White &&
         go.history().inProgress());
  assert(status == "White to play - Opponent passed");
}

static void checkThinkingUndo(Stone computer, int handicap) {
  QEventLoop loop;
  Go go;
  Position board;
  Go::Phase phase{};
  bool interrupt = false;
  int updates = 0;
  go.positionChanged = [&](Position p) {
    board = std::move(p);
    ++updates;
  };
  go.status = [&](QString message, Go::Phase next) {
    phase = next;
    if (phase == Go::Phase::Stopped || phase == Go::Phase::Finished)
      qFatal("%s", qPrintable(message));
    if (phase == Go::Phase::Thinking)
      assert(go.canUndo() == go.history().inProgress());
    if (phase == Go::Phase::Ready ||
        (interrupt && phase == Go::Phase::Thinking))
      loop.quit();
  };
  go.start(
      GoSettings{
          .size = 9, .level = 0, .handicap = handicap, .rules = Rules::Chinese},
      computer);
  waitForReply(loop);
  const auto opening = board;
  assert(!go.canUndo());

  auto cancelReply = [&](Position before) {
    interrupt = true;
    QPoint move(3, 4);
    while (before.black.contains(move) || before.white.contains(move))
      ++move.rx();
    go.play(move);
    waitForReply(loop);
    assert(phase == Go::Phase::Thinking && go.canUndo());
    interrupt = false;
    const int previousUpdates = updates;
    const auto beforeUndo = go.history().positions.size();
    go.undo();
    assert(phase == Go::Phase::Busy && !go.canUndo());
    go.undo();
    waitForReply(loop);
    assert(phase == Go::Phase::Ready && go.turn() == opposite(computer));
    assert(updates == previousUpdates + 1);
    assert(go.history().positions.size() == beforeUndo - 1);
    assert(go.history().positions.last().lastMove == before.lastMove);
    assert(board.black == before.black && board.white == before.white &&
           board.lastMove == before.lastMove);
  };

  cancelReply(opening);
  assert(!go.canUndo());
  // Retain a pass and an actual computer reply across the next interruption.
  go.pass();
  waitForReply(loop);
  cancelReply(board);
  assert(go.canUndo());
  go.undo();
  waitForReply(loop);
  assert(!go.canUndo() && board.black == opening.black &&
         board.white == opening.white && board.lastMove == opening.lastMove);
}

static void checkUndoDuringRefresh() {
  QEventLoop loop;
  Go go;
  bool undoRequested = false;
  bool restored = false;
  go.status = quitWhenReady(loop);
  go.positionChanged = [&](Position board) {
    if (!board.white.empty()) {
      // The reply is recorded, but refresh() hasn't advanced the turn yet.
      assert(!undoRequested && go.canUndo());
      undoRequested = true;
      go.undo();
    } else if (undoRequested) {
      assert(board.black.empty() && board.lastMove.kind == Move::Start);
      restored = true;
    }
  };
  go.start(GoSettings{.size = 9, .level = 0}, Stone::White);
  waitForReply(loop);
  go.play({4, 4});
  waitForReply(loop);
  // Only the replacement engine may announce that play can resume.
  assert(restored);
  assert(go.turn() == Stone::Black && !go.history().inProgress() &&
         !go.canUndo());
}

static void checkLongGoGame() {
  auto saved =
      SgfReader::read("(;SZ[9]QK[disabled]QL[0]QN[1]" + longGoMoves() + ")");
  assert(saved.error.isEmpty());
  Go go;
  QEventLoop loop;
  Go::Phase phase{};
  go.status = [&](QString, Go::Phase next) {
    phase = next;
    if (next != Go::Phase::Busy && next != Go::Phase::Thinking)
      loop.quit();
  };
  const auto &history = go.history();
  go.start(saved.settings.go, Stone::Empty, saved.replay);
  waitForReply(loop);
  assert(phase == Go::Phase::MoveLimit && history.inProgress());
  go.play({0, 0});
  go.pass();
  go.resign();
  assert(phase == Go::Phase::MoveLimit &&
         history.moves() == saved.replay.moves);

  // Undo past GNU Go's retained history, checking each restored capture.
  const auto positions = history.positions;
  for (int i = SavedGame::maxMoves - 1; i >= 0; --i) {
    assert(go.canUndo());
    go.undo();
    waitForReply(loop);
    assert(phase == Go::Phase::Ready && history.moveCount() == i);
    const auto &board = history.positions.last();
    assert(board.black == positions.at(i).black &&
           board.white == positions.at(i).white &&
           board.lastMove == positions.at(i).lastMove);
  }
  assert(!go.canUndo() && go.turn() == Stone::Black);

  // A computer reply can use the final move. Undo takes back the pair.
  saved.replay.moves.removeLast();
  go.start(saved.settings.go, Stone::White, saved.replay);
  waitForReply(loop);
  assert(phase == Go::Phase::MoveLimit &&
         history.moveCount() == SavedGame::maxMoves);
  go.undo();
  waitForReply(loop);
  assert(phase == Go::Phase::Ready &&
         history.moveCount() == SavedGame::maxMoves - 2);

  // Two passes ending exactly at the limit still restore the saved score.
  saved.replay.moves.last() = passMove;
  saved.replay.moves.append(passMove);
  saved.replay.result = goResult(6.5);
  go.start(saved.settings.go, Stone::Empty, saved.replay);
  waitForReply(loop);
  assert(phase == Go::Phase::Finished && history.result.code == "W+6.5");
}

static void checkFailedUndoKeepsScore() {
  FakeGnuGo engine("gg-undo 1", {});
  Go go;
  QEventLoop loop;
  Go::Phase phase{};
  go.status = [&](QString, Go::Phase next) {
    phase = next;
    if (phase != Go::Phase::Busy)
      loop.quit();
  };
  GameReplay replay;
  replay.moves = {Move::place({3, 5}), passMove, passMove};
  go.start(GoSettings{.size = 9}, Stone::Empty, replay);
  waitForReply(loop);
  const auto &history = go.history();
  const auto marks = history.marks;
  assert(phase == Go::Phase::Finished && !marks.empty());
  go.undo();
  waitForReply(loop);
  assert(phase == Go::Phase::Stopped && history.moves() == replay.moves);
  assert(history.result.code == "B+12.5" && history.marks == marks);
}

static void checkRejectedUndo() {
  FakeGnuGo engine("gg-undo 2", "? cannot undo");
  Go go;
  QEventLoop loop;
  go.status = quitWhenReady(loop);
  GameReplay replay;
  replay.moves = {Move::place({3, 5}), passMove};
  go.start(GoSettings{.size = 9}, Stone::White, replay);
  waitForReply(loop);
  assert(go.history().moveCount() == 2);
  go.undo();
  waitForReply(loop);
  assert(!go.canUndo() && go.turn() == Stone::Black);
  assert(go.history().moveCount() == 0 &&
         go.history().positions.last().black.empty());
}

static void checkRejectedReplay() {
  // The fake computer opens at D4 but rejects that move on replay.
  FakeGnuGo engine("play black D4", "? illegal move");
  Go go;
  QEventLoop loop;
  QString status;
  Go::Phase currentPhase{};
  go.status = [&](QString message, Go::Phase phase) {
    currentPhase = phase;
    status = message;
    if (phase == Go::Phase::Thinking && go.canUndo())
      go.undo();
    if (phase == Go::Phase::Ready || phase == Go::Phase::Stopped)
      loop.quit();
  };
  go.start({}, Stone::Black);
  waitForReply(loop);
  assert(status == "White to play");
  go.pass();
  waitForReply(loop);
  assert(status == "Cannot restore Go position - Start a new game");
  assert(currentPhase == Go::Phase::Stopped && !go.canUndo());
  // The last published moves are still available to save after an engine error.
  assert(go.history().inProgress());

  // A replay must stop at two passes, even if the caller supplies more moves.
  GameReplay replay;
  replay.moves = {passMove, passMove, resignMove};
  go.start({}, Stone::Empty, replay);
  waitForReply(loop);
  assert(status == "Cannot restore Go position - Start a new game");
  assert(go.history().positions.size() == 3 && !go.canUndo());
}

static void checkCaptureAndKo() {
  Go go;
  QEventLoop loop;
  Position board;
  QString status;
  go.positionChanged = [&](Position p) { board = std::move(p); };
  go.status = quitWhenReady(loop, &status);
  go.start(GoSettings{.size = 9}, Stone::Empty);
  waitForReply(loop);
  auto play = [&](const char *move) {
    go.play(gtp::point(9, move));
    waitForReply(loop);
  };
  // B7 captures B8, leaving a single liberty at B8.
  for (auto move : {"A8", "B8", "B9", "A7", "C8", "C7", "J1", "B6"})
    play(move);
  const auto before = board;
  play("B7");
  assert(!board.white.contains(gtp::point(9, "B8")) &&
         board.lastMove.point == gtp::point(9, "B7"));
  Settings settings;
  settings.go.size = 9;
  settings.computer = Stone::Empty;
  const auto saved =
      SgfReader::read(GameRecord(go.history(), settings).sgf().toUtf8());
  assert(saved.error.isEmpty());
  go.start(saved.settings.go, saved.settings.computer, saved.replay);
  waitForReply(loop);
  // The capture and ko restriction must survive a save and load.
  play("B8");
  assert(status.contains("Illegal") &&
         board.lastMove.point == gtp::point(9, "B7"));
  const auto &snapshots = go.history().positions;
  assert(snapshots.size() == 10 && snapshots.first().black.empty());
  assert(snapshots.at(8).white.contains(gtp::point(9, "B8")));
  assert(!snapshots.last().white.contains(gtp::point(9, "B8")));
  // Resume just after the capture. The later move no longer lifts ko.
  play("J2");
  assert(snapshots.size() == 11);
  go.start(settings.go, settings.computer, go.history().replayThrough(9));
  waitForReply(loop);
  play("B8");
  assert(status.contains("Illegal") && snapshots.size() == 10);
  go.undo();
  waitForReply(loop);
  assert(board.black == before.black && board.white == before.white);
  assert(board.lastMove == before.lastMove);
  assert(snapshots.size() == 9 && snapshots.last().white == before.white);
}

static void checkRestoredHandicap() {
  QEventLoop loop;
  Go go;
  go.status = quitWhenReady(loop);
  const GoSettings options{.size = 9, .level = 0, .handicap = 2};
  GameReplay replay;
  replay.moves = {Move::place({4, 4}), Move::place({0, 0}), passMove};
  replay.handicap = {{6, 2}, {2, 6}};
  go.start(options, Stone::White, replay);
  waitForReply(loop);
  const auto &history = go.history();
  assert(history.positions.size() == 4 &&
         history.positions.first().black.size() == 2);
  assert(history.positions.at(1).white == QList<QPoint>({{4, 4}}));
  assert(history.positions.at(2).black.contains({0, 0}));
  assert(go.turn() == Stone::Black && go.canUndo());
  go.undo();
  waitForReply(loop);
  assert(history.positions.size() == 2 && !go.canUndo());

  auto opening = history.replayThrough(0);
  opening.handicap.swapItemsAt(0, 1);
  go.start(options, Stone::Empty, opening);
  waitForReply(loop);
  assert(go.turn() == Stone::White && history.positions.size() == 1);
  assert(history.positions.first().black.size() == 2);

  go.status = [&](QString, Go::Phase phase) {
    assert(phase != Go::Phase::Thinking);
    if (phase != Go::Phase::Busy)
      loop.quit();
  };
  replay.moves.append(resignMove);
  go.start(options, Stone::Black, replay);
  waitForReply(loop);
  assert(history.result.text == "White wins by resignation" && go.canUndo());
  assert(history.positions.size() == 5 &&
         history.positions.last().lastMove == resignMove);
  go.undo();
  waitForReply(loop);
  assert(history.positions.size() == 3 && history.result.code.isEmpty());
  assert(go.turn() == Stone::White &&
         history.positions.last().black.contains({0, 0}));
  for (const auto &stones :
       {QList<QPoint>{{1, 1}, {2, 2}}, QList<QPoint>{{6, 2}}}) {
    replay.handicap = stones;
    go.start(options, Stone::Empty, replay);
    waitForReply(loop);
    assert(history.result.code.isEmpty() && history.positions.size() == 1);
  }
}

static void checkChineseHandicapScore() {
  QEventLoop loop;
  Go go;
  go.status = [&](QString, Go::Phase phase) {
    if (phase != Go::Phase::Busy)
      loop.quit();
  };
  Settings settings;
  settings.computer = Stone::Empty;
  settings.go = {.size = 9, .level = 0, .handicap = 4, .rules = Rules::Chinese};
  GameReplay replay;
  replay.moves = {passMove, passMove};
  go.start(settings.go, settings.computer, replay);
  waitForReply(loop);
  assert(go.scoreDetails() && go.scoreDetails()->matches);
  assert(go.scoreDetails()->white.compensation == 4);
  const auto saved =
      SgfReader::read(GameRecord(go.history(), settings).sgf().toUtf8());
  assert(saved.error.isEmpty() && saved.skipped.isEmpty());
  go.start(saved.settings.go, saved.settings.computer, saved.replay);
  waitForReply(loop);
  assert(go.history().result.imported && go.scoreDetails() &&
         go.scoreDetails()->matches &&
         go.scoreDetails()->white.compensation == 4);
}

static void checkRestoredScore() {
  const auto saved =
      SgfReader::read("(;FF[4]GM[1]SZ[9]KM[6.5]RE[B+2.5];B[];W[]TB[aa]TW[bb])");
  assert(saved.error.isEmpty() && saved.skipped.isEmpty());
  QEventLoop loop;
  Go go;
  go.status = [&](QString, Go::Phase phase) {
    if (phase != Go::Phase::Busy)
      loop.quit();
  };
  go.start(saved.settings.go, saved.settings.computer, saved.replay);
  waitForReply(loop);
  assert(go.history().result.code == "W+6.5" && go.history().marks.empty());
  assert(!go.history().result.imported);
  go.undo();
  waitForReply(loop);
  assert(go.history().result.code.isEmpty() && go.history().marks.empty());
  go.pass();
  waitForReply(loop);
  assert(go.history().result.code == "W+6.5" && go.history().marks.empty());
}

static void checkEngineRecovery() {
  QEventLoop loop;
  Gtp engine;
  QStringList errors;
  engine.error = [&](const QString &message) {
    errors.append(message);
    loop.quit();
  };

  // Output without a pending command must not leak into the next session.
  engine.started = [] {};
  engine.start({"--version"});
  waitForReply(loop);
  assert(!engine.isActive() && errors.size() == 1);
  assert(errors.last().startsWith("GNU Go stopped"));

  engine.started = [&] {
    engine.send("clear_board",
                [](QString) { qFatal("Unexpected reply after crash"); });
  };
  {
    FakeGnuGo crash("clear_board", "crash");
    engine.start({"--mode", "gtp"});
    waitForReply(loop);
    assert(!engine.isActive() && errors.size() == 2);
    assert(errors.last().startsWith("GNU Go error"));
  }

  QString name;
  engine.started = [&] {
    engine.send("name", [&](QString reply) {
      name = std::move(reply);
      loop.quit();
    });
  };
  engine.start({"--mode", "gtp"});
  waitForReply(loop);
  assert(engine.isActive() && name == "GNU Go" && errors.size() == 2);
}

static void checkResponseTimeout() {
  QEventLoop loop;
  Gtp gtp(100);
  QString error;
  // GTP ignores comments, so this deliberately leaves a reply pending.
  gtp.started = [&] {
    gtp.send("# no reply",
             [](QString) { qFatal("Unexpected reply to GTP comment"); });
  };
  gtp.error = [&](QString message) {
    error = message;
    loop.quit();
  };
  gtp.start({"--mode", "gtp"});
  waitForReply(loop);
  assert(error.contains("timed out"));
  error.clear();
  gtp.send("clear_board", [](QString) { qFatal("Reply from stopped engine"); });
  assert(error.isEmpty());
}

static void checkMissingEngine() {
  QEventLoop loop;
  Go go;
  QString error;
  go.status = [&](QString message, Go::Phase phase) {
    assert(phase != Go::Phase::Ready);
    if (phase == Go::Phase::Stopped) {
      error = message;
      loop.quit();
    }
  };
  ScopedPath missing("/nonexistent");
  go.start({}, Stone::Empty);
  if (error.isEmpty())
    waitForReply(loop);
  // A resignation confirmed after engine failure must preserve the error.
  go.resign();
  assert(error.contains("Check Settings -> GNU Go executable"));
}

static void checkOpening(Go &go, int handicap, Stone computer, Stone expected) {
  QEventLoop loop;
  int updates = 0;
  const GoSettings settings{.size = 9, .level = 0, .handicap = handicap};
  go.status = quitWhenReady(loop);
  go.positionChanged = [&](Position p) {
    auto &[black, white, last, line] = p;
    assert(black.size() == handicap);
    assert(black.contains(QPoint(6, 2)) && black.contains(QPoint(2, 6)));
    if (updates++ == 0) {
      assert(white.empty() && last.kind == Move::Start);
    } else {
      assert(white.size() == 1 && white.contains(last.point));
    }
  };
  go.start(settings, computer);
  waitForReply(loop);
  assert(go.turn() == expected);
  assert(updates == (handicap ? (computer == Stone::White ? 2 : 1) : 0));
  go.stop();
}

static void checkUndo(Stone computer) {
  Go go;
  GoSettings settings{.size = 9,
                      .level = 0,
                      .handicap = 2,
                      .rules = computer == Stone::White ? Rules::Chinese
                                                        : Rules::Japanese};
  QEventLoop loop;
  QString status;
  Position board;
  go.positionChanged = [&](Position p) { board = std::move(p); };
  go.status = quitWhenReady(loop, &status);
  go.start(settings, computer);
  waitForReply(loop);
  assert(!go.canUndo());
  const auto opening = board;
  if (computer == Stone::Empty)
    go.play({4, 4});
  else
    go.play(board.white.contains(QPoint(0, 8)) ? QPoint(8, 0) : QPoint(0, 8));
  waitForReply(loop);
  assert(go.canUndo());
  if (computer == Stone::Empty) {
    go.pass();
    waitForReply(loop);
    go.play({3, 5});
    waitForReply(loop);
    go.undo();
    waitForReply(loop);
    assert(go.turn() == Stone::White && board.lastMove == passMove);
    assert(status.contains("Opponent passed"));
    go.undo();
    waitForReply(loop);
    assert(go.turn() == Stone::Black && board.lastMove.point == QPoint(4, 4));
  }
  go.undo();
  waitForReply(loop);
  assert(!go.canUndo() && board.black == opening.black &&
         board.white == opening.white && board.lastMove == opening.lastMove);
  assert(go.turn() == (computer == Stone::Empty ? Stone::White : Stone::Black));
  go.stop();
}

static void checkOpenings() {
  Go go;
  checkOpening(go, 2, Stone::Empty, Stone::White);
  checkOpening(go, 9, Stone::Black, Stone::White);
  checkOpening(go, 3, Stone::White, Stone::Black);
  checkOpening(go, 0, Stone::Empty, Stone::Black);
}

int main(int argc, char **argv) {
  QCoreApplication app(argc, argv);
  checkMissingEngine();
  checkEngineResponses();
  checkComputerResignation(Stone::Black);
  checkComputerResignation(Stone::White);
  for (auto reply : {"? unknown command", "= unknown", ""})
    checkResignationEstimate("estimate_score", reply,
                             "Score estimate unavailable");
  checkResignationEstimate("final_status_list white_territory", "",
                           "Estimated score at resignation  -  White +4.2");
  checkResignationEstimate("estimate_score", "= W+0.0",
                           "Estimated score at resignation  -  Draw", true);
  checkComputerPass();
  for (auto computer : {Stone::Black, Stone::White}) {
    checkThinkingUndo(computer, 0);
    checkThinkingUndo(computer, 2);
  }
  checkUndoDuringRefresh();
  checkLongGoGame();
  checkFailedUndoKeepsScore();
  checkRejectedUndo();
  checkRejectedReplay();
  checkEngineRecovery();
  checkResponseTimeout();
  checkOpeningScores();
  checkRestartWhileThinking();
  checkRestartFromStatus();
  checkScoringAndUndo();
  checkCaptureAndKo();
  checkRestoredHandicap();
  checkChineseHandicapScore();
  checkRestoredScore();
  checkOpenings();
  checkUndo(Stone::Empty);
  checkUndo(Stone::White);
}
