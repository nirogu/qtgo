#pragma once
#include "gomoku.hpp"
#include <QDeadlineTimer>
#include <QRandomGenerator>
#include <algorithm>
#include <cstdlib>
#include <stop_token>
#include <vector>

namespace gomoku_ai {

inline constexpr int searchTimeMs = 180;
// A lone stone is worth ten. Each additional stone multiplies that by ten.
inline constexpr int windowScore[] = {0, 10, 100, 1'000, 10'000};
// A win outweighs all five-point windows on a 19x19 board combined.
inline constexpr int winningScore = 100'000'000;
inline constexpr int infinity = 1'000'000'000;

// A five with a matching stone just beyond either end would be an overline.
inline bool canWinLine(const Gomoku &game, QPoint start, QPoint direction,
                       Stone color) {
  if (game.rule() == Overlines::Freestyle)
    return true;
  auto before = start - direction, after = start + direction * 5;
  return (!game.inside(before) || game.at(before) != color) &&
         (!game.inside(after) || game.at(after) != color);
}

// A window belongs to one color or contributes nothing. Use the sign
// for the side to move, so both move ranking and search share the weights.
inline int windowValue(const Gomoku &game, QPoint start, QPoint direction) {
  Stone color = Stone::Empty;
  int count = 0;
  QPoint gap;
  for (int i = 0; i < 5; ++i) {
    const auto p = start + direction * i;
    const auto stone = game.at(p);
    if (stone == Stone::Empty) {
      gap = p;
      continue;
    }
    if (color != Stone::Empty && stone != color)
      return 0;
    color = stone;
    ++count;
  }
  if (!count || count == 5 || !canWinLine(game, start, direction, color))
    return 0;
  // Filling the only gap can create a forbidden overline in another direction.
  if (count == 4 && !game.legal(gap, color))
    return 0;
  return color == game.turn() ? windowScore[count] : -windowScore[count];
}

struct Candidate {
  QPoint point;
  int score = 0;
};

inline Candidate evaluate(const Gomoku &game, QPoint p) {
  const bool opponentCanPlay = game.legal(p, opposite(game.turn()));
  Candidate move{p};
  // Both extending a line and denying the opponent a point add value.
  for (auto direction : Gomoku::directions) {
    for (int offset = 0; offset < 5; ++offset) {
      auto start = p - direction * offset;
      if (!game.inside(start) || !game.inside(start + direction * 4))
        continue;
      const int value = windowValue(game, start, direction);
      if (value >= 0 || opponentCanPlay)
        move.score += std::abs(value);
    }
  }
  return move;
}

// Break ties by proximity to the center, then by board order.
inline std::vector<Candidate> rankedMoves(const Gomoku &game, size_t limit) {
  const Stone ownColor = game.turn();
  const QPoint center(game.boardSize() / 2, game.boardSize() / 2);
  auto better = [center](Candidate a, Candidate b) {
    if (a.score != b.score)
      return a.score > b.score;
    return (a.point - center).manhattanLength() <
           (b.point - center).manhattanLength();
  };
  std::vector<Candidate> moves;
  moves.reserve(limit + 1);
  for (int y = 0; y < game.boardSize(); ++y) {
    for (int x = 0; x < game.boardSize(); ++x) {
      QPoint p(x, y);
      if (!game.legal(p, ownColor))
        continue;
      const auto move = evaluate(game, p);
      if (moves.size() == limit && !better(move, moves.back()))
        continue;
      auto pos = std::upper_bound(moves.begin(), moves.end(), move, better);
      moves.insert(pos, move);
      if (moves.size() > limit)
        moves.pop_back();
    }
  }
  return moves;
}

// Count each five-point window once from the perspective of the player to move.
inline int evaluatePosition(const Gomoku &game) {
  int score = 0;
  for (auto direction : Gomoku::directions) {
    for (int y = 0; y < game.boardSize(); ++y) {
      for (int x = 0; x < game.boardSize(); ++x) {
        const QPoint start(x, y);
        if (game.inside(start + 4 * direction))
          score += windowValue(game, start, direction);
      }
    }
  }
  return score;
}

struct Difficulty {
  int depth;
  size_t candidates;
};

inline Difficulty difficulty(GomokuLevel level) {
  switch (level) {
  case GomokuLevel::Beginner:
    return {1, 4};
  case GomokuLevel::Easy:
    return {1, 1};
  case GomokuLevel::Normal:
    return {2, 6};
  case GomokuLevel::Hard:
    return {3, 8};
  case GomokuLevel::Expert:
    return {4, 10};
  }
  Q_UNREACHABLE();
}

struct Search {
  size_t width;
  QDeadlineTimer deadline;
  std::stop_token stop;
  bool interrupted = false;

  int negamax(Gomoku &game, int depth, int alpha, int beta, QPoint &best) {
    if (stop.stop_requested() || deadline.hasExpired()) {
      interrupted = true;
      return 0;
    }
    // Favor earlier wins and later losses.
    if (game.winner() != Stone::Empty)
      return -winningScore - depth;
    if (game.finished())
      return 0;
    if (depth == 0)
      return evaluatePosition(game);

    int value = -infinity;
    for (auto move : rankedMoves(game, width)) {
      game.play(move.point);
      QPoint reply;
      const int score = -negamax(game, depth - 1, -beta, -alpha, reply);
      game.undo();
      if (interrupted)
        return 0;
      if (score > value) {
        value = score;
        best = move.point;
      }
      alpha = std::max(alpha, value);
      if (alpha >= beta)
        break;
    }
    return value;
  }
};

} // namespace gomoku_ai

inline QPoint
computerMove(Gomoku game, GomokuLevel level = GomokuLevel::Normal,
             std::stop_token stop = {},
             QDeadlineTimer deadline = QDeadlineTimer(gomoku_ai::searchTimeMs,
                                                      Qt::PreciseTimer),
             QRandomGenerator &random = *QRandomGenerator::global()) {
  using namespace gomoku_ai;
  if (game.winner() != Stone::Empty)
    return noPoint;
  const auto limits = difficulty(level);
  const auto moves = rankedMoves(game, limits.candidates);
  if (moves.empty())
    return noPoint;
  if (moves.size() == 1)
    return moves.front().point;
  if (level == GomokuLevel::Beginner)
    return moves[random.bounded(static_cast<int>(moves.size()))].point;

  // Always retain a legal move from the last complete depth.
  QPoint best = moves.front().point;
  if (!game.moveCount())
    return best;
  Search search{limits.candidates, deadline, stop};
  for (int depth = 2; depth <= limits.depth; ++depth) {
    QPoint choice;
    search.negamax(game, depth, -infinity, infinity, choice);
    if (search.interrupted)
      break;
    best = choice;
  }
  return best;
}
