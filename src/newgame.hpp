#pragma once
#include "settings.hpp"
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QStandardItemModel>

class NewGameDialog : public QDialog {
  Settings options;
  QFormLayout form{this};
  QComboBox gameType, players, goSize, gomokuSize, overlines, rules, ko,
      handicap;
  QDoubleSpinBox komi;
  QLabel explanation;
  QSpinBox level;
  QCheckBox noResign{"GNU Go never resigns"};
  QDialogButtonBox buttons{QDialogButtonBox::Ok | QDialogButtonBox::Cancel};

public:
  NewGameDialog(QWidget *parent, const Settings &initial, bool goAvailable)
      : QDialog(parent), options(initial) {
    setWindowTitle("New game");
    initializeControls(goAvailable);
    buildLayout(goAvailable);
    connectControls();
    updateVisibility();
    updateHelp();
  }

  Settings collectSettings() {
    options.go.size = goSize.currentText().toInt();
    saveRulePreferences();
    options.go.level = level.value();
    options.go.neverResign = noResign.isChecked();
    options.gomoku.size = gomokuSize.currentText().toInt();
    options.gomoku.overlines = overlines.currentData().value<Overlines>();
    options.game = gameType.currentData().value<GameType>();
    options.computer = players.currentData().value<Stone>();
    return options;
  }

private:
  static void select(QComboBox &box, const auto &value) {
    box.setCurrentIndex(box.findData(QVariant::fromValue(value)));
  }

  void initializeControls(bool goAvailable) {
    gameType.addItem("Go", QVariant::fromValue(GameType::Go));
    gameType.addItem("Gomoku", QVariant::fromValue(GameType::Gomoku));
    if (!goAvailable) {
      auto model = qobject_cast<QStandardItemModel *>(gameType.model());
      model->item(0)->setEnabled(false);
      gameType.setItemText(0, "Go (requires GNU Go)");
      options.game = GameType::Gomoku;
    }
    select(gameType, options.game);
    players.addItem("One player, Black", QVariant::fromValue(Stone::White));
    players.addItem("One player, White", QVariant::fromValue(Stone::Black));
    players.addItem("Two players", QVariant::fromValue(Stone::Empty));
    select(players, options.computer);
    goSize.addItems({"9", "13", "19"});
    goSize.setCurrentText(QString::number(options.go.size));
    gomokuSize.addItems({"15", "19"});
    gomokuSize.setCurrentText(QString::number(options.gomoku.size));
    for (const auto &option : variants)
      overlines.addItem(option.name, QVariant::fromValue(option.rule));
    select(overlines, options.gomoku.overlines);
    rules.addItem("Japanese", QVariant::fromValue(Rules::Japanese));
    rules.addItem("Chinese", QVariant::fromValue(Rules::Chinese));
    select(rules, options.go.rules);
    for (const auto &option : koOptions)
      ko.addItem(option.name, option.argument);
    select(ko, options.go.ko());
    handicap.addItem("None", 0);
    for (int count = 2; count <= 9; ++count)
      handicap.addItem(QString::number(count) + " black stones", count);
    select(handicap, options.go.handicap);
    komi.setRange(-99, 99);
    komi.setDecimals(1);
    komi.setSingleStep(.5);
    komi.setValue(options.go.komi());

    explanation.setWordWrap(true);
    explanation.setMargin(4);

    level.setRange(0, 10);
    level.setValue(options.go.level);
    noResign.setChecked(options.go.neverResign);
    buttons.button(QDialogButtonBox::Ok)->setText("Start");
  }

  void buildLayout(bool goAvailable) {
    form.setSizeConstraint(QLayout::SetFixedSize);
    form.addRow("Game", &gameType);
    if (!goAvailable)
      form.addRow(new QLabel("Install GNU Go to enable Go games."));
    form.addRow("Players", &players);
    form.addRow("Board size", &goSize);
    form.addRow("Board size", &gomokuSize);
    form.addRow("Variant", &overlines);
    form.addRow("Rules", &rules);
    form.addRow("Ko", &ko);
    form.addRow("Handicap", &handicap);
    form.addRow("Komi", &komi);
    form.addRow("GNU Go level", &level);
    form.addRow(&noResign);
    form.addRow(&explanation);
    form.addRow(&buttons);
  }

