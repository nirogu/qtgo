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

inline QString boardCoordinate(int size, QPoint point) {
  if (!onBoard(point, size))
    return {};
  return boardColumns.mid(point.x(), 1) + QString::number(size - point.y());
}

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
  bool imported = false;

  QString displayText() const {
    return imported ? "Saved score - " + text : text;
  }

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

  bool operator==(const ScoreMarks &) const = default;

  bool consistentWith(const Position &board) const {
    for (const auto point : dead)
      if (!board.black.contains(point) && !board.white.contains(point))
        return false;
    for (const auto point : blackTerritory)
      if (whiteTerritory.contains(point) || board.black.contains(point) ||
          (board.white.contains(point) && !dead.contains(point)))
        return false;
    for (const auto point : whiteTerritory)
      if (board.white.contains(point) ||
          (board.black.contains(point) && !dead.contains(point)))
        return false;
    return true;
  }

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
  static constexpr int maxMoves = 1000;

  // Index zero holds the opening setup. Each later position includes the
  // move that produced it, including passes and resignations.
  QList<Position> positions{Position{}};
  GameResult result;
  ScoreMarks marks;

  Stone firstPlayer() const {
    return positions.first().black.empty() ? Stone::Black : Stone::White;
  }

  qsizetype moveCount() const { return positions.size() - 1; }

  bool inProgress() const { return result.code.isEmpty() && moveCount() > 0; }

  QList<Move> movesThrough(qsizetype move) const {
    Q_ASSERT(move >= 0 && move <= moveCount());
    QList<Move> moves;
    moves.reserve(move);
    for (qsizetype i = 1; i <= move; ++i)
      moves.append(positions.at(i).lastMove);
    return moves;
  }

  QList<Move> moves() const { return movesThrough(moveCount()); }

  GameReplay replayThrough(qsizetype move) const {
    // Only the opening setup and moves belong to the new line of play.
    return {movesThrough(move), positions.first().black, {}, {}};
  }

  void setPositionAt(qsizetype index, const Position &position) {
    // Undo and engine replay replace the tail at the restored move number.
    Q_ASSERT(index >= 0 && index <= positions.size());
    positions.resize(index);
    positions.append(position);
    result = {};
    marks = {};
  }
};
