#pragma once
#include "board.hpp"
#include "go.hpp"
#include "gomoku_game.hpp"
#include "history_dialog.hpp"
#include "newgame.hpp"
#include "preferences.hpp"
#include "shortcuts.hpp"
#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>

class MainWindow : public QWidget {
  Board board;
  QLabel status, rules;
  QLabel legend{"Squares mark territory. x marks a dead stone."};
  QBoxLayout *footer = new QHBoxLayout;
  QBoxLayout *controls = new QHBoxLayout;
  QHBoxLayout *toggles = new QHBoxLayout;
  QHBoxLayout *actions = new QHBoxLayout;
  QCheckBox coordinates{"Coordinates"};
  QCheckBox scoreMarks{"Score marks"};
  bool reviewing = false;
  QPushButton pass{"Pass"}, resign{"Resign"}, undo{"Undo"}, restart{"Restart"},
      setup{"New game…"};
  QPushButton history{"History…"};
  HistoryDialog *historyDialog = nullptr;
  QSettings &store;
  QByteArray geometryAtReset;
  Settings settings;
  Go go;
  GomokuGame gomoku;

  static bool hasGnuGo() {
    return !QStandardPaths::findExecutable("gnugo").isEmpty();
  }

  void setReview(bool scored) {
    if (reviewing == scored)
      return;
    reviewing = scored;
    const bool annotated = scored && !go.scoreMarks().empty();
    if (scored) {
      pass.hide();
      resign.hide();
      rules.setText(QString("%1 rules  ·  %2 komi")
                        .arg(settings.go.rules == Rules::Japanese ? "Japanese"
                                                                  : "Chinese")
                        .arg(settings.go.komi()));
    }
    rules.setVisible(scored);
    legend.setVisible(annotated);
    scoreMarks.setVisible(annotated);
    scoreMarks.setChecked(annotated);
    undo.setText(scored ? "Undo and resume" : "Undo");
    if (!scored) {
      pass.setVisible(settings.game == GameType::Go);
      resign.show();
    }
    auto font = status.font();
    font.setBold(scored);
    status.setFont(font);
    layoutFooter();
  }

  void startGame() {
    bool isGo = settings.game == GameType::Go;
    setReview(false);
    setWindowTitle(isGo ? "QtGo — Go" : "QtGo — Gomoku");
    // Make room before showing Pass, which can immediately widen the window.
    if (isGo && pass.isHidden())
      layoutFooter(pass.sizeHint().width() + actions->spacing());
    pass.setVisible(isGo);
    layoutFooter();
    board.reset(isGo ? settings.go.size : settings.gomoku.size);
    board.setFocus();
    if (isGo) {
      gomoku.stop();
      go.start(settings.go, settings.computer);
    } else {
      go.stop();
      gomoku.start(settings.gomoku, settings.computer);
    }
  }

  void showHistory() {
    const auto &game =
        settings.game == GameType::Go ? go.history() : gomoku.history();
    HistoryDialog dialog(this, game, settings);
    historyDialog = &dialog;
    dialog.exec();
    historyDialog = nullptr;
    board.setFocus();
  }

  void newGame() {
    NewGameDialog dialog(this, settings, hasGnuGo());
    if (dialog.exec() == QDialog::Accepted) {
      settings = dialog.collectSettings();
      if (dialog.restoreRequested()) {
        store.clear();
        coordinates.setChecked(false);
        geometryAtReset = saveGeometry();
      }
      preferences::save(store, settings);
      startGame();
    }
  }

