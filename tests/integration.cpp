#include "go.h"
#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>
#include <cassert>
#include <utility>

static void waitForReply(QEventLoop &loop) {
  QTimer timeout;
  QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
  timeout.setSingleShot(true);
  timeout.start(15000);
  loop.exec();
  assert(timeout.isActive());
}

static void checkGoLifecycle() {
  QEventLoop loop;
  Go go;
  GoSettings settings;
  settings.size = 9;
  settings.level = 0;
  Go::Phase currentPhase{};
  QString status;
  bool waitForThinking = false;
  int stones = 0;
  go.positionChanged = [&](Position p) {
    stones = p.black.size() + p.white.size();
  };
  go.status = [&](QString message, Go::Phase phase) {
    currentPhase = phase;
    status = message;
    if (phase == Go::Phase::Ready || phase == Go::Phase::Finished ||
        (waitForThinking && phase == Go::Phase::Thinking))
      loop.quit();
  };

  go.start(settings, Stone::Black);
  waitForReply(loop);
  assert(currentPhase == Go::Phase::Ready && go.turn() == Stone::White &&
         stones == 1 && !go.canUndo());

  waitForThinking = true;
  go.pass();
  waitForReply(loop);
  assert(currentPhase == Go::Phase::Thinking);
  waitForThinking = false;
  go.start(settings, Stone::Empty);
  waitForReply(loop);
  assert(currentPhase == Go::Phase::Ready && go.turn() == Stone::Black &&
         !go.canUndo());

  go.play({4, 4});
  waitForReply(loop);
  go.play({4, 4});
  waitForReply(loop);
  assert(currentPhase == Go::Phase::Ready && go.turn() == Stone::White &&
         stones == 1);
  go.play({3, 5});
  waitForReply(loop);
  assert(currentPhase == Go::Phase::Ready && go.turn() == Stone::Black &&
         stones == 2);
  go.pass();
  waitForReply(loop);
  go.pass();
  waitForReply(loop);
  assert(currentPhase == Go::Phase::Finished && !go.canUndo());
  assert((status.startsWith("Black wins by ") ||
          status.startsWith("White wins by ")) &&
         status.endsWith(" points"));

  go.start(settings, Stone::Empty);
  waitForReply(loop);
  go.resign();
  assert(currentPhase == Go::Phase::Finished && status == "Black resigned");
}

static auto quitWhenReady(QEventLoop &loop, QString *status = nullptr) {
  return [&loop, status](QString message, Go::Phase phase) {
    if (phase == Go::Phase::Finished)
      qFatal("%s", qPrintable(message));
    if (phase == Go::Phase::Ready) {
      if (status)
        *status = message;
      loop.quit();
    }
  };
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
         board.lastMove == gtp::point(9, "B7"));
  play("B8");
  assert(status.contains("Illegal") && board.lastMove == gtp::point(9, "B7"));
  go.undo();
  waitForReply(loop);
  assert(board.black == before.black && board.white == before.white);
  assert(board.lastMove == before.lastMove);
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
}

static void checkMissingEngine() {
  QEventLoop loop;
  Go go;
  QString error;
  go.status = [&](QString message, Go::Phase phase) {
    assert(phase != Go::Phase::Ready);
    if (phase == Go::Phase::Finished) {
      error = message;
      loop.quit();
    }
  };
  auto path = qgetenv("PATH");
  qputenv("PATH", "/nonexistent");
  GoSettings settings;
  go.start(settings, Stone::Empty);
  if (error.isEmpty())
    waitForReply(loop);
  qputenv("PATH", path);
  // A resignation confirmed after engine failure must preserve the error.
  go.resign();
  assert(error.contains("Check gnugo in PATH"));
}

static void checkOpening(Go &go, int handicap, Stone computer, Stone expected) {
  QEventLoop loop;
  int updates = 0;
  GoSettings settings;
  settings.size = 9;
  settings.level = 0;
  settings.handicap = handicap;
  go.status = quitWhenReady(loop);
  go.positionChanged = [&](Position p) {
    auto &[black, white, last, line] = p;
    assert(black.size() == handicap);
    assert(black.contains(QPoint(6, 2)) && black.contains(QPoint(2, 6)));
    if (updates++ == 0) {
      assert(white.empty() && last == noPoint);
    } else {
      assert(white.size() == 1 && white.contains(last));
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
  GoSettings settings;
  settings.size = 9;
  settings.level = 0;
  settings.handicap = 2;
  if (computer == Stone::White)
    settings.rules = Rules::Chinese;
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
    assert(go.turn() == Stone::White && board.lastMove == noPoint);
    assert(status.contains("Opponent passed"));
    go.undo();
    waitForReply(loop);
    assert(go.turn() == Stone::Black && board.lastMove == QPoint(4, 4));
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
  checkResponseTimeout();
  checkGoLifecycle();
  checkCaptureAndKo();
  checkOpenings();
  checkUndo(Stone::Empty);
  checkUndo(Stone::White);
}
