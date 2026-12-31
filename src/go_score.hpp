#pragma once
#include "settings.hpp"
#include <QSet>
#include <algorithm>

struct GoScore {
  struct Side {
    qsizetype territory = 0, captures = 0, deadOpponents = 0, living = 0;
    int compensation = 0;
    double komi = 0;

    double total(Rules rules) const {
      return territory +
             (rules == Rules::Japanese ? captures + deadOpponents : living) +
             compensation + komi;
    }
  };

  Side black, white;
  Rules rules;
  bool estimated, matches;

  GoScore(const GameHistory &game, const GoSettings &settings,
          const QString &scoreCode)
      : rules(settings.rules),
        estimated(game.positions.last().lastMove == resignMove) {
    const auto &board = game.positions.last();
    const auto &marks = game.marks;
    // GNU Go lists dead stones separately. SGF territory can already
    // include the intersections they vacate.
    const QSet<QPoint> dead(marks.dead.cbegin(), marks.dead.cend());
    auto count = [&](Side &side, const QList<QPoint> &territory,
                     const QList<QPoint> &opponents) {
      QSet<QPoint> points(territory.cbegin(), territory.cend());
      for (auto point : dead) {
        if (opponents.contains(point)) {
          points.insert(point);
          ++side.deadOpponents;
        }
      }
      side.territory = points.size();
    };
    count(black, marks.blackTerritory, board.white);
    count(white, marks.whiteTerritory, board.black);
    black.living = board.black.size() - white.deadOpponents;
    white.living = board.white.size() - black.deadOpponents;
    white.komi = settings.komi();

    for (qsizetype i = 1; i < game.positions.size(); ++i) {
      const auto &before = game.positions.at(i - 1);
      const auto &after = game.positions.at(i);
      black.captures +=
          std::max<qsizetype>(0, before.white.size() - after.white.size());
      white.captures +=
          std::max<qsizetype>(0, before.black.size() - after.black.size());
    }
    const double lead = white.total(rules) - black.total(rules);
    matches = goResult(lead).code == scoreCode;
    // GNU Go compensates White for fixed handicap stones under Chinese
    // rules. Other SGF writers may already include this in komi.
    if (!matches && rules == Rules::Chinese && settings.handicap &&
        goResult(lead + settings.handicap).code == scoreCode) {
      white.compensation = settings.handicap;
      matches = true;
    }
  }
};
