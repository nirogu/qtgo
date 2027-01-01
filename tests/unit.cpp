#include "game_record.hpp"
#include "go_score.hpp"
#include "gomoku_game.hpp"
#include "gtp.hpp"
#include "helpers.hpp"
#include "preferences.hpp"
#include "sgf_reader.hpp"
#include <QCoreApplication>
#include <QProcess>
#include <QTemporaryDir>
#include <cassert>
#include <utility>

static void checkCommandLine() {
  QProcess qtgo;
  auto environment = QProcessEnvironment::systemEnvironment();
  environment.insert("QT_QPA_PLATFORM", "no-display");
#ifndef Q_OS_WIN
  environment.insert("PATH", "/nonexistent");
#endif
  qtgo.setProcessEnvironment(environment);
  const auto program = QStringLiteral(QTGO_TEST_APP);
  auto run = [&](const QStringList &arguments, bool success) {
    qtgo.start(program, arguments);
    assert(qtgo.waitForFinished(5000));
    assert(qtgo.exitStatus() == QProcess::NormalExit);
    assert((qtgo.exitCode() == 0) == success);
    const auto output = qtgo.readAllStandardOutput();
    const auto error = qtgo.readAllStandardError();
    assert(success ? error.isEmpty() : output.isEmpty());
    auto text = success ? output : error;
    return text.replace("\r\n", "\n");
  };
  const auto help = run({"--help"}, true);
  assert(help.contains("Usage:") && help.contains("[file]") &&
         help.contains("--version") && help.contains("SGF"));
  assert(run({"-h"}, true) == help);
  assert(run({"--version"}, true) == "QtGo " QTGO_VERSION "\n");
  assert(run({"-v"}, true) == "QtGo " QTGO_VERSION "\n");
  assert(run({"--unknown"}, false).contains("unknown"));
  assert(run({"a.sgf", "b.sgf"}, false).contains("at most one"));
}

static void checkRuleDefaults() {
  GoSettings japanese;
  assert(japanese.ko == "--simple-ko" && japanese.komi() == 6.5);
  GoSettings chinese{.rules = Rules::Chinese};
  assert(chinese.ko == "--positional-superko" && chinese.komi() == 7.5);
  for (auto settings : {japanese, chinese}) {
    settings.setKomi(5.5);
    settings.handicap = 2;
    assert(settings.komi() == 0.5);
    settings.setKomi(1.5);
    settings.handicap = 9;
    assert(settings.komi() == 1.5);
    settings.handicap = 0;
    assert(settings.komi() == 5.5);
  }
}

static void checkSavedGames() {
  Settings settings;
  settings.computer = Stone::Black;
  settings.go = {.size = 13,
                 .level = 0,
                 .handicap = 3,
                 .neverResign = true,
                 .rules = Rules::Chinese};
  settings.go.ko = "--situational-superko";
  settings.go.setKomi(-1.5);
  GameHistory game;
  game.positions.first().black = {{9, 3}, {3, 9}, {9, 9}};
  Position board;
  board.lastMove = Move::place({12, 0});
  game.setPositionAt(1, board);
  Position pass;
  pass.lastMove = passMove;
  game.setPositionAt(2, pass);
  Position resignation;
  resignation.lastMove = resignMove;
  game.setPositionAt(3, resignation);
  game.result = GameResult::resignation(Stone::Black);
  game.marks = {{{1, 2}}, {{3, 4}}, {{4, 5}}};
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
  assert(go.rules == Rules::Chinese && go.ko == settings.go.ko &&
         go.komi() == -1.5);
  assert(saved.replay.moves ==
         QList<Move>({board.lastMove, passMove, resignMove}));
  assert(GameRecord(game, settings).sgf().endsWith("RE[B+R];W[ma];B[])\n"));
  assert(saved.replay.handicap == game.positions.first().black);

  game.setPositionAt(3, pass);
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
  assert(imported.displayText() == "Saved score - " + game.result.text);

  settings.game = GameType::Gomoku;
  game = {};
  game.setPositionAt(1, board);
  for (auto rule :
       {Overlines::Forbidden, Overlines::Freestyle, Overlines::ExactFive}) {
    for (auto computer : {Stone::Black, Stone::White, Stone::Empty}) {
      settings.computer = computer;
      settings.gomoku = {19, rule, GomokuLevel::Expert};
      auto local = read();
      assert(local.settings.game == GameType::Gomoku &&
             local.settings.computer == computer &&
             local.settings.gomoku.size == 19 &&
             local.settings.gomoku.level == GomokuLevel::Expert &&
             local.settings.gomoku.overlines == rule);
      assert(local.replay.moves == QList<Move>{board.lastMove});
    }
  }
}

