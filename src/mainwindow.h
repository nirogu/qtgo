#pragma once
#include "board.h"
#include "go.h"
#include "gomoku_game.h"
#include "newgame.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

class MainWindow : public QWidget {
  Board board;
  QLabel status;
  QPushButton pass{"Pass"}, resign{"Resign"}, undo{"Undo"}, setup{"New game…"};
  Settings settings;
  Go go;
  GomokuGame gomoku;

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
    NewGameDialog dialog(this, settings);
    if (dialog.exec() == QDialog::Accepted) {
      settings = dialog.collectSettings();
      startGame();
    }
  }

  void resignGame() {
    if (QMessageBox::question(this, "QtGo", "Resign the game?") !=
        QMessageBox::Yes)
      return;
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

public:
  MainWindow() {
    resize(680, 730);
    board.setMinimumSize(320, 320);
    board.setFocusPolicy(Qt::StrongFocus);
    auto layout = new QVBoxLayout(this);
    auto bar = new QHBoxLayout;
    layout->addWidget(&board, 1);
    layout->addLayout(bar);
    bar->addWidget(&status, 1);
    for (auto b : {&pass, &resign, &undo, &setup})
      bar->addWidget(b);
    undo.setShortcut(QKeySequence::Undo);
    setup.setShortcut(QKeySequence::New);
    board.play = [this](QPoint p) {
      if (settings.game == GameType::Go)
        go.play(p);
      else
        gomoku.play(p);
    };
    connect(&setup, &QPushButton::clicked, this, &MainWindow::newGame);
    connect(&pass, &QPushButton::clicked, &go, &Go::pass);
    connect(&resign, &QPushButton::clicked, this, &MainWindow::resignGame);
    connect(&undo, &QPushButton::clicked, this, &MainWindow::undoMove);
    gomoku.status = [this](QString message) {
      status.setText(message);
      undo.setEnabled(gomoku.canUndo());
      resign.setEnabled(gomoku.canResign());
    };
    go.status = [this](QString message, Go::Phase phase) {
      bool ready = phase == Go::Phase::Ready;
      status.setText(message);
      undo.setEnabled(go.canUndo());
      pass.setEnabled(ready);
      resign.setEnabled(ready);
    };
    go.positionChanged = gomoku.positionChanged = [this](Position position) {
      board.setPosition(std::move(position));
    };
    startGame();
  }
};
