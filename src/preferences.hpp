#pragma once
#include "settings.hpp"
#include <QSettings>

namespace preferences {

inline bool readBool(const QSettings &store, const QString &key) {
  const auto value = store.value(key).toString();
  return value == "true" || value == "1";
}

inline Settings load(const QSettings &store) {
  Settings settings;
  settings.game =
      settingNames::games.key(store.value("game").toString(), settings.game);
  settings.computer = settingNames::computers.key(
      store.value("computer").toString(), settings.computer);

  auto &go = settings.go;
  go = GoSettings{.rules = settingNames::rules.key(
                      store.value("Go/rules").toString(), go.rules)};
  const int size = store.value("Go/size").toString().toInt();
  if (validGoSize(size))
    go.size = size;
  bool valid;
  const int level = store.value("Go/level").toString().toInt(&valid);
  if (valid && validLevel(level))
    go.level = level;
  const int handicap = store.value("Go/handicap").toString().toInt();
  if (validHandicap(handicap))
    go.handicap = handicap;
  go.neverResign = readBool(store, "Go/neverResign");
  // Apply just the last setup, after selecting its rules and handicap.
  go.ko = settingNames::koNames.key(store.value("Go/ko").toString(), go.ko);
  const double komi = store.value("Go/komi").toString().toDouble(&valid);
  if (valid && validKomi(komi))
    go.setKomi(komi);

  auto &gomoku = settings.gomoku;
  gomoku.level = gomokuLevelFromName(store.value("Gomoku/level").toString())
                     .value_or(gomoku.level);
  const int gomokuSize = store.value("Gomoku/size").toString().toInt();
  if (validGomokuSize(gomokuSize))
    gomoku.size = gomokuSize;
  gomoku.overlines = settingNames::variants.key(
      store.value("Gomoku/overlines").toString(), gomoku.overlines);
  return settings;
}

inline void save(QSettings &store, const Settings &settings) {
  store.setValue("game", settingNames::games.value(settings.game));
  store.setValue("computer", settingNames::computers.value(settings.computer));
  auto &go = settings.go;
  store.setValue("Go/size", go.size);
  store.setValue("Go/level", go.level);
  store.setValue("Go/handicap", go.handicap);
  store.setValue("Go/neverResign", go.neverResign);
  store.setValue("Go/rules", settingNames::rules.value(go.rules));
  store.setValue("Go/ko", settingNames::koNames.value(go.ko));
  store.setValue("Go/komi", go.komi());
  store.setValue("Gomoku/level",
                 settingNames::gomokuLevels.value(settings.gomoku.level));
  store.setValue("Gomoku/size", settings.gomoku.size);
  store.setValue("Gomoku/overlines",
                 settingNames::variants.value(settings.gomoku.overlines));
}

} // namespace preferences