static void checkSgfImport() {
  auto resigned = SgfReader::read("(;GM[4]RE[B+Resign];B[hh])");
  assert(resigned.error.isEmpty() && resigned.skipped.isEmpty());
  assert(resigned.settings.gomoku.level == GomokuLevel::Normal);
  assert(SgfReader::read("(;GM[4]QL[10])").settings.gomoku.level ==
         GomokuLevel::Expert);
  assert(gomokuLevelFromName("4") == GomokuLevel::Easy);
  assert(gomokuLevelFromName("5") == GomokuLevel::Normal);
  assert(gomokuLevelFromName("7") == GomokuLevel::Hard);
  for (auto input : {"(;GM[4]QL[bad])", "(;GM[4]QL[-1])", "(;GM[4]QL[11])"}) {
    const auto invalid = SgfReader::read(input);
    assert(invalid.error.isEmpty() &&
           invalid.settings.gomoku.level == GomokuLevel::Normal);
    assert(invalid.skipped.contains("invalid Gomoku level"));
  }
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
                         "(;W[aa])",
                         "(;B[aa];W[bb]B[cc])",
                         "(;SZ[9];B[ja])",
                         "(;B[aa];B[bb])",
                         "(;B[];W[];B[aa])",
                         "(;B[];W[];W[aa])",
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

  QByteArray game = "(;QK[disabled]" + longGoMoves();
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
  // A separate score node after both passes is legal even though another
  // move would be rejected.
  const auto scored = SgfReader::read("(;SZ[9]RE[B+1];B[aa];W[];B[];TB[ab])");
  assert(scored.error.isEmpty() && scored.skipped.isEmpty());
  assert(scored.replay.moves.size() == 3 && scored.replay.result.code == "B+1");
  assert(scored.replay.marks.blackTerritory == QList<QPoint>({{0, 1}}));

  // Only annotations on the final position contribute to a saved score.
  const auto draw = SgfReader::read("(;SZ[9]RE[0];B[aa]TB[bb];W[];TW[cc])");
  assert(draw.error.isEmpty() && draw.replay.result.imported &&
         draw.replay.result.code == "0" && draw.replay.moves.size() == 2);
  assert(draw.skipped.contains("annotations or other properties"));
  assert(draw.replay.marks.blackTerritory.empty() &&
         draw.replay.marks.whiteTerritory == QList<QPoint>({{2, 2}}));
  const auto earlier = SgfReader::read("(;RE[Draw];B[dd]TB[zz];W[gg]TB[aa])");
  assert(earlier.replay.result.code == "0" && earlier.skipped.size() == 1);
  assert(earlier.replay.marks.blackTerritory == QList<QPoint>({{0, 0}}));
  const auto unknown =
      SgfReader::read("(;RE[?];B[aa]QS[GNU Go score - unknown])");
  assert(unknown.replay.result.code.isEmpty() &&
         unknown.skipped.contains("unsupported game result"));

  const auto unscored = SgfReader::read("(;B[];W[]TB[aa])");
  assert(unscored.error.isEmpty() &&
         unscored.skipped.contains("score marks without a score"));
  for (auto input :
       {"(;RE[0];B[];W[]TB[aa]TW[zz])", "(;RE[0];B[];W[]TB[bb:cc];TW[dd])",
        "(;RE[0];B[];W[]TB[aa]TW[bb]QD[zz])"}) {
    const auto game = SgfReader::read(input);
    assert(game.error.isEmpty() && game.replay.result.code == "0");
    assert(game.replay.marks.empty() &&
           game.skipped.contains("unsupported score marks"));
  }
}

