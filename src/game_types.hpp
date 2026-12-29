#pragma once
#include <QLine>
#include <QList>
#include <QPoint>
#include <QString>
#include <cmath>

enum class Stone { Empty, Black, White };

inline QString playerName(Stone color) {
  Q_ASSERT(color != Stone::Empty);
  return color == Stone::Black ? "Black" : "White";
}

constexpr Stone opposite(Stone color) {
  Q_ASSERT(color != Stone::Empty);
  return color == Stone::Black ? Stone::White : Stone::Black;
}

constexpr bool onBoard(QPoint p, int size) {
  return p.x() >= 0 && p.y() >= 0 && p.x() < size && p.y() < size;
}

inline constexpr QPoint noPoint{-1, -1};
inline const QString boardColumns = "ABCDEFGHJKLMNOPQRST";

struct Move {
  enum Kind { Start, Place, Pass, Resign };
  Kind kind = Start;
  QPoint point = noPoint;

  static constexpr Move place(QPoint p) { return {Place, p}; }
  bool operator==(const Move &) const = default;
};

inline constexpr Move passMove{Move::Pass}, resignMove{Move::Resign};

struct Position {
  QList<QPoint> black;
  QList<QPoint> white;
  Move lastMove;
  QLine winningLine{};
};

struct GameResult {
  QString text, code;
  bool importedText = false;

  QString displayText() const { return importedText ? "Saved " + text : text; }

  static GameResult resignation(Stone winner) {
    return {playerName(winner) + " wins by resignation",
            winner == Stone::Black ? "B+R" : "W+R"};
  }
};

inline GameResult goResult(double whiteLead) {
  if (whiteLead == 0)
    return {"Draw", "0"};
  Stone winner = whiteLead > 0 ? Stone::White : Stone::Black;
  double margin = std::abs(whiteLead);
  return {playerName(winner) + " wins by " + QString::number(margin) +
              (margin == 1 ? " point" : " points"),
          (winner == Stone::Black ? "B+" : "W+") + QString::number(margin)};
}

inline GameResult parseGoScore(const QString &score) {
  if (score == "0" || score == "0.0")
    return {"Draw", "0"};
  if (score.startsWith("B+") || score.startsWith("W+")) {
    bool ok;
    double margin = score.mid(2).toDouble(&ok);
    if (ok && std::isfinite(margin) && margin > 0)
      return goResult(score.front() == 'B' ? -margin : margin);
  }
  return {"GNU Go score - " + score, "?"};
}

struct ScoreMarks {
  QList<QPoint> blackTerritory, whiteTerritory, dead;

  bool empty() const {
    return blackTerritory.empty() && whiteTerritory.empty() && dead.empty();
  }
};

struct GameReplay {
  QList<Move> moves;
  QList<QPoint> handicap;
  GameResult result;
  ScoreMarks marks;
};

struct GameHistory {
  // Index zero holds the opening setup. Each later position includes the
  // move that produced it, including passes and resignations.
  QList<Position> positions{Position{}};
  GameResult result;
  ScoreMarks marks;

  bool inProgress() const {
    return result.code.isEmpty() && positions.size() > 1;
  }

  GameReplay replayThrough(int move) const {
    Q_ASSERT(move >= 0 && move < positions.size());
    // Only the opening setup and moves belong to the new line of play.
    GameReplay replay;
    replay.handicap = positions.first().black;
    for (int i = 1; i <= move; ++i)
      replay.moves.append(positions.at(i).lastMove);
    return replay;
  }

  void update(qsizetype moveCount, const Position &position) {
    // Undo and engine replay replace the tail at the restored move number.
    Q_ASSERT(moveCount <= positions.size());
    positions.resize(moveCount);
    positions.append(position);
    result = {};
    marks = {};
  }
};
