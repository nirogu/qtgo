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
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QStandardItemModel>
#include <QToolButton>
#include <QVBoxLayout>
#include <functional>

class NewGameDialog : public QDialog {
  Settings options;
  QScrollArea scroll;
  QWidget fields;
  QFormLayout form{&fields};
  QComboBox gameType, players, goSize, gomokuSize, gomokuLevel, overlines,
      rules, ko, handicap;
  QDoubleSpinBox komi;
  QWidget rulesGap, computerGap;
  QToolButton advanced, about;
  QLabel summary, explanation;
  QSpinBox goLevel;
  QCheckBox noResign{"Computer never resigns"};
  QDialogButtonBox buttons{QDialogButtonBox::Ok | QDialogButtonBox::Cancel};

public:
  std::function<bool()> locate;

  NewGameDialog(QWidget *parent, const Settings &initial, bool goAvailable)
      : QDialog(parent), options(initial) {
    setWindowTitle("New game");
    initializeControls(goAvailable);
    buildLayout(goAvailable);
    showSettings(goAvailable);
    connectControls();
  }

  Settings collectSettings() {
    options.go.size = goSize.currentText().toInt();
    options.go.setKomi(komi.value());
    options.go.ko = ko.currentData().toString();
    options.go.level = goLevel.value();
    options.go.neverResign = noResign.isChecked();
    options.gomoku.size = gomokuSize.currentText().toInt();
    options.gomoku.level = gomokuLevel.currentData().value<GomokuLevel>();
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
    }
    players.addItem("Play as Black", QVariant::fromValue(Stone::White));
    players.addItem("Play as White", QVariant::fromValue(Stone::Black));
    players.addItem("Two players", QVariant::fromValue(Stone::Empty));
    goSize.addItems({"9", "13", "19"});
    gomokuSize.addItems({"15", "19"});
    for (const auto &option : variants)
      overlines.addItem(option.name, QVariant::fromValue(option.rule));
    rules.addItem("Japanese", QVariant::fromValue(Rules::Japanese));
    rules.addItem("Chinese", QVariant::fromValue(Rules::Chinese));
    for (const auto &option : koOptions)
      ko.addItem(option.name, option.argument);
    handicap.addItem("None", 0);
    for (int count = 2; count <= 9; ++count)
      handicap.addItem(QString::number(count) + " black stones", count);
    komi.setRange(-99, 99);
    komi.setDecimals(1);
    komi.setSingleStep(.5);

