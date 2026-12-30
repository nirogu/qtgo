#pragma once
#include "gtp.hpp"
#include "settings.hpp"

class GameRecord {
  bool go;
  Stone computer;
  QString rules, details, properties;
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
  const GameHistory &history;
  const int size;

  GameRecord(const GameHistory &moves, const Settings &settings)
      : go(settings.game == GameType::Go), computer(settings.computer),
        history(moves), size(go ? settings.go.size : settings.gomoku.size) {
    properties = "QC[" + settingNames::computers.value(computer) + "]";
    if (go) {
      auto &options = settings.go;
      rules = options.rules == Rules::Japanese ? "Japanese" : "Chinese";
      komi = options.komi();
      properties += QString("QK[%1]QL[%2]QN[%3]")
                        .arg(settingNames::koNames.value(options.ko))
                        .arg(options.level)
                        .arg(options.neverResign ? 1 : 0);
      details = options.ko;
      if (computer != Stone::Empty)
        details +=
            QString(" --level %1 ").arg(options.level) +
            (options.neverResign ? "--never-resign" : "--resign-allowed");
    } else {
      properties += QString("QL[%1]").arg(
          settingNames::gomokuLevels.value(settings.gomoku.level));
      if (computer != Stone::Empty)
        details = QString(" · %1").arg(levelLabel(settings.gomoku.level));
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
    QString action;
    if (move.kind == Move::Resign)
      action = "Resign";
    else if (move.kind == Move::Pass)
      action = "Pass";
    else
      action = gtp::vertex(size, move.point);
    return QString("%1. %2 %3")
        .arg(number)
        .arg(playerName(color(number)), action);
  }

  QString text() const {
    QString out = title() + "\n";
    out += computer == Stone::Empty ? "Two players"
                                    : "Computer plays " + playerName(computer);
    if (!go)
      out += details;
    out += "\n";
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
    for (int i = 1; i <= history.moveCount(); ++i)
      out += moveLabel(i) + "\n";
    if (!history.result.text.isEmpty())
      out += history.result.displayText() + "\n";
    return out;
  }

  QString sgf() const {
    QString out = QString("(;FF[4]GM[%1]CA[UTF-8]SZ[%2]RU[%3]")
                      .arg(go ? 1 : 4)
                      .arg(size)
                      .arg(rules);
    out += properties;
    if (computer != Stone::Empty)
      out += QString("%1[%2]").arg(computer == Stone::Black ? "PB" : "PW",
                                   go ? "GNU Go" : "QtGo");
    if (go) {
      out += QString("KM[%1]").arg(komi);
      const auto &stones = history.positions.first().black;
      if (!stones.empty()) {
        out += QString("HA[%1]PL[W]AB").arg(stones.size());
        for (auto p : stones)
          out += sgfPoint(p);
      }
    }
    if (!history.result.code.isEmpty())
      out += "RE[" + history.result.code + "]";
    for (int i = 1; i <= history.moveCount(); ++i) {
      const auto move = history.positions.at(i).lastMove;
      if (move.kind == Move::Resign)
        break; // SGF records resignation in RE alone.
      out += color(i) == Stone::Black ? ";B" : ";W";
      out += sgfPoint(move.point);
    }
    // Territory estimates after resignation are for review only.
    if (go && !history.result.code.isEmpty() &&
        history.positions.last().lastMove != resignMove) {
      auto points = [&](const QString &name, const QList<QPoint> &list) {
        if (!list.empty()) {
          out += name;
          for (auto p : list)
            out += sgfPoint(p);
        }
      };
      points("TB", history.marks.blackTerritory);
      points("TW", history.marks.whiteTerritory);
      points("QD", history.marks.dead);
      if (history.result.code == "?") {
        auto text = history.result.text;
        out += "QS[" + text.replace("\\", "\\\\").replace("]", "\\]") + "]";
      }
    }
    return out + ")\n";
  }
};
