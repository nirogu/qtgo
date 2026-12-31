#pragma once
#include "settings.hpp"
#include <QStringList>
#include <algorithm>

struct SavedGame {
  static constexpr int maxMoves = GameHistory::maxMoves;
  static constexpr int maxBytes = 1024 * 1024;

  static QString moveLimitError() {
    return QString("This game exceeds the limit of %1 moves.").arg(maxMoves);
  }

  Settings settings;
  GameReplay replay;
  QString error;
  QStringList skipped;
};

// Read the first game and follow its first branch at each fork. Parse the
// other branches too, so delimiters inside escaped comments stay harmless.
class SgfReader {
  using Node = QMap<QString, QStringList>;
  QString text;
  qsizetype pos = 0;
  SavedGame game;
  bool root = true;
  bool twoPasses = false;
  bool invalidMarks = false;
  int size = 0;
  Stone next = Stone::Black;
  QString result, scoreText;

  bool fail(const QString &message) {
    game.error = message;
    return false;
  }

  void skip(const QString &what) {
    if (!game.skipped.contains(what))
      game.skipped.append(what);
  }

  void skipSpace() {
    while (pos < text.size() && text.at(pos).isSpace())
      ++pos;
  }

  bool take(QChar c) {
    skipSpace();
    if (pos == text.size() || text.at(pos) != c)
      return false;
    ++pos;
    return true;
  }

  bool readNode(Node &node) {
    while (true) {
      const auto start = pos;
      while (pos < text.size() && text.at(pos) >= 'A' && text.at(pos) <= 'Z')
        ++pos;
      if (pos == start)
        return true;
      const auto name = text.mid(start, pos - start);
      if (node.contains(name) || !take('['))
        return false;
      auto &values = node[name];
      do {
        QString value;
        while (pos < text.size() && text.at(pos) != ']') {
          if (text.at(pos) == '\\' && ++pos == text.size())
            return false;
          value += text.at(pos++);
        }
        if (!take(']'))
          return false;
        values.append(value);
      } while (take('['));
    }
  }

  bool tree(bool main, int depth) {
    if (depth > 128 || !take(';'))
      return false;
    do {
      Node node;
      skipSpace();
      if (!readNode(node) || (main && !apply(node)))
        return false;
    } while (take(';'));
    bool first = true;
    while (take('(')) {
      if (!first && main)
        skip("side variations");
      if (!tree(main && first, depth + 1))
        return false;
      first = false;
    }
    return take(')');
  }

  QString field(Node &node, const QString &name, const QString &fallback = {}) {
    const auto values = node.take(name);
    if (values.empty())
      return fallback;
    if (values.size() != 1)
      fail("Invalid SGF property values.");
    return values.first();
  }

  QPoint point(const QString &value) const {
    if (value.size() != 2)
      return noPoint;
    const QPoint p(value.at(0).unicode() - 'a', value.at(1).unicode() - 'a');
    return onBoard(p, size) ? p : noPoint;
  }

  bool points(const QStringList &values, QList<QPoint> &out) const {
    for (const auto &value : values) {
      const auto p = point(value);
      if (p == noPoint || out.contains(p))
        return false;
      out.append(p);
    }
    return true;
  }

  void readPlayers(Node &node, bool go) {
    const auto name = field(node, "QC", "none");
    const auto computer = settingNames::computers.key(name, Stone::Empty);
    game.settings.computer = computer;
    if (computer == Stone::Empty && name != "none")
      skip("unknown computer setting");

    const QString engine = go ? "GNU Go" : "QtGo";
    const auto black = field(node, "PB");
    const auto white = field(node, "PW");
    if ((!black.isEmpty() && (black != engine || computer != Stone::Black)) ||
        (!white.isEmpty() && (white != engine || computer != Stone::White)))
      skip("player names");
  }

  bool goOptions(Node &node) {
    auto &go = game.settings.go;
    const auto rules = field(node, "RU", "Japanese").toLower();
    if (!settingNames::rules.values().contains(rules))
      return fail("Unsupported Go rules. Choose Japanese or Chinese rules.");
    go = GoSettings{.size = size, .rules = settingNames::rules.key(rules)};
    bool ok;
    go.handicap = field(node, "HA", "0").toInt(&ok);
    if (!ok || !validHandicap(go.handicap) ||
        node.value("AB").size() != go.handicap ||
        !points(node.take("AB"), game.replay.handicap))
      return fail(
          "Only fixed Go handicaps of two to nine stones are supported.");
    if (go.handicap)
      next = Stone::White;
    if (node.contains("KM")) {
      go.setKomi(field(node, "KM").toDouble(&ok));
      if (!ok || !validKomi(go.komi()))
        return fail("Invalid or unsupported komi.");
    }

    if (node.contains("QK")) {
      const auto ko = settingNames::koNames.key(field(node, "QK"));
      if (ko.isEmpty())
        return fail("Unsupported Go ko rule.");
      go.ko = ko;
    }
    const int level = field(node, "QL", "5").toInt(&ok);
    if (!ok || !validLevel(level))
      skip("invalid GNU Go level");
    else
      go.level = level;
    const auto never = field(node, "QN", "0");
    if (never != "0" && never != "1")
      skip("invalid GNU Go resignation setting");
    go.neverResign = never == "1";
    return true;
  }

