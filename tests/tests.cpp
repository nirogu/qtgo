#include "game_record.hpp"
#include "go.hpp"
#include "gomoku_ai.hpp"
#include "helpers.hpp"
#include "preferences.hpp"
#include "saved_game.hpp"
#include <QTemporaryDir>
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

static void checkSavedGames() {
  Settings settings;
  settings.computer = Stone::Black;
  settings.go = {.size = 13,
                 .level = 0,
                 .handicap = 3,
                 .neverResign = true,
                 .rules = Rules::Chinese};
  settings.go.ko() = "--situational-superko";
  settings.go.komi() = -1.5;
  GameHistory game;
  game.positions.first().black = {{9, 3}, {3, 9}, {9, 9}};
  Position board;
  board.lastMove = Move::place({12, 0});
  game.update(1, board);
  Position pass;
  pass.lastMove = passMove;
  game.update(2, pass);
  Position resignation;
  resignation.lastMove = resignMove;
  game.update(3, resignation);
  game.result = GameResult::resignation(Stone::Black);
  auto read = [&] {
    auto saved = SgfReader::read(GameRecord(game, settings).sgf().toUtf8());
    assert(saved.error.isEmpty() && saved.skipped.isEmpty());
    return saved;
  };
  auto saved = read();
  assert(saved.settings.game == GameType::Go);
  assert(saved.settings.computer == Stone::Black);
  auto &go = saved.settings.go;
  assert(go.size == 13 && go.level == 0 && go.handicap == 3 && go.neverResign);
  assert(go.rules == Rules::Chinese && go.ko() == settings.go.ko() &&
         go.komi() == -1.5);
  assert(saved.replay.moves ==
         QList<Move>({board.lastMove, passMove, resignMove}));
  assert(GameRecord(game, settings).sgf().endsWith("RE[B+R];W[ma];B[])\n"));
  assert(saved.replay.handicap == game.positions.first().black);

  game.update(3, pass);
  game.result = parseGoScore("B+11.5");
  game.marks = {{{1, 2}, {2, 3}}, {{3, 4}}, {{4, 5}}};
  settings.computer = Stone::Empty;
  auto scored = read();
  assert(scored.settings.computer == Stone::Empty &&
         scored.settings.go.neverResign);
  assert(scored.replay.result.text == game.result.text);
  assert(scored.replay.marks.blackTerritory == game.marks.blackTerritory &&
         scored.replay.marks.whiteTerritory == game.marks.whiteTerritory &&
         scored.replay.marks.dead == game.marks.dead);
  game.result = parseGoScore("odd ] score \\");
  const auto imported = read().replay.result;
  assert(imported.text == game.result.text);
  assert(imported.displayText() == "Saved " + game.result.text);

  settings.game = GameType::Gomoku;
  game = {};
  game.update(1, board);
  for (auto rule :
       {Overlines::Forbidden, Overlines::Freestyle, Overlines::ExactFive}) {
    for (auto computer : {Stone::Black, Stone::White, Stone::Empty}) {
      settings.computer = computer;
      settings.gomoku = {19, rule};
      auto local = read();
      assert(local.settings.game == GameType::Gomoku &&
             local.settings.computer == computer &&
             local.settings.gomoku.size == 19 &&
             local.settings.gomoku.overlines == rule);
      assert(local.replay.moves == QList<Move>{board.lastMove});
    }
  }
}

