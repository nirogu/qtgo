#pragma once
#include "settings.hpp"
#include <QMap>
#include <QSettings>
#include <cmath>

namespace preferences {

// Keep stored names independent of the dialog labels and enum ordering.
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

inline bool readBool(const QSettings &store, const QString &key) {
  const auto value = store.value(key).toString();
  return value == "true" || value == "1";
}

inline Settings load(const QSettings &store) {
  Settings settings;
  settings.game = games.key(store.value("game").toString(), settings.game);
  settings.computer =
      computers.key(store.value("computer").toString(), settings.computer);

  auto &go = settings.go;
  const int size = store.value("Go/size").toString().toInt();
  if (size == 9 || size == 13 || size == 19)
    go.size = size;
  bool valid;
  const int level = store.value("Go/level").toString().toInt(&valid);
  if (valid && level >= 0 && level <= 10)
    go.level = level;
  const int handicap = store.value("Go/handicap").toString().toInt();
  if (handicap >= 2 && handicap <= 9)
    go.handicap = handicap;
  go.neverResign = readBool(store, "Go/neverResign");
  go.rules = rules.key(store.value("Go/rules").toString(), go.rules);
  // Apply just the last setup, after selecting its rules and handicap.
  go.ko() = koNames.key(store.value("Go/ko").toString(), go.ko());
  const double komi = store.value("Go/komi").toString().toDouble(&valid);
  if (valid && komi >= -99 && komi <= 99 && std::round(komi * 10) == komi * 10)
    go.komi() = komi;

  auto &gomoku = settings.gomoku;
  const int gomokuSize = store.value("Gomoku/size").toString().toInt();
  if (gomokuSize == 15 || gomokuSize == 19)
    gomoku.size = gomokuSize;
  gomoku.overlines = variants.key(store.value("Gomoku/overlines").toString(),
                                  gomoku.overlines);
  return settings;
}

inline void save(QSettings &store, Settings settings) {
  store.setValue("game", games.value(settings.game));
  store.setValue("computer", computers.value(settings.computer));
  auto &go = settings.go;
  store.setValue("Go/size", go.size);
  store.setValue("Go/level", go.level);
  store.setValue("Go/handicap", go.handicap);
  store.setValue("Go/neverResign", go.neverResign);
  store.setValue("Go/rules", rules.value(go.rules));
  store.setValue("Go/ko", koNames.value(go.ko()));
  store.setValue("Go/komi", go.komi());
  store.setValue("Gomoku/size", settings.gomoku.size);
  store.setValue("Gomoku/overlines", variants.value(settings.gomoku.overlines));
}

} // namespace preferences
