#pragma once
#include "board.h"
#include "go.h"
#include "gomoku_game.h"
#include "newgame.h"
#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QStandardPaths>
#include <QVBoxLayout>

class MainWindow : public QWidget {
  Board board;
  QLabel status;
  QBoxLayout *footer = new QHBoxLayout;
  QHBoxLayout *controls = new QHBoxLayout;
  QCheckBox coordinates{"Coordinates"};
  QPushButton pass{"Pass"}, resign{"Resign"}, undo{"Undo"}, setup{"New game…"};
  Settings settings;
  Go go;
  GomokuGame gomoku;

  static bool hasGnuGo() {
    return !QStandardPaths::findExecutable("gnugo").isEmpty();
  }

  static void bindShortcut(QAbstractButton &button, QKeySequence key,
                           const QString &description) {
    auto shortcut =
        new QShortcut(key, &button, &button, &QAbstractButton::click);
    shortcut->setAutoRepeat(false);
    button.setToolTip(description + " (" +
                      key.toString(QKeySequence::NativeText) + ")");
  }

  void startGame() {
    bool isGo = settings.game == GameType::Go;
    setWindowTitle(isGo ? "QtGo — Go" : "QtGo — Gomoku");
    pass.setVisible(isGo);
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

  void newGame() {
    NewGameDialog dialog(this, settings, hasGnuGo());
    if (dialog.exec() == QDialog::Accepted) {
      settings = dialog.collectSettings();
      startGame();
    }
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

  void resizeEvent(QResizeEvent *event) override {
    QWidget::resizeEvent(event);
    const int available = width() - layout()->contentsMargins().left() -
                          layout()->contentsMargins().right();
    const int needed =
        controls->sizeHint().width() + footer->spacing() +
        status.fontMetrics().horizontalAdvance("White wins by 12.5 points");
    footer->setDirection(available < needed ? QBoxLayout::TopToBottom
                                            : QBoxLayout::LeftToRight);
  }

public:
  MainWindow() {
    resize(680, 730);
    board.setMinimumSize(320, 320);
    board.setFocusPolicy(Qt::StrongFocus);
    auto layout = new QVBoxLayout(this);
    layout->addWidget(&board, 1);
    layout->addLayout(footer);
    status.setWordWrap(true);
    footer->addWidget(&status);
    footer->addLayout(controls);
    controls->addWidget(&coordinates);
    bindShortcut(coordinates, Qt::Key_C, "Show board coordinates");
    connect(&coordinates, &QCheckBox::toggled, &board,
            &Board::setCoordinatesVisible);
    for (auto b : {&pass, &resign, &undo, &setup})
      controls->addWidget(b);
    bindShortcut(pass, Qt::Key_P, "Pass");
    bindShortcut(resign, Qt::CTRL | Qt::Key_R, "Resign");
    bindShortcut(undo, QKeySequence::Undo, "Undo");
    bindShortcut(setup, QKeySequence::New, "New game");
    board.play = [this](QPoint p) {
      if (settings.game == GameType::Go)
        go.play(p);
      else
        gomoku.play(p);
    };
    connect(&setup, &QPushButton::clicked, this, &MainWindow::newGame);
    connect(&pass, &QPushButton::clicked, this, [this] {
      board.setFocus();
      go.pass();
    });
    connect(&resign, &QPushButton::clicked, this, &MainWindow::resignGame);
    connect(&undo, &QPushButton::clicked, this, &MainWindow::undoMove);
    gomoku.status = [this](QString message) {
      status.setText(message);
      undo.setEnabled(gomoku.canUndo());
      bool ready = gomoku.canResign();
      resign.setEnabled(ready);
      board.setPreviewColor(ready ? gomoku.turn() : Stone::Empty);
    };
    go.status = [this](QString message, Go::Phase phase) {
      bool ready = phase == Go::Phase::Ready;
      status.setText(message);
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
    startGame();
  }
};