    advanced.setText("Advanced rules");
    about.setText("About these rules");
    for (auto button : {&advanced, &about}) {
      button->setCheckable(true);
      button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
      button->setFocusPolicy(Qt::StrongFocus);
      button->setAutoRaise(true);
    }
    summary.setWordWrap(true);
    explanation.setWordWrap(true);
    explanation.setMargin(4);
    goLevel.setRange(minLevel, maxLevel);
    for (auto level : settingNames::gomokuLevels.keys())
      gomokuLevel.addItem(levelLabel(level), QVariant::fromValue(level));
    buttons.button(QDialogButtonBox::Ok)->setText("Start");
  }

  void showSettings(bool goAvailable) {
    if (!goAvailable)
      options.game = GameType::Gomoku;
    select(gameType, options.game);
    select(players, options.computer);
    goSize.setCurrentText(QString::number(options.go.size));
    gomokuSize.setCurrentText(QString::number(options.gomoku.size));
    select(overlines, options.gomoku.overlines);
    select(rules, options.go.rules);
    select(ko, options.go.ko);
    select(handicap, options.go.handicap);
    komi.setValue(options.go.komi());
    goLevel.setValue(options.go.level);
    select(gomokuLevel, options.gomoku.level);
    noResign.setChecked(options.go.neverResign);
    updateHelp();
    updateVisibility();
  }

  void buildLayout(bool goAvailable) {
    auto layout = new QVBoxLayout(this);
    scroll.setFrameShape(QFrame::NoFrame);
    scroll.setFocusPolicy(Qt::NoFocus);
    scroll.setWidgetResizable(true);
    scroll.setWidget(&fields);
    layout->addWidget(&scroll);
    layout->addWidget(&buttons);
    form.setContentsMargins(0, 0, 0, 0);
    form.setSizeConstraint(QLayout::SetMinAndMaxSize);
    form.addRow("Game", &gameType);
    if (!goAvailable) {
      auto hint = new QLabel("Go requires GNU Go.");
      hint->setWordWrap(true);
      auto button = new QPushButton("Locate GNU Go...");
      form.addRow(hint);
      form.addRow(button);
      connect(button, &QPushButton::clicked, this, [this, hint, button] {
        if (!locate || !locate())
          return;
        form.setRowVisible(hint, false);
        form.setRowVisible(button, false);
        auto model = qobject_cast<QStandardItemModel *>(gameType.model());
        model->item(0)->setEnabled(true);
        gameType.setItemText(0, "Go");
        select(gameType, GameType::Go);
        gameType.setFocus();
      });
    }
    form.addRow("Players", &players);
    form.addRow("Board size", &goSize);
    form.addRow("Board size", &gomokuSize);
    form.addRow("Computer level", &gomokuLevel);
    form.addRow("Variant", &overlines);
    for (auto gap : {&rulesGap, &computerGap})
      gap->setFixedHeight(0);
    form.addRow(&rulesGap);
    form.addRow("Ruleset", &rules);
    form.addRow("Handicap", &handicap);
    form.addRow(&advanced);
    form.addRow(&summary);
    form.addRow("Ko", &ko);
    form.addRow("Komi", &komi);
    form.addRow(&about);
    form.addRow(&explanation);
    form.addRow(&computerGap);
    form.addRow("Computer level", &goLevel);
    form.addRow(&noResign);

    QWidget *previous = &noResign;
    auto row = buttons.layout();
    for (int i = 0; i < row->count(); ++i) {
      if (auto button = row->itemAt(i)->widget()) {
        setTabOrder(previous, button);
        previous = button;
      }
    }
  }

  void connectControls() {
    // Selecting the current rules again also restores the preset.
    connect(&rules, &QComboBox::activated, this, &NewGameDialog::selectRules);
    connect(&handicap, &QComboBox::currentIndexChanged, this,
            &NewGameDialog::changeHandicap);
    for (auto box : {&gameType, &overlines})
      connect(box, &QComboBox::currentIndexChanged, this,
              &NewGameDialog::updateHelp);
    connect(&ko, &QComboBox::activated, this, &NewGameDialog::updateHelp);
    connect(&komi, &QDoubleSpinBox::valueChanged, this,
            &NewGameDialog::updateSummary);
    for (auto button : {&advanced, &about})
      connect(button, &QToolButton::toggled, this,
              &NewGameDialog::updateVisibility);
    for (auto box : {&gameType, &players})
      connect(box, &QComboBox::currentIndexChanged, this,
              &NewGameDialog::updateVisibility);
    connect(&buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
  }

  void selectRules() {
    // The remaining controls are read when the dialog is accepted.
    options.go = GoSettings{.handicap = options.go.handicap,
                            .rules = rules.currentData().value<Rules>()};
    select(ko, options.go.ko);
    komi.setValue(options.go.komi());
    updateHelp();
  }

  void changeHandicap() {
    options.go.setKomi(komi.value());
    options.go.handicap = handicap.currentData().toInt();
    komi.setValue(options.go.komi());
    updateHelp();
  }

  void updateSummary() {
    summary.setText(
        QString("Ko: %1  -  Komi: %2").arg(ko.currentText(), komi.text()));
    advanced.setAccessibleDescription(summary.text());
  }

  void updateHelp() {
    updateSummary();
    if (gameType.currentData().value<GameType>() == GameType::Gomoku) {
      const auto &option = variants[overlines.currentIndex()];
      explanation.setText(option.description);
    } else {
      explanation.setText(goExplanation());
    }
    if (isVisible())
      fitToScreen();
  }

  void updateVisibility() {
    bool isGo = gameType.currentData().value<GameType>() == GameType::Go;
    QWidget *goRows[] = {&goSize,   &rulesGap, &rules,
                         &handicap, &advanced, &about};
    for (auto row : goRows)
      form.setRowVisible(row, isGo);
    for (auto button : {&advanced, &about})
      button->setArrowType(button->isChecked() ? Qt::DownArrow
                                               : Qt::RightArrow);
    form.setRowVisible(&explanation, !isGo || about.isChecked());
    const bool computer = players.currentData().value<Stone>() != Stone::Empty;
    form.setRowVisible(&gomokuSize, !isGo);
    form.setRowVisible(&gomokuLevel, computer && !isGo);
    form.setRowVisible(&overlines, !isGo);
    form.setRowVisible(&computerGap, computer && isGo);
    form.setRowVisible(&goLevel, computer && isGo);
    form.setRowVisible(&noResign, computer && isGo);
    fitToScreen();
  }

  void fitToScreen() {
    const auto available = screen()->availableGeometry();
    const auto margins = layout()->contentsMargins();
    // Reserve the expanded Go form's width, including any scrollbar.
    const bool isGo = gameType.currentData().value<GameType>() == GameType::Go;
    form.setRowVisible(&summary, false);
    form.setRowVisible(&ko, isGo);
    form.setRowVisible(&komi, isGo);
    const int width = qMax(form.sizeHint().width(), buttons.sizeHint().width());
    auto formHeight = [&] {
      return form.hasHeightForWidth() ? form.heightForWidth(width)
                                      : form.sizeHint().height();
    };
    const int extra = margins.top() + margins.bottom() +
                      buttons.sizeHint().height() + layout()->spacing();
    // Reserve room for the window frame. Only the options can scroll.
    const int limit =
        qMax(1, available.height() - extra - 2 * fontMetrics().height());
    const int bar = formHeight() > limit
                        ? scroll.verticalScrollBar()->sizeHint().width()
                        : 0;
    if (isGo && !advanced.isChecked()) {
      form.setRowVisible(&ko, false);
      form.setRowVisible(&komi, false);
      form.setRowVisible(&summary, true);
    }
    const int height = formHeight();
    fields.setMinimumHeight(height);
    resize(width + bar + margins.left() + margins.right(),
           qMin(height, limit) + extra);
    if (isVisible() && frameGeometry().bottom() > available.bottom())
      move(x(), qMax(available.top(),
                     available.bottom() - frameGeometry().height() + 1));
  }

  struct Variant {
    Overlines rule;
    const char *name, *description;
  };
  static constexpr Variant variants[] = {
      {Overlines::Freestyle, "Freestyle",
       "Win with five or more stones in a row."},
      {Overlines::ExactFive, "Standard",
       "Win with exactly five in a row. Longer lines are legal but don't win."},
      {Overlines::Forbidden, "Forbidden overlines",
       "Win with exactly five in a row. Longer lines are forbidden."}};

  struct KoOption {
    const char *name, *argument, *description;
  };
  static constexpr KoOption koOptions[] = {
      {"Simple", "--simple-ko",
       "You can't immediately recapture a stone if it would restore the "
       "previous board."},
      {"Positional superko", "--positional-superko",
       "You can't play a stone that recreates any earlier board position."},
      {"Situational superko", "--situational-superko",
       "You can't recreate an earlier board position with the same player to "
       "move."},
      {"Disabled", "--no-ko",
       "Immediate recaptures are allowed. The same position can repeat."},
  };

  QString goExplanation() const {
    QString scoring =
        options.go.rules == Rules::Japanese
            ? "Count empty points you surround and opposing stones you capture."
            : "Count your living stones and the empty points you surround.";
    QString opening = !options.go.handicap
                          ? "Black plays first on an empty board."
                          : QString("Black starts with %1 stones on the board. "
                                    "White plays first.")
                                .arg(options.go.handicap);
    return QString("<b>%1 rules</b> - %2<br>"
                   "<b>Ko</b> - %3<br>"
                   "<b>Handicap</b> - %4<br>"
                   "<b>Komi</b> - Adjusts White's score. A half point prevents "
                   "a tie.")
        .arg(rules.currentText(), scoring,
             koOptions[ko.currentIndex()].description, opening);
  }
};
