#pragma once
#include <QLine>
#include <QList>
#include <QPoint>
#include <QString>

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

struct Position {
  QList<QPoint> black;
  QList<QPoint> white;
  QPoint lastMove = noPoint;
  QLine winningLine{};
};

struct ScoreMarks {
  QList<QPoint> blackTerritory, whiteTerritory, dead;

  bool empty() const {
    return blackTerritory.empty() && whiteTerritory.empty() && dead.empty();
  }
};