static void checkSgfImport() {
  auto resigned = SgfReader::read("(;GM[4]RE[B+Resign];B[hh])");
  assert(resigned.error.isEmpty() && resigned.skipped.isEmpty());
  assert(resigned.replay.moves ==
         QList<Move>({Move::place({7, 7}), resignMove}));
  auto plain = SgfReader::read("(;SZ[9]PW[GNU Go];B[tt])");
  assert(plain.error.isEmpty() && plain.skipped.contains("player names"));
  assert(plain.settings.computer == Stone::Empty &&
         plain.replay.moves == QList<Move>{passMove});

  auto annotated = SgfReader::read(R"( ( ; FF[4] GM[1] SZ[9] PB[Alice]
      ; B[da]C[ A \] (;W[ee\]) ] TR[aa][bb]
      (;W[ba]XX[unknown](;B[aa])(;B[bb]))
      (;W[zz](;B[aa])(;B[bb])) )
      (;GM[2]) )");
  assert(annotated.error.isEmpty() && annotated.skipped.size() == 4);
  assert(annotated.replay.moves ==
         QList<Move>(
             {Move::place({3, 0}), Move::place({1, 0}), Move::place({0, 0})}));
  auto optional =
      SgfReader::read("(;GM[1]QC[?]QL[20]QN[yes]RE[W+T]GC[notes];B[aa])");
  assert(optional.error.isEmpty() && optional.skipped.size() == 5);
  assert(optional.settings.go.level == 5 && !optional.settings.go.neverResign);
  for (auto input : {"(;PB[GNU Go]QL[bad])", "(;PW[Alice]QL[-1])"}) {
    const auto game = SgfReader::read(input);
    assert(game.error.isEmpty() && game.settings.computer == Stone::Empty &&
           game.settings.go.level == 5);
    assert(game.skipped.contains("player names") &&
           game.skipped.contains("invalid GNU Go level"));
  }

  for (const auto bad : {"",
                         "bad data",
                         "()",
                         "(;B[aa]",
                         "(;B[aa])junk",
                         "(;C)",
                         "(;C[unclosed)",
                         "(;C[end\\",
                         "(;SZ[9]SZ[13])",
                         "(;SZ[9][13])",
                         "(;FF[5])",
                         "(;GM[2])",
                         "(;SZ[15])",
                         "(;SZ[9:13])",
                         "(;RU[AGA])",
                         "(;GM[4]SZ[13])",
                         "(;GM[4]RU[Renju])",
                         "(;GM[4];B[])",
                         "(;KM[0.25])",
                         "(;KM[bad])",
                         "(;QK[other])",
                         "(;HA[bad])",
                         "(;HA[1]AB[aa])",
                         "(;HA[2]AB[aa])",
                         "(;HA[2]AB[aa][aa])",
                         "(;AW[aa])",
                         "(;PL[W])",
                         "(;B[aa]W[bb])",
                         "(;SZ[9];B[ja])",
                         "(;B[aa];B[bb])",
                         "(;B[];W[];B[aa])",
                         "(;RE[B+R];B[];W[])",
                         "(;RE[W+R];B[];W[])",
                         "(;RE[B+R])",
                         "(;B[aa](;W[bb])(;W[cc])"})
    assert(!SgfReader::read(bad).error.isEmpty());
  const QByteArray tooLarge(SavedGame::maxBytes + 1, ' ');
  assert(!SgfReader::read(tooLarge).error.isEmpty());
  // The root is at depth zero.
  const auto nested = QByteArray("(;").repeated(129) + QByteArray(129, ')');
  assert(SgfReader::read(nested).error.isEmpty());
  assert(!SgfReader::read("(;" + nested + ")").error.isEmpty());

  // With ko disabled, repeat a corner capture up to the move limit.
  QByteArray game = "(;QK[disabled];B[bb];W[ab];B[ca];W[ba]";
  game += QByteArray(";B[aa];W[ba]").repeated(498);
  const auto atLimit = SgfReader::read(game + ")");
  assert(atLimit.error.isEmpty() && atLimit.replay.moves.size() == 1000);
  assert(SgfReader::read(game + ";B[])").error.contains("1000 moves"));
  game.insert(2, "RE[W+Resign]");
  assert(SgfReader::read(game + ")").error == SavedGame::moveLimitError());
  game.replace("W+Resign", "B+R");
  game.chop(6); // Replace White's last placement with a resignation.
  const auto resignedAtLimit = SgfReader::read(game + ")");
  assert(resignedAtLimit.error.isEmpty() &&
         resignedAtLimit.replay.moves.size() == SavedGame::maxMoves &&
         resignedAtLimit.replay.moves.last() == resignMove);

  const auto partial = SgfReader::read("(;SZ[9]RE[Void];B[];W[]TB[zz])");
  assert(partial.error.isEmpty() && partial.skipped.size() == 2);
  assert(partial.replay.result.code.isEmpty() && partial.replay.marks.empty());
}

