#pragma once
#include "game_types.hpp"
#include <QString>

enum class GameType { Go, Gomoku };
enum class Overlines { Freestyle, ExactFive, Forbidden };
enum class Rules { Japanese, Chinese };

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