static void checkScoreMarkConsistency() {
  Position board;
  board.black = {{0, 0}};
  board.white = {{1, 1}};
  ScoreMarks marks{{{0, 1}}, {{1, 0}}, {}};
  assert(marks.consistentWith(board));
  marks.dead = {{2, 2}};
  assert(!marks.consistentWith(board));
  marks.dead.clear();
  marks.blackTerritory.append({1, 0});
  assert(!marks.consistentWith(board));
  marks.blackTerritory.last() = {0, 0};
  assert(!marks.consistentWith(board));
  marks.blackTerritory.last() = {1, 1};
  assert(!marks.consistentWith(board));
  marks.dead.append({1, 1});
  assert(marks.consistentWith(board));
  marks.blackTerritory.removeLast();
  // White cannot claim the point occupied by its own dead stone.
  marks.whiteTerritory.append({1, 1});
  assert(!marks.consistentWith(board));
  marks.whiteTerritory.last() = {0, 0};
  assert(!marks.consistentWith(board));
  marks.dead.append({0, 0});
  assert(marks.consistentWith(board));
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
    assert(settings.gomoku.level == GomokuLevel::Normal);
    settings.gomoku = {19, Overlines::Forbidden, GomokuLevel::Expert};
    settings.go = {.size = 13,
                   .level = 0,
                   .handicap = 4,
                   .neverResign = true,
                   .rules = Rules::Chinese,
                   .ko = "--situational-superko"};
    settings.go.setKomi(-1.5);
    preferences::save(store, settings);
  }
  QSettings store(path, QSettings::IniFormat);
  auto saved = preferences::load(store);
  assert(saved.game == GameType::Gomoku && saved.computer == Stone::Black);
  assert(saved.gomoku.size == 19 && saved.gomoku.level == GomokuLevel::Expert &&
         saved.gomoku.overlines == Overlines::Forbidden);
  auto &go = saved.go;
  assert(go.size == 13 && go.level == 0 && go.neverResign);
  assert(go.rules == Rules::Chinese && go.handicap == 4);
  assert(go.ko == "--situational-superko" && go.komi() == -1.5);
  go.handicap = 0;
  assert(go.komi() == 7.5);
}

static void checkPreferenceBounds() {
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
    store.setValue("Gomoku/level", level);
    assert(preferences::load(store).go.level == 5);
    assert(preferences::load(store).gomoku.level == GomokuLevel::Normal);
  }
  store.setValue("Gomoku/level", 0);
  assert(preferences::load(store).gomoku.level == GomokuLevel::Beginner);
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
  store.setValue("Gomoku/level", "bad");
  store.setValue("Gomoku/overlines", "unknown");
  auto saved = preferences::load(store);
  assert(saved.game == GameType::Go && saved.computer == Stone::White);
  assert(saved.gomoku.size == 15 && saved.gomoku.level == GomokuLevel::Normal &&
         saved.gomoku.overlines == Overlines::ExactFive);
  auto &go = saved.go;
  assert(go.size == 19 && go.level == 5 && !go.neverResign);
  assert(go.handicap == 0 && go.rules == Rules::Chinese);
  assert(go.ko == "--positional-superko" && go.komi() == 7.5);
}

