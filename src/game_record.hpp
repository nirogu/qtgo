#pragma once
#include "gtp.hpp"
#include "settings.hpp"

class GameRecord {
  const GameHistory &history;
  bool go;
  Stone computer;
  QString rules, details;
  double komi = 0;

  Stone color(int number) const {
    const auto first =
        history.positions.first().black.empty() ? Stone::Black : Stone::White;
    return number % 2 ? first : opposite(first);
  }

  static QString sgfPoint(QPoint point) {
    if (point == noPoint)
      return "[]";
    const QString letters = "abcdefghijklmnopqrstuvwxyz";
    return "[" + letters.mid(point.x(), 1) + letters.mid(point.y(), 1) + "]";
  }

public:
  const int size;

  GameRecord(const GameHistory &moves, Settings settings)
      : history(moves), go(settings.game == GameType::Go),
        computer(settings.computer),
        size(go ? settings.go.size : settings.gomoku.size) {
    if (go) {
      auto &options = settings.go;
      rules = options.rules == Rules::Japanese ? "Japanese" : "Chinese";
      komi = options.komi();
      details = options.ko();
      if (computer != Stone::Empty)
        details +=
            QString(" --level %1 ").arg(options.level) +
            (options.neverResign ? "--never-resign" : "--resign-allowed");
    } else {
      switch (settings.gomoku.overlines) {
      case Overlines::Freestyle:
        rules = "Freestyle";
        break;
      case Overlines::ExactFive:
        rules = "Standard";
        break;
      case Overlines::Forbidden:
        rules = "Forbidden overlines";
        break;
      }
    }
  }

  QString title() const {
    return QString("%1 · %2×%2 · %3")
        .arg(go ? "Go" : "Gomoku")
        .arg(size)
        .arg(rules);
  }

  QString moveLabel(int number) const {
    if (!number)
      return "Start";
    const auto move = history.positions.at(number).lastMove;
    return QString("%1. %2 %3")
        .arg(number)
        .arg(playerName(color(number)),
             move == noPoint ? "Pass" : gtp::vertex(size, move));
  }

  QString text() const {
    QString out = title() + "\n";
    out += computer == Stone::Empty
               ? "Two players\n"
               : "Computer plays " + playerName(computer) + "\n";
    if (go) {
      out += QString("Komi %1 · GNU Go %2\n").arg(komi).arg(details);
      const auto &stones = history.positions.first().black;
      if (!stones.empty()) {
        out += QString("Black handicap (%1)").arg(stones.size());
        for (auto p : stones)
          out += " " + gtp::vertex(size, p);
        out += "\n";
      }
    }
    for (int i = 1; i < history.positions.size(); ++i)
      out += moveLabel(i) + "\n";
    if (!history.result.text.isEmpty())
      out += history.result.text + "\n";
    return out;
  }

  QString sgf() const {
    QString out = QString("(;FF[4]GM[%1]CA[UTF-8]SZ[%2]RU[%3]")
                      .arg(go ? 1 : 4)
                      .arg(size)
                      .arg(rules);
    if (computer != Stone::Empty)
      out += QString("%1[%2]").arg(computer == Stone::Black ? "PB" : "PW",
                                   go ? "GNU Go" : "QtGo");
    if (go) {
      out += QString("KM[%1]GC[GNU Go %2]").arg(komi).arg(details);
      const auto &stones = history.positions.first().black;
      if (!stones.empty()) {
        out += QString("HA[%1]PL[W]AB").arg(stones.size());
        for (auto p : stones)
          out += sgfPoint(p);
      }
    }
    if (!history.result.code.isEmpty())
      out += "RE[" + history.result.code + "]";
    for (int i = 1; i < history.positions.size(); ++i) {
      out += color(i) == Stone::Black ? ";B" : ";W";
      out += sgfPoint(history.positions.at(i).lastMove);
    }
    return out + ")\n";
  }
};