  void connectControls() {
    for (auto box : {&rules, &handicap})
      connect(box, &QComboBox::currentIndexChanged, this,
              &NewGameDialog::changeRules);
    for (auto box : {&gameType, &overlines})
      connect(box, &QComboBox::currentIndexChanged, this,
              &NewGameDialog::updateHelp);
    connect(&ko, &QComboBox::activated, this, &NewGameDialog::updateHelp);
    for (auto box : {&gameType, &players})
      connect(box, &QComboBox::currentIndexChanged, this,
              &NewGameDialog::updateVisibility);
    connect(&buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
  }

  void saveRulePreferences() {
    options.go.komi() = komi.value();
    options.go.ko() = ko.currentData().toString();
  }

  void changeRules() {
    // Save edits under previous rules and handicap, before loading selection.
    saveRulePreferences();
    options.go.rules = rules.currentData().value<Rules>();
    options.go.handicap = handicap.currentData().toInt();
    komi.setValue(options.go.komi());
    select(ko, options.go.ko());
    updateHelp();
  }

  void updateHelp() {
    if (gameType.currentData().value<GameType>() == GameType::Gomoku) {
      const auto &option = variants[overlines.currentIndex()];
      explanation.setText(
          QString("<b>%1</b> — %2").arg(option.name, option.description));
    } else {
      explanation.setText(goExplanation(
          rules.currentText(), koOptions[ko.currentIndex()].description));
    }
  }

  void updateVisibility() {
    bool isGo = gameType.currentData().value<GameType>() == GameType::Go;
    QWidget *goRows[] = {&goSize, &rules, &ko,      &handicap,
                         &komi,   &level, &noResign};
    for (auto row : goRows)
      form.setRowVisible(row, isGo);
    form.setRowVisible(&gomokuSize, !isGo);
    form.setRowVisible(&overlines, !isGo);
    level.setEnabled(players.currentData().value<Stone>() != Stone::Empty);
    noResign.setEnabled(level.isEnabled());
  }

  struct Variant {
    Overlines rule;
    const char *name, *description;
  };
  static constexpr Variant variants[] = {
      {Overlines::Freestyle, "Freestyle",
       "You win with five or more stones in a row."},
      {Overlines::ExactFive, "Standard",
       "You win with exactly five stones in a row. A row of six or more is "
       "allowed but "
       "doesn’t count as a win."},
      {Overlines::Forbidden, "Forbidden overlines",
       "You win with exactly five stones in a row. You can’t place a stone "
       "that would make a "
       "row of six or more."}};

  struct KoOption {
    const char *name, *argument, *description;
  };
  static constexpr KoOption koOptions[] = {
      {"Simple", "--simple-ko",
       "You can’t immediately recapture a stone if it would restore the "
       "previous board."},
      {"Positional superko", "--positional-superko",
       "You can’t play a stone that recreates any earlier board position."},
      {"Situational superko", "--situational-superko",
       "You can’t recreate an earlier board position with the same player to "
       "move."},
      {"Disabled", "--no-ko",
       "Immediate recaptures are allowed. The same position can repeat."},
  };

  QString goExplanation(const QString &rulesName,
                        const QString &koDescription) const {
    QString scoring =
        options.go.rules == Rules::Japanese
            ? "Count empty points you surround and opposing stones you capture."
            : "Count your living stones and the empty points you surround.";
    QString opening = !options.go.handicap
                          ? "Black plays first on an empty board."
                          : QString("Black starts with %1 stones on the board. "
                                    "White plays first.")
                                .arg(options.go.handicap);
    return QString("<b>%1 rules</b> — %2<br>"
                   "<b>Ko</b> — %3<br>"
                   "<b>Handicap</b> — %4<br>"
                   "<b>Komi</b> — Adjusts White’s score. A half point prevents "
                   "a tie.")
        .arg(rulesName, scoring, koDescription, opening);
  }
};