static void checkImportedScores() {
  const auto limit = QByteArray("GNU Go score - ").leftJustified(48, 'x');
  auto read = [](const QByteArray &text) {
    return SgfReader::read("(;RE[?];B[];W[]QS[" + text + "])");
  };
  assert(read(limit).replay.result.text == limit);
  for (const auto &text : {limit + 'x', QByteArray("untrusted"),
                           QByteArray("GNU Go score - one\ntwo"),
                           QByteArray("GNU Go score - café")}) {
    const auto game = read(text);
    assert(game.error.isEmpty() && game.replay.result.code.isEmpty());
    assert(game.skipped.contains("unsupported game result"));
  }
  const auto unscored = SgfReader::read("(;B[];W[]TB[aa])");
  assert(unscored.error.isEmpty() &&
         unscored.skipped.contains("score marks without a score"));
  for (auto input :
       {"(;RE[0];B[];W[]TB[aa]TW[zz])", "(;RE[0];B[];W[]TB[aa]TW[bb]QD[zz])"}) {
    const auto game = SgfReader::read(input);
    assert(game.error.isEmpty() && game.replay.result.code == "0");
    assert(game.replay.marks.empty() &&
           game.skipped.contains("unsupported score marks"));
  }
}

static void checkSavedPreferences() {
  QTemporaryDir directory;
  assert(directory.isValid());
  const auto path = directory.filePath("qtgo.ini");
  {
    QSettings store(path, QSettings::IniFormat);
    auto settings = preferences::load(store);
    assert(settings.game == GameType::Go && settings.computer == Stone::White);
    assert(settings.go.size == 19 && settings.go.level == 5);
    assert(settings.go.komi() == 6.5);
    settings.game = GameType::Gomoku;
    settings.computer = Stone::Black;
    settings.gomoku = {19, Overlines::Forbidden};
    auto &go = settings.go;
    go.size = 13;
    go.level = 0;
    go.neverResign = true;
    go.ko() = "--no-ko";
    go.komi() = 3.5;
    go.rules = Rules::Chinese;
    go.komi() = 2.5;
    go.handicap = 4;
    go.ko() = "--situational-superko";
    go.komi() = -1.5;
    preferences::save(store, settings);
  }
  QSettings store(path, QSettings::IniFormat);
  auto saved = preferences::load(store);
  assert(saved.game == GameType::Gomoku && saved.computer == Stone::Black);
  assert(saved.gomoku.size == 19 &&
         saved.gomoku.overlines == Overlines::Forbidden);
  auto &go = saved.go;
  assert(go.size == 13 && go.level == 0 && go.neverResign);
  assert(go.rules == Rules::Chinese && go.handicap == 4);
  assert(go.ko() == "--situational-superko" && go.komi() == -1.5);
  go.handicap = 0;
  assert(go.komi() == 7.5);
  go.rules = Rules::Japanese;
  assert(go.ko() == "--simple-ko" && go.komi() == 6.5);
  assert(!store.childGroups().contains("Japanese"));
  assert(!store.childGroups().contains("Chinese"));
}

