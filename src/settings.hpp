#pragma once
#include "game_types.hpp"
#include <QString>
#include <cmath>

enum class GameType { Go, Gomoku };
enum class Overlines { Freestyle, ExactFive, Forbidden };
enum class Rules { Japanese, Chinese };

inline bool validGoSize(int size) {
  return size == 9 || size == 13 || size == 19;
}
inline bool validGomokuSize(int size) { return size == 15 || size == 19; }
inline bool validHandicap(int stones) {
  return stones == 0 || (stones >= 2 && stones <= 9);
}
inline bool validKomi(double komi) {
  return komi >= -99 && komi <= 99 && std::round(komi * 10) == komi * 10;
}

struct RuleSettings {
  QString ko;
  double evenKomi;
  double handicapKomi = 0.5;
};

struct GoSettings {
  int size = 19, level = 5, handicap = 0;
  bool neverResign = false;
  Rules rules = Rules::Japanese;
  RuleSettings japanese{"--simple-ko", 6.5};
  RuleSettings chinese{"--positional-superko", 7.5};

  RuleSettings &current() {
    return rules == Rules::Chinese ? chinese : japanese;
  }
  QString &ko() { return current().ko; }
  double &komi() {
    return handicap ? current().handicapKomi : current().evenKomi;
  }
};

struct GomokuSettings {
  int size = 15;
  Overlines overlines = Overlines::ExactFive;
};

struct Settings {
  GameType game = GameType::Go;
  Stone computer = Stone::White; // Empty for two human players.
  GoSettings go;
  GomokuSettings gomoku;
};