static void checkCoordinates() {
  for (int n : {9, 13, 19}) {
    assert(boardCoordinate(n, {0, 0}) == "A" + QString::number(n));
    assert(boardCoordinate(n, {7, n - 1}) == "H1");
    assert(boardCoordinate(n, {8, n - 1}) == "J1");
    assert(boardCoordinate(n, {n, 0}).isEmpty());
    assert(boardCoordinate(n, {0, n}).isEmpty());
    assert(boardCoordinate(n, {-1, 0}).isEmpty());
    assert(boardCoordinate(n, {0, -1}).isEmpty());
  }
  assert(boardCoordinate(13, {12, 0}) == "N13");
  assert(boardCoordinate(19, {18, 18}) == "T1");

  for (int n : {9, 13, 19})
    for (int x = 0; x < n; ++x)
      for (int y = 0; y < n; ++y)
        assert(gtp::point(n, boardCoordinate(n, {x, y})) == QPoint(x, y));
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

static void checkScoreDetails() {
  GameHistory game;
  auto &setup = game.positions.first();
  setup.black = {{6, 2}, {2, 6}};
  auto board = setup;
  board.lastMove = Move::place({0, 0});
  board.white.append({0, 0});
  game.setPositionAt(1, board);
  board.lastMove = Move::place({1, 0});
  board.black.append({1, 0});
  game.setPositionAt(2, board);
  board.lastMove = passMove;
  game.setPositionAt(3, board);
  board.lastMove = Move::place({0, 1});
  board.black.append({0, 1});
  board.white.clear();
  game.setPositionAt(4, board);
  board.lastMove = passMove;
  game.setPositionAt(5, board);
  game.setPositionAt(6, board);
  // A saved territory point can coincide with a dead stone.
  game.marks = {{{0, 0}}, {{2, 6}, {3, 6}}, {{2, 6}}};
  GoSettings settings{.size = 9, .handicap = 2};
  const GoScore japanese(game, settings, "W+1.5");
  assert(japanese.matches && !japanese.estimated);
  assert(japanese.black.captures == 1 && japanese.white.captures == 0);
  assert(japanese.black.territory == 1 && japanese.white.territory == 2);
  assert(japanese.white.deadOpponents == 1 && japanese.white.komi == 0.5);
  assert(!GoScore(game, settings, "W+3.5").matches);
  settings.rules = Rules::Chinese;
  settings.setKomi(-1.5);
  const GoScore chinese(game, settings, "B+3.5");
  assert(chinese.matches && chinese.black.living == 3 &&
         chinese.white.living == 0);
  assert(chinese.black.total(settings.rules) == 4 &&
         chinese.white.total(settings.rules) == 0.5);
  assert(chinese.white.compensation == 0);
  const GoScore adjusted(game, settings, "B+1.5");
  assert(adjusted.matches && adjusted.white.compensation == 2 &&
         adjusted.white.total(settings.rules) == 2.5);
  game.marks.whiteTerritory.removeFirst();
  assert(GoScore(game, settings, "B+3.5").matches);
  assert(!GoScore(game, settings, "W+1").matches);
  const GoSettings even{.rules = Rules::Chinese};
  assert(!GoScore(GameHistory{}, even, "W+9.5").matches);
}

static void checkGameRecords() {
  GameHistory game;
  Settings settings;
  settings.go = {.size = 9, .handicap = 2, .rules = Rules::Chinese};
  settings.go.setKomi(-1.5);
  settings.go.neverResign = true;
  game.positions.first().black = {{6, 2}, {2, 6}};
  auto board = game.positions.first();
  board.lastMove = Move::place({8, 0});
  board.white.append(board.lastMove.point);
  game.setPositionAt(1, board);
  board.lastMove = passMove;
  game.setPositionAt(2, board);
  game.setPositionAt(3, board);
  game.result = parseGoScore("B+12.5");
  GameRecord record(game, settings);
  assert(record.text() ==
         "Go - 9x9 - Chinese\nComputer plays White\n"
         "Komi -1.5 - GNU Go --positional-superko --level 5 --never-resign\n"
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
  assert(game.moveCount() == 3 && !game.marks.empty());

  game = {};
  settings.go.handicap = 0;
  settings.computer = Stone::Empty;
  const GameRecord empty(game, settings);
  assert(empty.sgf() == "(;FF[4]GM[1]CA[UTF-8]SZ[9]RU[Chinese]QC[none]"
                        "QK[positional]QL[5]QN[1]KM[7.5])\n");
  assert(!empty.text().contains("handicap"));
  board = {};
  board.lastMove = resignMove;
  game.setPositionAt(1, board);
  game.result = GameResult::resignation(Stone::White);
  assert(game.moveCount() == 1);
  assert(empty.text().endsWith("1. Black Resign\nWhite wins by resignation\n"));
  assert(empty.sgf().endsWith("RE[W+R])\n"));
  settings.game = GameType::Gomoku;
  settings.gomoku = {19, Overlines::Forbidden};
  settings.computer = Stone::Black;
  assert(GameRecord(game, settings).sgf() ==
         "(;FF[4]GM[4]CA[UTF-8]SZ[19]RU[Forbidden "
         "overlines]QC[black]QL[normal]PB[QtGo]RE[W+R])\n");
  assert(GameRecord(game, settings)
             .text()
             .contains("Computer plays Black - Normal"));
  settings.gomoku.overlines = Overlines::Freestyle;
  assert(GameRecord(game, settings).text().contains("Freestyle"));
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
  QByteArray buffer = "= A1\r\nB2\r\n\r";
  assert(gtp::takeResponse(buffer).status == gtp::Response::Incomplete);
  buffer += "\n? illegal move\r\n\r\n";
  assert(gtp::takeResponse(buffer).value == "A1\nB2");
  assert(gtp::takeResponse(buffer).status == gtp::Response::Illegal);
  buffer = "= D4\n";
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
    // Neither five inside a run of six is a scoring opportunity.
    assert(gomoku_ai::windowValue(standard, {0, 0}, {1, 0}) == 0);
    assert(gomoku_ai::windowValue(standard, {1, 0}, {1, 0}) == 0);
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
  assert(gomoku_ai::windowValue(g, {3, 1}, {0, 1}) == 0);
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

static void checkGomokuWindowScores() {
  // At the corner, only one horizontal window contains the row of stones.
  Gomoku game;
  int expected = 10;
  for (int i = 1; i <= 4; ++i) {
    assert(game.play({i, 0}));
    assert(gomoku_ai::evaluate(game, {0, 0}).score == expected);
    assert(game.play({2 * i, 14}));
    assert(gomoku_ai::evaluate(game, {0, 0}).score == expected);
    expected *= 10;
  }
}

static void checkForbiddenBlockScore() {
  // White can extend the vertical line at (3, 0) only if the resulting
  // horizontal six is legal. Only then should Black get credit for blocking.
  for (auto rule : {Overlines::ExactFive, Overlines::Forbidden}) {
    Gomoku game(15, rule);
    for (int x : {0, 1, 2, 4, 5}) {
      assert(game.play({2 * x, 14}));
      assert(game.play({x, 0}));
    }
    assert(game.play({12, 14}));
    assert(game.play({3, 1}));
    const QPoint gap(3, 0);
    assert(game.legal(gap, Stone::Black));
    assert(gomoku_ai::windowValue(game, gap, {0, 1}) == -10);
    const int expected = rule == Overlines::Forbidden ? 0 : 10;
    assert(gomoku_ai::evaluate(game, gap).score == expected);
  }
}

static void checkGomokuLevels() {
  Gomoku game;
  const QPoint center(7, 7);
  assert(computerMove(game) == center);
  // Ties are ranked in board order. Use a repeatable random sequence.
  const QPoint opening[] = {center, {7, 6}, {6, 7}, {8, 7}};
  QRandomGenerator random(17), expected(17);
  for (int i = 0; i < 10; ++i)
    assert(computerMove(game, GomokuLevel::Beginner, {},
                        QDeadlineTimer::Forever,
                        random) == opening[expected.bounded(4)]);

  for (int x = 0; x < 4; ++x) {
    assert(game.play({x, 0}));
    if (x != 3)
      assert(game.play({x, 7}));
  }
  // White can block, but all four candidates remain available to Beginner.
  const auto choices = gomoku_ai::rankedMoves(game, 4);
  assert(choices.size() == 4 && choices.front().point == QPoint(4, 0));
  for (int i = 0; i < 10; ++i)
    assert(computerMove(game, GomokuLevel::Beginner, {},
                        QDeadlineTimer::Forever,
                        random) == choices[expected.bounded(4)].point);
  assert(computerMove(game, GomokuLevel::Normal, {}, QDeadlineTimer::Forever) ==
         QPoint(4, 0));

  // Both players now have a four. The block is closer to the center,
  // but searching the moves reveals that Black can win immediately.
  assert(game.play({3, 7}));
  const auto moves = gomoku_ai::rankedMoves(game, 4);
  assert(moves.size() == 4 && moves[0].score == moves[1].score);
  assert(gomoku_ai::evaluatePosition(game) < gomoku_ai::winningScore);
  assert(computerMove(game, GomokuLevel::Easy) == QPoint(4, 7));
  assert(computerMove(game, GomokuLevel::Normal, {}, QDeadlineTimer::Forever) ==
         QPoint(4, 0));
  assert(game.play({4, 0}) &&
         computerMove(game, GomokuLevel::Expert) == noPoint);
}

static void checkGomokuLookahead() {
  // Extending Black's three at (10,7) wins on the third ply, beyond
  // Normal's horizon. Hard can see the actual winning move.
  const QPoint points[] = {{7, 7}, {5, 7}, {8, 7}, {6, 8},
                           {9, 7}, {6, 9}, {0, 0}, {6, 10}};
  Gomoku game;
  QList<Move> moves;
  for (auto p : points) {
    assert(game.play(p));
    moves.append(Move::place(p));
  }
  assert(computerMove(game, GomokuLevel::Easy) == QPoint(6, 7));
  assert(computerMove(game, GomokuLevel::Normal, {}, QDeadlineTimer::Forever) ==
         QPoint(6, 7));
  assert(computerMove(game, GomokuLevel::Hard, {}, QDeadlineTimer::Forever) ==
         QPoint(10, 7));
  assert(computerMove(game, GomokuLevel::Expert, {}, QDeadlineTimer::Forever) ==
         QPoint(10, 7));
  assert(game.moveCount() == 8 && game.turn() == Stone::Black &&
         game.at({10, 7}) == Stone::Empty);

  GomokuGame controller;
  QEventLoop loop;
  controller.positionChanged = [&](Position) { loop.quit(); };
  controller.status = [](QString) {};
  assert(controller.restore({.level = GomokuLevel::Easy}, Stone::Black, moves));
  controller.publishState();
  waitForReply(loop);
  assert(controller.history().positions.last().lastMove.point == QPoint(6, 7));
}

static void checkGomokuSearch() {
  using namespace gomoku_ai;
  // Compare the pruned value with every reply in the same two-ply tree.
  Gomoku game(15, Overlines::Forbidden);
  for (auto point : {QPoint(7, 7), {8, 8}, {6, 8}, {8, 7}})
    assert(game.play(point));
  const auto original = game.position();
  int expected = -infinity;
  QPoint best;
  for (auto first : rankedMoves(game, 6)) {
    assert(game.play(first.point));
    int worst = infinity;
    for (auto second : rankedMoves(game, 6)) {
      assert(game.play(second.point));
      worst = std::min(worst, evaluatePosition(game));
      game.undo();
    }
    game.undo();
    if (worst > expected) {
      expected = worst;
      best = first.point;
    }
  }
  Search search{6, QDeadlineTimer::Forever, {}};
  QPoint choice;
  assert(search.negamax(game, 2, -infinity, infinity, choice) == expected);
  assert(choice == best && !search.interrupted);
  assert(original.black == game.position().black &&
         original.white == game.position().white);
  assert(game.legal(computerMove(game, GomokuLevel::Hard), game.turn()));

  std::stop_source cancelled;
  cancelled.request_stop();
  assert(computerMove(game, GomokuLevel::Expert, cancelled.get_token()) ==
         computerMove(game, GomokuLevel::Easy));
}

static void checkDraw() {
  Gomoku g;
  for (auto move : drawMoves(g.boardSize()))
    assert(g.play(move));
  assert(g.finished() && g.winner() == Stone::Empty);
  assert(!g.play(resignMove));
  g.undo();
  g.undo();
  assert(g.legal(computerMove(g, GomokuLevel::Expert), g.turn()));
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

static void checkLocalResignation() {
  GomokuGame game;
  QString status;
  game.status = [&](QString message) { status = message; };
  game.start({}, Stone::Empty);
  game.undo();
  const auto &history = game.history();
  assert(!history.inProgress() && status == "Black to play");
  game.play({7, 7});
  assert(history.inProgress());
  game.resign();
  assert(game.canUndo() && !game.canPlay());
  assert(!history.inProgress());
  game.resign();
  game.play({8, 7});
  assert(status == "Black wins by resignation");
  assert(history.result.code == "B+R" && history.positions.size() == 3);
  assert(history.positions.last().lastMove == resignMove);
  game.undo();
  assert(history.inProgress() && game.canPlay() && status == "White to play");
  assert(history.result.code.isEmpty() && history.positions.size() == 2);
  game.play({8, 7});
  assert(status == "Black to play");
  game.start({}, Stone::Empty);
  assert(game.canPlay() && status == "Black to play");
  assert(!game.restore({}, Stone::Black, {resignMove}));
  assert(!game.restore({}, Stone::Empty, {resignMove, Move::place({1, 1})}));
  assert(game.canPlay() && game.history().positions.size() == 1);
}

static void checkRejectedMoves() {
  GomokuGame game;
  QString status;
  int updates = 0;
  game.positionChanged = [&](Position) { ++updates; };
  game.status = [&](QString message) { status = message; };
  game.start({15, Overlines::Forbidden}, Stone::Empty);
  for (int x : {0, 1, 2, 4, 5}) {
    game.play({x, 0});
    game.play({x, 1});
  }
  const int before = updates;
  game.play({0, 15});
  assert(status == "Black to play");
  game.play({0, 0});
  assert(status == "Black to play - Occupied");
  game.play({3, 0});
  assert(status == "Black to play - More than five");
  assert(updates == before && game.turn() == Stone::Black);
  game.play({3, 2});
  assert(updates == before + 1 && status == "White to play");
}

static void checkLocalDraw() {
  GomokuGame game;
  QString status;
  game.status = [&](QString message) { status = message; };
  GomokuSettings settings;
  game.start(settings, Stone::Empty);
  for (auto move : drawMoves(settings.size))
    game.play(move);
  assert(status == "Draw" && !game.history().inProgress() && !game.canPlay());
  assert(game.history().result.code == "0");
  game.undo();
  assert(status == "Black to play" && game.history().inProgress());
}

static void checkRestartDuringReply() {
  GomokuGame game;
  Position board;
  game.positionChanged = [&](Position p) { board = std::move(p); };
  game.status = [](QString) {};
  game.start({.size = 19, .level = GomokuLevel::Expert}, Stone::White);
  game.play({7, 7});
  assert(board.black.size() == 1);
  game.play({8, 7});
  game.resign();
  assert(board.white.empty() && game.history().inProgress() && !game.canPlay());
  game.start({}, Stone::Empty);
  waitPastReplyDelay();
  assert(board.black.empty() && board.white.empty() && !game.canUndo());
}

static void checkUndoAfterWin() {
  GomokuGame game;
  Position board;
  QString status;
  game.positionChanged = [&](Position p) { board = std::move(p); };
  game.status = [&](QString message) { status = message; };
  game.start({}, Stone::Empty);
  for (int x = 0; x < 4; ++x) {
    game.play({x, 0});
    game.play({x, 1});
  }
  game.play({4, 0});
  assert(!board.winningLine.isNull() && game.canUndo());
  Settings settings;
  settings.game = GameType::Gomoku;
  settings.computer = Stone::Empty;
  const auto saved =
      SgfReader::read(GameRecord(game.history(), settings).sgf().toUtf8());
  assert(saved.error.isEmpty());
  assert(!game.restore({}, Stone::Empty,
                       saved.replay.moves + QList<Move>{resignMove}));
  assert(!game.restore({}, Stone::Empty,
                       saved.replay.moves + QList<Move>{Move::place({4, 1})}));
  game.start({}, Stone::White);
  assert(game.restore(saved.settings.gomoku, saved.settings.computer,
                      saved.replay.moves));
  game.publishState();
  assert(!board.winningLine.isNull() && game.canUndo());
  const auto &history = game.history();
  assert(history.result.code == "B+" && history.positions.size() == 10);
  assert(history.positions.at(8).winningLine.isNull());
  assert(history.positions.at(9).winningLine == board.winningLine);
  assert(!game.canPlay());
  game.play({4, 1});
  assert(status == "Black wins");
  game.undo();
  assert(board.winningLine.isNull() && board.lastMove.point == QPoint(3, 1));
  assert(history.result.code.isEmpty() && history.positions.size() == 9);
  game.play({5, 0});
  assert(board.black.contains(QPoint(5, 0)) &&
         !board.black.contains(QPoint(4, 0)));
}

static void checkComputerOpeningAndUndo() {
  GomokuGame game;
  Position board;
  QEventLoop loop;
  game.positionChanged = [&](Position position) {
    board = position;
    loop.quit();
  };
  game.status = [](QString) {};
  game.start({}, Stone::Black);
  waitForReply(loop);
  assert(board.black.size() == 1 && !game.canUndo());
  const auto opening = board.lastMove;
  game.resign();
  assert(game.canUndo() && board.lastMove == resignMove);
  game.undo();
  assert(!game.canUndo() && board.lastMove == opening &&
         game.turn() == Stone::White);
  game.play({0, 0});
  waitForReply(loop);
  assert(board.black.size() == 2 && board.white.size() == 1 && game.canUndo());
  game.undo();
  assert(board.black.size() == 1 && board.white.empty() &&
         board.lastMove == opening);
  assert(!game.canUndo());
}

int main(int argc, char **argv) {
  QCoreApplication app(argc, argv);
  checkCommandLine();
  checkRuleDefaults();
  checkSavedGames();
  checkSgfImport();
  checkImportedScores();
  checkScoreMarkConsistency();
  checkSavedPreferences();
  checkPreferenceBounds();
  checkInvalidPreferences();
  checkCoordinates();
  checkScoreMarks();
  checkGoScore();
  checkScoreDetails();
  checkGameRecords();
  checkResponses();
  checkGomokuResignation();
  checkForbiddenDraw();
  checkCrossingLines();
  checkOverlines();
  checkLargeBoard();
  checkWins();
  checkComputerChoice();
  checkGomokuWindowScores();
  checkForbiddenBlockScore();
  checkGomokuLevels();
  checkGomokuLookahead();
  checkGomokuSearch();
  checkDraw();
  checkLocalResignation();
  checkRejectedMoves();
  checkLocalDraw();
  checkRestartDuringReply();
  checkUndoAfterWin();
  checkComputerOpeningAndUndo();
}
