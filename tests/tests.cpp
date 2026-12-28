#include "go.hpp"
#include "gomoku_ai.hpp"
#include "helpers.hpp"
#include <cassert>

static void checkSettings() {
  GoSettings settings;
  assert(settings.ko() == "--simple-ko");
  settings.ko() = "--situational-superko";
  assert(settings.komi() == 6.5);
  settings.komi() = 5.5;
  settings.rules = Rules::Chinese;
  assert(settings.ko() == "--positional-superko");
  assert(settings.komi() == 7.5);
  settings.handicap = 2;
  assert(settings.komi() == 0.5);
  settings.komi() = 1.5;
  settings.handicap = 9;
  assert(settings.komi() == 1.5);
  settings.rules = Rules::Japanese;
  assert(settings.komi() == 0.5);
  settings.handicap = 0;
  assert(settings.ko() == "--situational-superko");
  assert(settings.komi() == 5.5);
}

static void checkCoordinates() {
  for (int n : {9, 13, 19}) {
    assert(gtp::vertex(n, {0, 0}) == "A" + QString::number(n));
    assert(gtp::vertex(n, {7, n - 1}) == "H1");
    assert(gtp::vertex(n, {8, n - 1}) == "J1");
    assert(gtp::vertex(n, {n, 0}).isEmpty());
    assert(gtp::vertex(n, {0, n}).isEmpty());
    assert(gtp::vertex(n, {-1, 0}).isEmpty());
    assert(gtp::vertex(n, {0, -1}).isEmpty());
  }
  assert(gtp::vertex(13, {12, 0}) == "N13");
  assert(gtp::vertex(19, {18, 18}) == "T1");

  for (int n : {9, 13, 19})
    for (int x = 0; x < n; ++x)
      for (int y = 0; y < n; ++y)
        assert(gtp::point(n, gtp::vertex(n, {x, y})) == QPoint(x, y));
  for (QString v :
       {"PASS", "", "A", "I5", "T1", "A10", "A0", "B-1", "C01", "D+1", "E4x"})
    assert(gtp::point(9, v) == noPoint);
}

static void checkScoreMarks() {
  ScoreMarks marks;
  assert(marks.empty());
  for (auto points :
       {&marks.blackTerritory, &marks.whiteTerritory, &marks.dead}) {
    points->append({4, 4});
    assert(!marks.empty());
    points->clear();
    assert(marks.empty());
  }
}

static void checkGoScore() {
  assert(formatGoScore("B+4.5") == "Black wins by 4.5 points");
  assert(formatGoScore("W+1.0") == "White wins by 1 point");
  assert(formatGoScore("B+13.0") == "Black wins by 13 points");
  assert(formatGoScore("W+0.5") == "White wins by 0.5 points");
  assert(formatGoScore("0") == "Draw");
  assert(formatGoScore("0.0") == "Draw");
  for (QString score : {"unknown", "B+bad", "W+inf", "B+nan", "W+0", "B+-1"})
    assert(formatGoScore(score) == "GNU Go score - " + score);
}

static void checkMoveHistory() {
  MoveHistory turns;
  assert(turns.turn() == Stone::Black && !turns.finished());
  assert(turns.lastMove() == noPoint);
  turns.moves.append(noPoint);
  assert(turns.turn() == Stone::White && !turns.finished());
  turns.moves.append({3, 5});
  assert(turns.lastMove() == QPoint(3, 5));
  assert(turns.turn() == Stone::Black && !turns.passed());
  turns.moves.append(noPoint);
  assert(!turns.finished());
  turns.moves.append(noPoint);
  assert(turns.finished());
  turns.undo(1);
  assert(turns.passed() && !turns.finished());
  turns.undo(2);
  assert(turns.turn() == Stone::White && turns.passed());
}

static void checkResponses() {
  QByteArray buffer = "= D4\n";
  assert(gtp::takeResponse(buffer).status == gtp::Response::Incomplete);
  assert(buffer == "= D4\n");
  buffer += "\n=\n\n? illegal move\n\n? unknown command\n\n";
  auto move = gtp::takeResponse(buffer);
  assert(move.status == gtp::Response::Success && move.value == "D4");
  auto ack = gtp::takeResponse(buffer);
  assert(ack.status == gtp::Response::Success && ack.value.isEmpty());
  assert(gtp::takeResponse(buffer).status == gtp::Response::Illegal);
  auto error = gtp::takeResponse(buffer);
  assert(error.status == gtp::Response::Error &&
         error.value == "? unknown command");
  buffer = "malformed\n\n";
  assert(gtp::takeResponse(buffer).status == gtp::Response::Error);
  assert(buffer.isEmpty());

  for (QString score : {"B+3.5", "W+0.5", "0"}) {
    buffer = "= " + score.toLatin1() + "  \n\n";
    auto reply = gtp::takeResponse(buffer);
    assert(reply.status == gtp::Response::Success && reply.value == score);
  }
}