static void checkGoPreferenceBounds() {
  QTemporaryDir directory;
  assert(directory.isValid());
  QSettings store(directory.filePath("bounds.ini"), QSettings::IniFormat);
  store.setValue("Go/size", 9);
  store.setValue("Go/neverResign", "1");
  store.setValue("Go/level", 10);
  store.setValue("Go/handicap", 9);
  const auto go = preferences::load(store).go;
  assert(go.size == 9 && go.neverResign);
  assert(go.level == 10 && go.handicap == 9);

  for (int level : {-1, 11}) {
    store.setValue("Go/level", level);
    assert(preferences::load(store).go.level == 5);
  }
  store.setValue("Go/handicap", 10);
  assert(preferences::load(store).go.handicap == 0);

  for (double komi : {-99.0, 0.1, 99.0}) {
    store.setValue("Go/komi", komi);
    assert(preferences::load(store).go.komi() == komi);
  }
  for (double komi : {-99.1, 99.1, 6.55}) {
    store.setValue("Go/komi", komi);
    assert(preferences::load(store).go.komi() == 6.5);
  }
}

static void checkInvalidPreferences() {
  QTemporaryDir directory;
  assert(directory.isValid());
  QSettings store(directory.filePath("invalid.ini"), QSettings::IniFormat);
  store.setValue("game", "unknown");
  store.setValue("computer", "unknown");
  store.setValue("Go/size", 1000000);
  store.setValue("Go/level", "bad");
  store.setValue("Go/neverResign", "bad");
  store.setValue("Go/handicap", 1);
  store.setValue("Go/rules", "chinese");
  store.setValue("Go/ko", "--unknown");
  store.setValue("Go/komi", "nan");
  store.setValue("Gomoku/size", -1);
  store.setValue("Gomoku/overlines", "unknown");
  auto saved = preferences::load(store);
  assert(saved.game == GameType::Go && saved.computer == Stone::White);
  assert(saved.gomoku.size == 15 &&
         saved.gomoku.overlines == Overlines::ExactFive);
  auto &go = saved.go;
  assert(go.size == 19 && go.level == 5 && !go.neverResign);
  assert(go.handicap == 0 && go.rules == Rules::Chinese);
  assert(go.ko() == "--positional-superko" && go.komi() == 7.5);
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
  assert(parseGoScore("B+4.5").text == "Black wins by 4.5 points");
  assert(parseGoScore("W+1.0").text == "White wins by 1 point");
  assert(parseGoScore("B+13.0").text == "Black wins by 13 points");
  assert(parseGoScore("W+0.5").text == "White wins by 0.5 points");
  assert(parseGoScore("0").text == "Draw");
  assert(parseGoScore("0.0").text == "Draw");
  for (QString score : {"unknown", "B+bad", "W+inf", "B+nan", "W+0", "B+-1"})
    assert(parseGoScore(score).text == "GNU Go score - " + score);
}

static void checkGameRecords() {
  GameHistory game;
  Settings settings;
  settings.go.size = 9;
  settings.go.handicap = 2;
  settings.go.rules = Rules::Chinese;
  settings.go.komi() = -1.5;
  settings.go.neverResign = true;
  game.positions.first().black = {{6, 2}, {2, 6}};
  auto board = game.positions.first();
  board.lastMove = Move::place({8, 0});
  board.white.append(board.lastMove.point);
  game.update(1, board);
  board.lastMove = passMove;
  game.update(2, board);
  game.update(3, board);
  game.result = parseGoScore("B+12.5");
  GameRecord record(game, settings);
  assert(record.text() ==
         "Go · 9×9 · Chinese\nComputer plays White\n"
         "Komi -1.5 · GNU Go --positional-superko --level 5 --never-resign\n"
         "Black handicap (2) G7 C3\n1. White J9\n2. Black Pass\n3. White Pass\n"
         "Black wins by 12.5 points\n");
  assert(record.sgf() == "(;FF[4]GM[1]CA[UTF-8]SZ[9]RU[Chinese]QC[white]"
                         "QK[positional]QL[5]QN[1]PW[GNU Go]KM[-1.5]"
                         "HA[2]PL[W]AB[gc][cg]RE[B+12.5];W[ia];B[];W[])\n");

  game.marks.blackTerritory.append({0, 0});
  const auto opening = game.replayThrough(0);
  assert(opening.moves.empty() &&
         opening.handicap == game.positions.first().black);
  const auto replay = game.replayThrough(2);
  assert(replay.handicap == opening.handicap);
  assert(replay.moves == QList<Move>({Move::place({8, 0}), passMove}));
  assert(replay.result.code.isEmpty() && replay.marks.empty());
  assert(record.moveCount() == 3 && !game.marks.empty());

  game = {};
  settings.go.handicap = 0;
  settings.computer = Stone::Empty;
  const GameRecord empty(game, settings);
  assert(empty.sgf() == "(;FF[4]GM[1]CA[UTF-8]SZ[9]RU[Chinese]QC[none]"
                        "QK[positional]QL[5]QN[1]KM[7.5])\n");
  assert(!empty.text().contains("handicap"));
  board = {};
  board.lastMove = resignMove;
  game.update(1, board);
  game.result = GameResult::resignation(Stone::White);
  assert(empty.moveCount() == 1);
  assert(empty.text().endsWith("1. Black Resign\nWhite wins by resignation\n"));
  assert(empty.sgf().endsWith("RE[W+R])\n"));
  settings.game = GameType::Gomoku;
  settings.gomoku = {19, Overlines::Forbidden};
  settings.computer = Stone::Black;
  assert(GameRecord(game, settings).sgf() ==
         "(;FF[4]GM[4]CA[UTF-8]SZ[19]RU[Forbidden "
         "overlines]QC[black]PB[QtGo]RE[W+R])\n");
  settings.gomoku.overlines = Overlines::Freestyle;
  assert(GameRecord(game, settings).text().contains("Freestyle"));
}

