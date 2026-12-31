#pragma once
#include "game_types.hpp"
#include <QMap>
#include <QString>
#include <cmath>
#include <optional>

enum class GameType { Go, Gomoku };
enum class Overlines { Freestyle, ExactFive, Forbidden };
enum class GomokuLevel { Beginner, Easy, Normal, Hard, Expert };
enum class Rules { Japanese, Chinese };
enum class BoardTheme { Honey, Maple, Walnut, Slate };
enum class StoneStyle { Shaded, Flat };

struct BoardAppearance {
  BoardTheme theme = BoardTheme::Honey;
  StoneStyle stones = StoneStyle::Shaded;
};

namespace settingNames {
// Keep stored names independent of the dialog labels and enum ordering.
inline const QMap<BoardTheme, QString> boardThemes{
    {BoardTheme::Honey, "honey"},
    {BoardTheme::Maple, "maple"},
    {BoardTheme::Walnut, "walnut"},
    {BoardTheme::Slate, "slate"}};
inline const QMap<StoneStyle, QString> stoneStyles{
    {StoneStyle::Shaded, "shaded"}, {StoneStyle::Flat, "flat"}};
inline const QMap<GameType, QString> games{{GameType::Go, "go"},
                                           {GameType::Gomoku, "gomoku"}};
inline const QMap<Stone, QString> computers{
    {Stone::Black, "black"}, {Stone::White, "white"}, {Stone::Empty, "none"}};
inline const QMap<Rules, QString> rules{{Rules::Japanese, "japanese"},
                                        {Rules::Chinese, "chinese"}};
inline const QMap<QString, QString> koNames{
    {"--simple-ko", "simple"},
    {"--positional-superko", "positional"},
    {"--situational-superko", "situational"},
    {"--no-ko", "disabled"}};
inline const QMap<Overlines, QString> variants{
    {Overlines::Freestyle, "freestyle"},
    {Overlines::ExactFive, "standard"},
    {Overlines::Forbidden, "forbidden"}};

inline const QMap<GomokuLevel, QString> gomokuLevels{
    {GomokuLevel::Beginner, "beginner"},
    {GomokuLevel::Easy, "easy"},
    {GomokuLevel::Normal, "normal"},
    {GomokuLevel::Hard, "hard"},
    {GomokuLevel::Expert, "expert"}};
} // namespace settingNames

inline QString levelLabel(GomokuLevel level) {
  auto name = settingNames::gomokuLevels.value(level);
  return name.left(1).toUpper() + name.mid(1);
}

inline std::optional<GomokuLevel> gomokuLevelFromName(const QString &name) {
  for (auto [level, key] : settingNames::gomokuLevels.asKeyValueRange())
    if (key == name)
      return level;
  // Accept numeric levels saved by the earlier 0-10 selector.
  bool ok;
  const int number = name.toInt(&ok);
  if (!ok || number < 0 || number > 10)
    return std::nullopt;
  if (number <= 2)
    return GomokuLevel::Beginner;
  if (number <= 4)
    return GomokuLevel::Easy;
  if (number <= 6)
    return GomokuLevel::Normal;
  return number <= 8 ? GomokuLevel::Hard : GomokuLevel::Expert;
}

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

inline constexpr int minLevel = 0, maxLevel = 10;
inline bool validLevel(int level) {
  return level >= minLevel && level <= maxLevel;
}

struct GoSettings {
  int size = 19, level = 5, handicap = 0;
  bool neverResign = false;
  Rules rules = Rules::Japanese;
  QString ko =
      rules == Rules::Japanese ? "--simple-ko" : "--positional-superko";
  double evenKomi = rules == Rules::Japanese ? 6.5 : 7.5;
  double handicapKomi = 0.5;

  double komi() const { return handicap ? handicapKomi : evenKomi; }
  void setKomi(double value) { (handicap ? handicapKomi : evenKomi) = value; }
};

struct GomokuSettings {
  int size = 15;
  Overlines overlines = Overlines::ExactFive;
  GomokuLevel level = GomokuLevel::Normal;
};

struct Settings {
  GameType game = GameType::Go;
  Stone computer = Stone::White; // Empty for two human players.
  GoSettings go;
  GomokuSettings gomoku;

  int boardSize() const { return game == GameType::Go ? go.size : gomoku.size; }
};