static void checkOverlines() {
  for (int size : {15, 19}) {
    Gomoku standard(size);
    for (int i : {0, 1, 2, 4, 5}) {
      assert(standard.play({i, 0}));
      assert(standard.play({i, size - 1}));
    }
    assert(standard.play({3, 0}) && !standard.finished());
    assert(standard.play({3, size - 1}) && !standard.finished());
    standard.undo();
    assert(standard.turn() == Stone::White);

    Gomoku strict(size, Overlines::Forbidden);
    for (int i : {0, 1, 2, 4, 5}) {
      assert(strict.play({i, i}));
      assert(strict.play({i, size - 1}));
    }
    assert(!strict.play({3, 3}));
    assert(strict.at({3, 3}) == Stone::Empty && strict.turn() == Stone::Black);
    assert(computerMove(strict) != QPoint(3, 3));
    assert(strict.play({0, 8}));
    assert(!strict.play({3, size - 1}));
    assert(strict.turn() == Stone::White && !strict.finished());
    strict.undo();
    strict.undo();
    strict.undo();
    assert(strict.play({3, 3}) && strict.winner() == Stone::Black);
  }

  Gomoku g(15, Overlines::Freestyle);
  for (int x : {0, 1, 2, 4, 5}) {
    assert(g.play({x, x % 2}));
    assert(g.play({x, 14}));
  }
  assert(g.play({3, 1}));
  const auto winningMove = computerMove(g);
  assert(winningMove == QPoint(3, 14));
  assert(g.play(winningMove) && g.winner() == Stone::White);
}

static void checkCrossingLines() {
  Gomoku g(15, Overlines::Forbidden);
  // Playing (3, 3) creates exact vertical five, and forbidden horizontal six.
  const QPoint moves[] = {{0, 3}, {1, 3}, {2, 3}, {4, 3}, {5, 3},
                          {3, 1}, {3, 2}, {3, 4}, {3, 5}};
  int i = 0;
  for (auto p : moves) {
    assert(g.play(p));
    assert(g.play({i, 12 + i % 2}));
    ++i;
  }
  assert(!g.play({3, 3}));
  assert(g.at({3, 3}) == Stone::Empty && g.position().winningLine.isNull());
}

static void checkLargeBoard() {
  Gomoku large(19);
  large.undo();
  assert(large.moveCount() == 0 && large.turn() == Stone::Black);
  assert(computerMove(large) == QPoint(9, 9));
  assert(!large.play({19, 18}));
  for (int i = 0; i < 4; ++i) {
    assert(large.play({18, 18 - i}));
    assert(large.play({0, 2 * i}));
  }
  assert(computerMove(large) == QPoint(18, 14));
  assert(large.play({18, 14}) && large.winner() == Stone::Black);
  const auto won = large.position();
  assert(!won.winningLine.isNull() && won.lastMove == QPoint(18, 14));
  assert(won.black.size() == 5 && won.white.size() == 4);
  large.undo();
  const auto restored = large.position();
  assert(restored.winningLine.isNull() && restored.lastMove == QPoint(0, 6));
  assert(restored.black.size() == 4 && restored.white == won.white);
  assert(!large.finished() && large.at({18, 14}) == Stone::Empty);
}

static void checkWins() {
  for (QPoint d : {QPoint(1, 0), QPoint(0, 1), QPoint(1, 1), QPoint(1, -1)}) {
    Gomoku g;
    QPoint start(0, d.y() < 0 ? 14 : 0);
    assert(!g.play({-1, 0}) && !g.play({15, 0}));
    for (int i = 0; i < 4; ++i) {
      assert(g.play(start + d * i));
      assert(!g.play(start + d * i));
      assert(computerMove(g) != start);
      if (i == 3)
        assert(computerMove(g) == start + d * 4);
      assert(g.play({10 + i, 7}));
    }
    assert(computerMove(g) == start + d * 4);
    assert(g.play(start + d * 4));
    assert(g.winner() == Stone::Black && !g.play({6, 6}));
    g.undo();
    assert(!g.finished() && g.turn() == Stone::Black);
  }
}

static void checkComputerChoice() {
  Gomoku choice;
  for (int x : {0, 1, 2, 4, 5, 6, 7, 8, 9}) {
    assert(choice.play({x, x < 6 ? 0 : 8}));
    assert(choice.play({x, 12 + x % 2}));
  }
  assert(computerMove(choice).y() == 8);
}

static void checkDraw() {
  Gomoku g;
  for (auto move : drawMoves(g.boardSize()))
    assert(g.play(move));
  assert(g.finished() && g.winner() == Stone::Empty);
}

static void checkForbiddenDraw() {
  // The only empty point would give Black six stones in the top row.
  const char *rows[] = {"BBB.BBW", "BWWWWBW", "BBBWBBB", "WWWWBWB",
                        "WBBWBBW", "WBWBWWB", "WBBWWWW"};
  Gomoku game(7, Overlines::Forbidden);
  std::vector<QPoint> black, white;
  for (int y = 0; y < 7; ++y)
    for (int x = 0; x < 7; ++x)
      if (rows[y][x] != '.')
        (rows[y][x] == 'B' ? black : white).push_back({x, y});
  for (size_t i = 0; i < black.size(); ++i) {
    assert(game.play(black[i]));
    assert(game.play(white[i]));
  }
  assert(game.finished() && game.winner() == Stone::Empty);
  assert(game.at({3, 0}) == Stone::Empty && computerMove(game) == noPoint);
  game.undo();
  assert(!game.finished());
}

int main() {
  checkForbiddenDraw();
  checkCrossingLines();
  checkSettings();
  checkCoordinates();
  checkScoreMarks();
  checkGoScore();
  checkMoveHistory();
  checkResponses();
  checkOverlines();
  checkLargeBoard();
  checkWins();
  checkComputerChoice();
  checkDraw();
}
