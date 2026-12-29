#pragma once
#include "board.hpp"
#include "go.hpp"
#include "gomoku_game.hpp"
#include "history_dialog.hpp"
#include "newgame.hpp"
#include "preferences.hpp"
#include "sgf_dialog.hpp"
#include "shortcuts.hpp"
#include <QCheckBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QProgressDialog>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <memory>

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
  QPushButton history{"History…"}, save{"Save…"}, load{"Load…"};
  HistoryDialog *historyDialog = nullptr;
  QSettings &store;
  QByteArray geometryAtReset;
  Settings settings;
  std::unique_ptr<Go> go = std::make_unique<Go>();
  GomokuGame gomoku;

  static bool hasGnuGo() {
    return !QStandardPaths::findExecutable("gnugo").isEmpty();
  }

  void setReview(bool scored) {
    if (reviewing == scored)
      return;
    reviewing = scored;
    const bool annotated = scored && !go->scoreMarks().empty();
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

  void prepareBoard() {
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
  }

  void startGame() {
    prepareBoard();
    if (settings.game == GameType::Go) {
      gomoku.stop();
      go->start(settings.go, settings.computer);
    } else {
      go->stop();
      gomoku.start(settings.gomoku, settings.computer);
    }
  }

  const GameHistory &currentHistory() const {
    return settings.game == GameType::Go ? go->history() : gomoku.history();
  }

  int reviewHistory() {
    HistoryDialog dialog(this, currentHistory(), settings);
    QShortcut saveShortcut(QKeySequence::Save, &dialog, &save,
                           &QAbstractButton::click);
    saveShortcut.setAutoRepeat(false);
    historyDialog = &dialog;
    const auto result = dialog.exec();
    historyDialog = nullptr;
    return result == QDialog::Accepted ? dialog.selectedMove() : -1;
  }

  void showHistory() {
    const int move = reviewHistory();
    if (move >= 0)
      restoreGame(settings, currentHistory().replayThrough(move),
                  "Resume from here");
    board.setFocus();
  }

  void connectGo() {
    go->status = [this](QString message, Go::Phase phase) {
      bool ready = phase == Go::Phase::Ready;
      setReview(phase == Go::Phase::Scored);
      status.setText(message);
      history.setEnabled(phase != Go::Phase::Busy);
      save.setEnabled(phase != Go::Phase::Busy &&
                      (phase != Go::Phase::Finished ||
                       !go->history().result.code.isEmpty()));
      if (historyDialog)
        historyDialog->refresh();
      undo.setEnabled(go->canUndo());
      pass.setEnabled(ready);
      resign.setEnabled(ready);
      board.setPreviewColor(ready ? go->turn() : Stone::Empty);
    };
    go->positionChanged = [this](Position position) {
      board.setPosition(std::move(position));
    };
  }

  void showSkipped(const QStringList &items) {
    if (!items.empty())
      QMessageBox::information(
          this, "Load game",
          "Game loaded. QtGo skipped " + items.join(", ") +
              ". Save to a new file to keep the original intact.");
  }

  void loadGame() {
    const auto path =
        QFileDialog::getOpenFileName(this, "Load game", {}, sgfFilter);
    if (path.isEmpty())
      return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
      QMessageBox::warning(this, "Load game",
                           "Could not open the game.\n" + file.errorString());
      return;
    }
    auto saved = SgfReader::read(file.read(SavedGame::maxBytes + 1));
    if (!saved.error.isEmpty() || file.error() != QFile::NoError) {
      QMessageBox::warning(this, "Load game",
                           saved.error.isEmpty() ? file.errorString()
                                                 : saved.error);
      return;
    }
    const bool isGo = saved.settings.game == GameType::Go;
    if (isGo && !hasGnuGo()) {
      QMessageBox::warning(this, "Load game",
                           "GNU Go is required to load Go games.");
      return;
    }
    if (!confirmLoad() ||
        !restoreGame(saved.settings, saved.replay, "Load game"))
      return;
    if (!isGo && !saved.replay.result.code.isEmpty() &&
        saved.replay.result.code != gomoku.history().result.code)
      saved.skipped.append("a result that disagrees with the board");
    showSkipped(saved.skipped);
  }

  bool confirmLoad() {
    const bool playing =
        settings.game == GameType::Go ? go->inProgress() : gomoku.inProgress();
    const auto &game = currentHistory();
    if (!playing && game.positions.size() == 1 && game.result.code.isEmpty())
      return true;
    const auto message =
        playing ? "Replace the current game? Unsaved moves will be lost."
                : "Replace this game and its move history?";
    return QMessageBox::question(this, "Load game", message,
                                 QMessageBox::Yes | QMessageBox::No,
                                 QMessageBox::No) == QMessageBox::Yes;
  }

  bool restoreGame(const Settings &options, const GameReplay &replay,
                   const QString &title) {
    if (options.game == GameType::Go)
      return restoreGo(options, replay, title);
    if (!gomoku.restore(options.gomoku, options.computer, replay.moves,
                        replay.resigned())) {
      QMessageBox::warning(this, title, "Invalid Gomoku move or resignation.");
      return false;
    }
    go->stop();
    settings.game = GameType::Gomoku;
    settings.computer = options.computer;
    settings.gomoku = options.gomoku;
    prepareBoard();
    gomoku.resume();
    return true;
  }

  bool restoreGo(const Settings &options, const GameReplay &replay,
                 const QString &title) {
    // Keep the current controller alive until GNU Go accepts the whole game.
    auto restored = std::make_unique<Go>();
    QProgressDialog progress("Restoring Go moves…", "Cancel", 0, 0, this);
    progress.setWindowTitle(title);
    QString statusText;
    Go::Phase phase = Go::Phase::Busy;
    restored->positionChanged = [](Position) {};
    restored->status = [&](QString message, Go::Phase next) {
      if (next == Go::Phase::Busy)
        return;
      statusText = message;
      phase = next;
      progress.accept();
    };
    QTimer::singleShot(0, &progress, [&] {
      restored->start(options.go, options.computer, replay);
    });
    if (progress.exec() != QDialog::Accepted)
      return false;
    if (phase == Go::Phase::Finished &&
        restored->history().result.code.isEmpty()) {
      QMessageBox::warning(this, title,
                           "GNU Go could not restore this game.\n" +
                               statusText.section(" - ", 0, 0));
      return false;
    }
    gomoku.stop();
    go = std::move(restored);
    connectGo();
    settings.game = GameType::Go;
    settings.computer = options.computer;
    settings.go = options.go;
    prepareBoard();
    board.setPosition(go->history().positions.last());
    go->status(statusText, phase);
    return true;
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
    if (settings.game == GameType::Go && !hasGnuGo()) {
      QMessageBox::warning(this, "QtGo", "GNU Go is required to restart Go.");
      board.setFocus();
      return;
    }
    if (QMessageBox::question(this, "QtGo",
                              "Restart the game and clear its move history?",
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
      go->resign();
    else
      gomoku.resign();
  }

  void undoMove() {
    if (settings.game == GameType::Go)
      go->undo();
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
    status.setTextFormat(Qt::PlainText);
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
    toggles->addWidget(&save);
    toggles->addWidget(&load);
    bindShortcut(save, QKeySequence::Save, "Save game as SGF");
    bindShortcut(load, QKeySequence::Open, "Load saved game");
    connect(&save, &QPushButton::clicked, this, [this] {
      QWidget *parent = this;
      if (historyDialog)
        parent = historyDialog;
      const bool saved =
          saveSgf(parent, GameRecord(currentHistory(), settings));
      if (!historyDialog)
        board.setFocus();
      else if (saved)
        historyDialog->gameSaved();
    });
    connect(&load, &QPushButton::clicked, this, [this] {
      loadGame();
      board.setFocus();
    });
    bindShortcut(history, Qt::CTRL | Qt::Key_H, "Review moves");
    connect(&history, &QPushButton::clicked, this, &MainWindow::showHistory);
    scoreMarks.hide();
    scoreMarks.setAccessibleDescription(
        "Show territory squares and crosses on dead stones.");
    bindShortcut(scoreMarks, Qt::Key_S, "Show score marks");
    connect(&scoreMarks, &QCheckBox::toggled, this, [this](bool checked) {
      board.setScoreMarks(checked ? go->scoreMarks() : ScoreMarks{});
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
        go->play(p);
      else
        gomoku.play(p);
    };
    connect(&setup, &QPushButton::clicked, this, &MainWindow::newGame);
    connect(&restart, &QPushButton::clicked, this, &MainWindow::restartGame);
    connect(&pass, &QPushButton::clicked, this, [this] {
      board.setFocus();
      go->pass();
    });
    connect(&resign, &QPushButton::clicked, this, &MainWindow::resignGame);
    connect(&undo, &QPushButton::clicked, this, &MainWindow::undoMove);
    gomoku.status = [this](QString message) {
      status.setText(message);
      history.setEnabled(true);
      save.setEnabled(true);
      if (historyDialog)
        historyDialog->refresh();
      undo.setEnabled(gomoku.canUndo());
      bool ready = gomoku.canResign();
      resign.setEnabled(ready);
      board.setPreviewColor(ready ? gomoku.turn() : Stone::Empty);
    };
    connectGo();
    gomoku.positionChanged = go->positionChanged;
    if (!hasGnuGo())
      settings.game = GameType::Gomoku;
    if (!restoreGeometry(store.value("geometry").toByteArray()))
      resize(680, 730);
    startGame();
  }
};