static void checkMoveHistory() {
  MoveHistory turns;
  assert(turns.turn() == Stone::Black && !turns.finished());
  assert(turns.lastMove().kind == Move::Start);
  turns.moves.append(passMove);
  assert(turns.turn() == Stone::White && !turns.finished());
  turns.moves.append(Move::place({3, 5}));
  assert(turns.lastMove().point == QPoint(3, 5));
  assert(turns.turn() == Stone::Black && !turns.passed());
  turns.moves.append(passMove);
  assert(!turns.finished());
  turns.moves.append(passMove);
  assert(turns.finished());
  turns.undo(1);
  assert(turns.passed() && !turns.finished());
  turns.undo(2);
  assert(turns.turn() == Stone::White && turns.passed());
  turns.moves.append(resignMove);
  assert(turns.finished() && !turns.passed() && turns.turn() == Stone::Black);
  turns.undo(1);
  assert(turns.passed() && !turns.finished());
}

static void checkGomokuResignation() {
  Gomoku game;
  assert(!game.play(passMove));
  assert(game.play({2, 3}) && game.play(resignMove));
  assert(game.finished() && game.winner() == Stone::Black &&
         game.moveCount() == 2);
  const auto board = game.position();
  assert(board.lastMove == resignMove && board.winningLine.isNull());
  assert(board.white.empty() && board.black == QList<QPoint>({{2, 3}}));
  assert(!game.play({4, 5}) && !game.play(resignMove));
  game.undo();
  assert(!game.finished() && game.winner() == Stone::Empty);
  assert(game.turn() == Stone::White && game.play({4, 5}));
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
  assert(!won.winningLine.isNull() && won.lastMove.point == QPoint(18, 14));
  assert(won.black.size() == 5 && won.white.size() == 4);
  large.undo();
  const auto restored = large.position();
  assert(restored.winningLine.isNull() &&
         restored.lastMove.point == QPoint(0, 6));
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
  assert(!g.play(resignMove));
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
  checkGomokuResignation();
  checkForbiddenDraw();
  checkCrossingLines();
  checkSettings();
  checkSavedGames();
  checkSgfImport();
  checkImportedScores();
  checkSavedPreferences();
  checkGoPreferenceBounds();
  checkInvalidPreferences();
  checkCoordinates();
  checkScoreMarks();
  checkGoScore();
  checkMoveHistory();
  checkGameRecords();
  checkResponses();
  checkOverlines();
  checkLargeBoard();
  checkWins();
  checkComputerChoice();
  checkDraw();
}