  bool setup(Node &node) {
    if (field(node, "FF", "4") != "4")
      return fail("Unsupported SGF version. QtGo reads FF[4] files.");
    node.remove("CA");
    node.remove("AP");
    const auto type = field(node, "GM", "1");
    if (type != "1" && type != "4")
      return fail("Unsupported game. QtGo plays Go and Gomoku.");
    const bool go = type == "1";
    game.settings.game = go ? GameType::Go : GameType::Gomoku;
    size = field(node, "SZ", go ? "19" : "15").toInt();
    if (!(go ? validGoSize(size) : validGomokuSize(size)))
      return fail(go ? "Unsupported Go board size. Use 9, 13 or 19."
                     : "Unsupported Gomoku board size. Use 15 or 19.");
    readPlayers(node, go);
    if (!field(node, "GC").isEmpty())
      skip("game comments");
    result = field(node, "RE");
    if (go) {
      // A recorded score can end the main line without explicit passes.
      auto score = result == "Draw" ? goResult(0) : parseGoScore(result);
      if (score.code != "?") {
        score.imported = true;
        game.replay.result = score;
        result.clear();
      }
      return goOptions(node);
    }
    auto &gomoku = game.settings.gomoku;
    gomoku.size = size;
    if (node.contains("QL")) {
      if (const auto level = gomokuLevelFromName(field(node, "QL")))
        gomoku.level = *level;
      else
        skip("invalid Gomoku level");
    }
    const auto rules = field(node, "RU", "Standard").toLower();
    if (rules == "forbidden overlines")
      gomoku.overlines = Overlines::Forbidden;
    else if (rules == "freestyle")
      gomoku.overlines = Overlines::Freestyle;
    else if (rules != "standard")
      return fail("Unsupported Gomoku rules.");
    return true;
  }

  void appendMove(Move move) {
    auto &moves = game.replay.moves;
    if (moves.size() >= SavedGame::maxMoves) {
      fail(SavedGame::moveLimitError());
      return;
    }
    // Marks describe a position. Never carry earlier annotations forward.
    if (!game.replay.marks.empty() || invalidMarks) {
      skip("annotations or other properties");
      game.replay.marks = {};
      invalidMarks = false;
    }
    twoPasses = move == passMove && moves.endsWith(passMove);
    moves.append(move);
    next = opposite(next);
  }

  bool apply(Node &node) {
    if (root && !setup(node))
      return false;
    root = false;
    for (const auto key :
         {"AB", "AW", "AE", "HA", "SZ", "RU", "GM", "KM", "QK"})
      if (node.contains(key))
        return fail("Unsupported board setup or rule change.");
    const auto color = next == Stone::Black ? "B" : "W";
    if (field(node, "PL", color) != color)
      return fail("Unsupported starting player or turn change.");
    const auto opponent = next == Stone::Black ? "W" : "B";
    if (node.contains(opponent) || (twoPasses && node.contains(color)))
      return fail("Invalid or unsupported move sequence.");
    if (node.contains(color)) {
      const auto move = field(node, color);
      if (game.settings.game == GameType::Go &&
          (move.isEmpty() || move == "tt")) {
        appendMove(passMove);
      } else {
        const auto p = point(move);
        if (p == noPoint)
          return fail("Invalid move coordinate.");
        appendMove(Move::place(p));
      }
    }
    if (twoPasses || game.replay.result.imported) {
      auto &marks = game.replay.marks;
      if (!points(node.take("TB"), marks.blackTerritory) ||
          !points(node.take("TW"), marks.whiteTerritory) ||
          !points(node.take("QD"), marks.dead)) {
        invalidMarks = true;
      }
      if (twoPasses && node.contains("QS"))
        scoreText = field(node, "QS");
    }
    if (!node.empty())
      skip("annotations or other properties");
    return game.error.isEmpty();
  }

  void finish() {
    auto &replay = game.replay;
    if (result == "W+R" || result == "B+R" || result == "W+Resign" ||
        result == "B+Resign") {
      const auto winner = result.front() == 'B' ? Stone::Black : Stone::White;
      if (twoPasses || winner == next)
        fail("The resignation conflicts with the moves.");
      else
        appendMove(resignMove);
    } else if (twoPasses && result == "?" &&
               scoreText.startsWith("GNU Go score - ") &&
               scoreText.size() <= 48 &&
               std::ranges::all_of(
                   scoreText, [](QChar c) { return c >= ' ' && c <= '~'; })) {
      replay.result = {scoreText, "?", true};
    } else if (game.settings.game == GameType::Gomoku &&
               (result == "B+" || result == "W+" || result == "0"))
      replay.result.code = result;
    else if (!result.isEmpty())
      skip("unsupported game result");
    // Score marks can span several nodes. Keep the whole set or none.
    if (invalidMarks) {
      skip("unsupported score marks");
      replay.marks = {};
    } else if (replay.result.code.isEmpty() && !replay.marks.empty()) {
      skip("score marks without a score");
      replay.marks = {};
    }
  }

  SavedGame parse(const QByteArray &bytes) {
    if (bytes.size() > SavedGame::maxBytes)
      fail("The SGF file is too large.");
    else {
      text = QString::fromUtf8(bytes);
      bool valid = take('(') && tree(true, 0);
      while (valid && take('(')) {
        skip("additional games");
        valid = tree(false, 0);
      }
      if (valid && pos == text.size())
        finish();
      else if (game.error.isEmpty())
        fail("Invalid SGF file.");
    }
    return game;
  }

public:
  static SavedGame read(const QByteArray &bytes) {
    return SgfReader().parse(bytes);
  }
};