  void restartGame() {
    const bool isGo = settings.game == GameType::Go;
    if (isGo && !hasGnuGo()) {
      QMessageBox::warning(this, "QtGo", "GNU Go is required to restart Go.");
      board.setFocus();
      return;
    }
    if ((isGo ? go.inProgress() : gomoku.inProgress()) &&
        QMessageBox::question(this, "QtGo",
                              "Restart and discard the current game?",
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
      board.setFocus();
      return;
    }
    startGame();
  }

  void resignGame() {
    if (QMessageBox::question(this, "QtGo", "Resign the game?") !=
        QMessageBox::Yes) {
      board.setFocus();
      return;
    }
    if (settings.game == GameType::Go)
      go.resign();
    else
      gomoku.resign();
  }

  void undoMove() {
    if (settings.game == GameType::Go)
      go.undo();
    else
      gomoku.undo();
    board.setFocus();
  }

  void closeEvent(QCloseEvent *event) override {
    // Keep geometry cleared unless the user changed it after resetting.
    const auto geometry = saveGeometry();
    if (geometry != geometryAtReset)
      store.setValue("geometry", geometry);
    QWidget::closeEvent(event);
  }

  void resizeEvent(QResizeEvent *event) override {
    QWidget::resizeEvent(event);
    layoutFooter();
  }

  void layoutFooter(int extraWidth = 0) {
    const int available = width() - layout()->contentsMargins().left() -
                          layout()->contentsMargins().right();
    const int rowWidth = toggles->sizeHint().width() + controls->spacing() +
                         actions->sizeHint().width() + extraWidth;
    controls->setDirection(available < rowWidth ? QBoxLayout::TopToBottom
                                                : QBoxLayout::LeftToRight);
    const int needed =
        rowWidth + footer->spacing() +
        status.fontMetrics().horizontalAdvance("White wins by 12.5 points");
    footer->setDirection(reviewing || available < needed
                             ? QBoxLayout::TopToBottom
                             : QBoxLayout::LeftToRight);
  }

public:
  explicit MainWindow(QSettings &preferencesStore)
      : store(preferencesStore), settings(preferences::load(store)) {
    board.setMinimumSize(320, 320);
    board.setFocusPolicy(Qt::StrongFocus);
    auto layout = new QVBoxLayout(this);
    layout->addWidget(&board, 1);
    layout->addLayout(footer);
    status.setWordWrap(true);
    auto details = new QVBoxLayout;
    auto result = new QHBoxLayout;
    result->addWidget(&status, 1);
    result->addWidget(&rules);
    details->addLayout(result);
    details->addWidget(&legend);
    rules.hide();
    legend.setWordWrap(true);
    legend.hide();
    footer->addLayout(details);
    footer->addLayout(controls);
    controls->addLayout(toggles);
    controls->addLayout(actions);
    toggles->addWidget(&coordinates);
    toggles->addWidget(&scoreMarks);
    toggles->addWidget(&history);
    bindShortcut(history, Qt::CTRL | Qt::Key_H, "Review and export moves");
    connect(&history, &QPushButton::clicked, this, &MainWindow::showHistory);
    scoreMarks.hide();
    scoreMarks.setAccessibleDescription(
        "Show territory squares and crosses on dead stones.");
    bindShortcut(scoreMarks, Qt::Key_S, "Show score marks");
    connect(&scoreMarks, &QCheckBox::toggled, this, [this](bool checked) {
      board.setScoreMarks(checked ? go.scoreMarks() : ScoreMarks{});
    });
    bindShortcut(coordinates, Qt::Key_C, "Show board coordinates");
    connect(&coordinates, &QCheckBox::toggled, &board,
            &Board::setCoordinatesVisible);
    coordinates.setChecked(preferences::readBool(store, "coordinates"));
    connect(&coordinates, &QCheckBox::clicked, this,
            [this](bool checked) { store.setValue("coordinates", checked); });
    for (auto b : {&pass, &resign, &undo, &restart, &setup})
      actions->addWidget(b);
    bindShortcut(pass, Qt::Key_P, "Pass");
    bindShortcut(resign, Qt::CTRL | Qt::Key_R, "Resign");
    bindShortcut(undo, QKeySequence::Undo, "Undo");
    bindShortcut(restart, Qt::CTRL | Qt::SHIFT | Qt::Key_N,
                 "Restart with the same settings");
    bindShortcut(setup, QKeySequence::New, "New game");
    board.play = [this](QPoint p) {
      if (settings.game == GameType::Go)
        go.play(p);
      else
        gomoku.play(p);
    };
    connect(&setup, &QPushButton::clicked, this, &MainWindow::newGame);
    connect(&restart, &QPushButton::clicked, this, &MainWindow::restartGame);
    connect(&pass, &QPushButton::clicked, this, [this] {
      board.setFocus();
      go.pass();
    });
    connect(&resign, &QPushButton::clicked, this, &MainWindow::resignGame);
    connect(&undo, &QPushButton::clicked, this, &MainWindow::undoMove);
    gomoku.status = [this](QString message) {
      status.setText(message);
      history.setEnabled(true);
      if (historyDialog)
        historyDialog->refresh();
      undo.setEnabled(gomoku.canUndo());
      bool ready = gomoku.canResign();
      resign.setEnabled(ready);
      board.setPreviewColor(ready ? gomoku.turn() : Stone::Empty);
    };
    go.status = [this](QString message, Go::Phase phase) {
      bool ready = phase == Go::Phase::Ready;
      setReview(phase == Go::Phase::Scored);
      status.setText(message);
      history.setEnabled(phase != Go::Phase::Busy);
      if (historyDialog)
        historyDialog->refresh();
      undo.setEnabled(go.canUndo());
      pass.setEnabled(ready);
      resign.setEnabled(ready);
      board.setPreviewColor(ready ? go.turn() : Stone::Empty);
    };
    go.positionChanged = gomoku.positionChanged = [this](Position position) {
      board.setPosition(std::move(position));
    };
    if (!hasGnuGo())
      settings.game = GameType::Gomoku;
    if (!restoreGeometry(store.value("geometry").toByteArray()))
      resize(680, 730);
    startGame();
  }
};
