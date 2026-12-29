#pragma once
#include "settings.hpp"
#include <QLine>
#include <vector>

class Gomoku {
public:
  Gomoku(int boardSize = 15, Overlines rule = Overlines::ExactFive)
      : size(boardSize), overlines(rule),
        cells(static_cast<size_t>(size) * size) {}

  int boardSize() const { return size; }
  Overlines rule() const { return overlines; }
  bool resigned() const {
    return !moves.empty() && moves.back().kind == Move::Resign;
  }
  Stone winner() const {
    if (resigned())
      return turn();
    return line.isNull() ? Stone::Empty : at(line.p1());
  }
  size_t moveCount() const { return moves.size(); }

  bool inside(QPoint p) const { return onBoard(p, size); }
  Stone at(QPoint p) const { return cells[index(p)]; }
  Stone turn() const { return moves.size() % 2 ? Stone::White : Stone::Black; }

  Position position() const {
    Position result;
    for (auto move : moves)
      if (move.kind == Move::Place)
        (at(move.point) == Stone::Black ? result.black : result.white)
            .append(move.point);
    if (!moves.empty())
      result.lastMove = moves.back();
    result.winningLine = line;
    return result;
  }

  bool finished() const {
    if (winner() != Stone::Empty || moves.size() == cells.size())
      return true;
    if (overlines != Overlines::Forbidden)
      return false;
    for (int y = 0; y < size; ++y)
      for (int x = 0; x < size; ++x)
        if (legal({x, y}, turn()))
          return false;
    return true;
  }

  bool play(QPoint p) { return play(Move::place(p)); }

  bool play(Move move) {
    if (move.kind == Move::Resign) {
      if (finished())
        return false;
      moves.push_back(move);
      return true;
    }
    auto p = move.point;
    if (move.kind != Move::Place || winner() != Stone::Empty ||
        !legal(p, turn()))
      return false;
    auto color = turn();
    cells[index(p)] = color;
    moves.push_back(move);
    for (auto direction : directions) {
      auto candidate = lineThrough(p, direction, color);
      int length = lineLength(candidate);
      if (length == 5 || (length > 5 && overlines == Overlines::Freestyle)) {
        line = candidate;
        break;
      }
    }
    return true;
  }

  void undo() {
    if (moves.empty())
      return;
    auto move = moves.back();
    if (move.kind == Move::Place)
      cells[index(move.point)] = Stone::Empty;
    moves.pop_back();
    line = {};
  }

  bool legal(QPoint p, Stone color) const {
    if (!inside(p) || at(p) != Stone::Empty)
      return false;
    if (overlines == Overlines::Forbidden) {
      for (auto direction : directions)
        if (lineLength(lineThrough(p, direction, color)) > 5)
          return false;
    }
    return true;
  }

  static constexpr QPoint directions[] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};

private:
  int size;
  Overlines overlines;
  QLine line;
  std::vector<Move> moves;
  std::vector<Stone> cells;

  int index(QPoint p) const { return p.y() * size + p.x(); }

  QLine lineThrough(QPoint p, QPoint direction, Stone color) const {
    return {lineEnd(p, -direction, color), lineEnd(p, direction, color)};
  }

  static int lineLength(QLine line) {
    return 1 + qMax(qAbs(line.dx()), qAbs(line.dy()));
  }

  QPoint lineEnd(QPoint p, QPoint direction, Stone color) const {
    while (inside(p + direction) && at(p + direction) == color)
      p += direction;
    return p;
  }
};
