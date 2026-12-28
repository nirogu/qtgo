#pragma once
#include "gomoku.hpp"
#include <limits>

namespace gomoku_ai {

// Each five point window scores by stone count.
inline constexpr int winningScore = std::numeric_limits<int>::max();
inline constexpr int attackScore[] = {0, 20, 200, 4000};
inline constexpr int defenseScore[] = {0, 16, 160, 3000, 100000};

// A five with a matching stone just beyond either end would be an overline.
inline bool canWinLine(const Gomoku &game, QPoint start, QPoint direction,
                       Stone color) {
  if (game.rule() == Overlines::Freestyle)
    return true;
  auto before = start - direction, after = start + direction * 5;
  return (!game.inside(before) || game.at(before) != color) &&
         (!game.inside(after) || game.at(after) != color);
}

inline int evaluate(const Gomoku &game, QPoint p, Stone ownColor) {
  const Stone rival = opposite(ownColor);
  const QPoint center(game.boardSize() / 2, game.boardSize() / 2);
  bool opponentCanPlay = game.legal(p, rival);
  int score = 2 * game.boardSize() - (p - center).manhattanLength();
  // Evaluate every possible five through this point, including broken lines.
  for (auto direction : Gomoku::directions) {
    for (int offset = 0; offset < 5; ++offset) {
      auto start = p - direction * offset;
      if (!game.inside(start) || !game.inside(start + direction * 4))
        continue;
      int ownCount = 0, opponentCount = 0;
      for (int i = 0; i < 5; ++i) {
        auto stone = game.at(start + direction * i);
        if (stone == ownColor)
          ++ownCount;
        else if (stone != Stone::Empty)
          ++opponentCount;
      }
      if (!opponentCount && canWinLine(game, start, direction, ownColor)) {
        if (ownCount == 4)
          return winningScore;
        score += attackScore[ownCount];
      }
      if (!ownCount && opponentCanPlay &&
          canWinLine(game, start, direction, rival))
        score += defenseScore[opponentCount];
    }
  }
  return score;
}

} // namespace gomoku_ai

inline QPoint computerMove(const Gomoku &game) {
  using namespace gomoku_ai;
  const Stone ownColor = game.turn();
  QPoint best = noPoint;
  int highest = -1;
  for (int y = 0; y < game.boardSize(); ++y) {
    for (int x = 0; x < game.boardSize(); ++x) {
      QPoint p(x, y);
      if (!game.legal(p, ownColor))
        continue;
      int score = evaluate(game, p, ownColor);
      if (score == winningScore)
        return p;
      if (score > highest) {
        highest = score;
        best = p;
      }
    }
  }
  return best;
}
