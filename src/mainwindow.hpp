#pragma once
#include "about_dialog.hpp"
#include "board.hpp"
#include "go.hpp"
#include "gomoku_game.hpp"
#include "history_dialog.hpp"
#include "newgame.hpp"
#include "preferences.hpp"
#include "sgf_dialog.hpp"
#include "shortcuts.hpp"
#include <QCheckBox>
#include <QCloseEvent>
#include <QDialog>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QProgressDialog>
#include <QPushButton>
#include <QStandardPaths>
#include <QTimer>
#include <QVBoxLayout>
#include <memory>

class MainWindow : public QWidget {
  Board board;
  QLabel status, rules;
  QLabel legend{"Squares mark territory. x marks a dead stone."};
  QBoxLayout *footer = new QHBoxLayout;
  QHBoxLayout *controls = new QHBoxLayout;
  QCheckBox scoreMarks{"Score marks"};
  QPushButton historyButton{"History"}, undo{"Undo"}, pass{"Pass"},
      setup{"New game"};
  QAction *coordinates, *marks, *history, *save, *resign;
  HistoryDialog *historyDialog = nullptr;
  QSettings &store;
  QByteArray geometryAtReset;
  Settings settings;
  QList<Move> savedMoves;
  std::unique_ptr<Go> go = std::make_unique<Go>();
  GomokuGame gomoku;

  static bool hasGnuGo() {
    return !QStandardPaths::findExecutable("gnugo").isEmpty();
  }

  void updateFooter(bool finished, bool scored = false) {
    // Hide the outgoing button first so a narrow window doesn't grow.
    if (finished)
      pass.hide();
    setup.setVisible(finished);
    if (!finished)
      pass.setVisible(settings.game == GameType::Go);
    if (scored) {
      rules.setText(QString("%1 rules  ·  %2 komi")
                        .arg(settings.go.rules == Rules::Japanese ? "Japanese"
                                                                  : "Chinese")
                        .arg(settings.go.komi()));
    }
    rules.setVisible(scored);
    const bool annotated = scored && !go->scoreMarks().empty();
    legend.setVisible(annotated);
    scoreMarks.setVisible(annotated);
    marks->setVisible(annotated);
    marks->setChecked(annotated);
    undo.setText(scored ? "Undo and resume" : "Undo");
    auto font = status.font();
    font.setBold(finished);
    status.setFont(font);
    layoutFooter();
  }

  void prepareBoard() {
    bool isGo = settings.game == GameType::Go;
    setWindowTitle(isGo ? "QtGo — Go" : "QtGo — Gomoku");
    // A newly loaded score needs its own marks even after another scored game.
    marks->setChecked(false);
    board.reset(isGo ? settings.go.size : settings.gomoku.size);
    board.setFocus();
  }

  void startGame() {
    savedMoves.clear();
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

  QList<Move> currentMoves() const {
    const auto &game = currentHistory();
    return game.replayThrough(game.positions.size() - 1).moves;
  }

  bool hasUnsavedMoves() const {
    return currentHistory().inProgress() && currentMoves() != savedMoves;
  }

  bool saveGame() {
    QWidget *parent = this;
    if (historyDialog)
      parent = historyDialog;
    // Match the snapshot written by saveSgf, even if a reply arrives while
    // the file dialog is open.
    const auto moves = currentMoves();
    if (!saveSgf(parent, GameRecord(currentHistory(), settings)))
      return false;
    savedMoves = moves;
    if (historyDialog)
      historyDialog->gameSaved();
    return true;
  }

  bool confirmLeave(const QString &question, const QString &confirmation = {}) {
    if (!confirmation.isEmpty() && !hasUnsavedMoves() &&
        QMessageBox::question(this, "QtGo", confirmation,
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes)
      return false;
    QString message = question;
    while (hasUnsavedMoves()) {
      const auto answer = QMessageBox::question(
          this, "QtGo", message,
          QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
          QMessageBox::Cancel);
      if (answer == QMessageBox::Discard)
        return true;
      if (answer != QMessageBox::Save || !saveGame())
        return false;
      message = "The game changed while you were saving. " + question;
    }
    return true;
  }

  int reviewHistory() {
    HistoryDialog dialog(this, currentHistory(), settings);
    QShortcut saveShortcut(QKeySequence::Save, &dialog, save,
                           &QAction::trigger);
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
      updateFooter(phase == Go::Phase::Finished, go->scored());
      status.setText(message);
      history->setEnabled(phase != Go::Phase::Busy);
      save->setEnabled(phase != Go::Phase::Busy && phase != Go::Phase::Stopped);
      if (historyDialog)
        historyDialog->refresh();
      undo.setEnabled(go->canUndo());
      pass.setEnabled(ready);
      resign->setEnabled(ready);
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
    if (!openSgf(file)) {
      QMessageBox::warning(this, "Load game",
                           "Choose a readable, regular SGF file.");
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
    if (!confirmLeave("Save the current game before loading another game?") ||
        !restoreGame(saved.settings, saved.replay, "Load game"))
      return;
    savedMoves = saved.replay.moves;
    if (!isGo && !saved.replay.result.code.isEmpty() &&
        saved.replay.result.code != gomoku.history().result.code)
      saved.skipped.append("a result that disagrees with the board");
    showSkipped(saved.skipped);
  }

  bool restoreGame(const Settings &options, const GameReplay &replay,
                   const QString &title) {
    if (options.game == GameType::Go)
      return restoreGo(options, replay, title);
    if (!gomoku.restore(options.gomoku, options.computer, replay.moves)) {
      QMessageBox::warning(this, title, "Invalid Gomoku move.");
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
    if (phase == Go::Phase::Stopped) {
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
    if (dialog.exec() == QDialog::Accepted &&
        confirmLeave("Save the current game before starting a new game?")) {
      settings = dialog.collectSettings();
      if (dialog.restoreRequested()) {
        store.clear();
        coordinates->setChecked(false);
        geometryAtReset = saveGeometry();
      }
      preferences::save(store, settings);
      startGame();
    } else
      board.setFocus();
  }

  void restartGame() {
    if (settings.game == GameType::Go && !hasGnuGo()) {
      QMessageBox::warning(this, "QtGo", "GNU Go is required to restart Go.");
      board.setFocus();
      return;
    }
    if (!confirmLeave("Save the current game before restarting?",
                      "Restart the game and clear its move history?")) {
      board.setFocus();
      return;
    }
    startGame();
  }

  void resignGame() {
    if (!confirmLeave("Save the current game before resigning?",
                      "Resign the game?")) {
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
    if (!confirmLeave("Save the current game before closing QtGo?")) {
      event->ignore();
      board.setFocus();
      return;
    }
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

  void layoutFooter() {
    const auto margins = layout()->contentsMargins();
    const int needed =
        controls->sizeHint().width() + footer->spacing() +
        status.fontMetrics().horizontalAdvance("White wins by 12.5 points");
    footer->setDirection(
        !rules.isHidden() || width() - margins.left() - margins.right() < needed
            ? QBoxLayout::TopToBottom
            : QBoxLayout::LeftToRight);
  }

  QAction *command(QMenu *menu, const QString &label, QKeySequence key,
                   auto slot) {
    auto action = menu->addAction(label);
    action->setShortcut(key);
    action->setAutoRepeat(false);
    connect(action, &QAction::triggered, this, slot);
    return action;
  }

  static void shareAction(QAction *action, QAbstractButton &button) {
    button.setToolTip(button.text() + " (" +
                      action->shortcut().toString(QKeySequence::NativeText) +
                      ")");
    button.setEnabled(action->isEnabled());
    connect(&button, &QAbstractButton::clicked, action, &QAction::trigger);
    connect(action, &QAction::enabledChanged, &button, &QWidget::setEnabled);
  }

  void buildMenus() {
    auto bar = new QMenuBar(this);
    layout()->setMenuBar(bar);
    auto game = bar->addMenu("&Game");
    auto start =
        command(game, "&New game…", QKeySequence::New, &MainWindow::newGame);
    shareAction(start, setup);
    command(game, "&Restart", Qt::CTRL | Qt::SHIFT | Qt::Key_N,
            &MainWindow::restartGame);
    game->addSeparator();
    command(game, "&Load…", QKeySequence::Open, [this] {
      loadGame();
      board.setFocus();
    });
    save = command(game, "&Save…", QKeySequence::Save, [this] {
      saveGame();
      if (!historyDialog)
        board.setFocus();
    });
    game->addSeparator();
    resign =
        command(game, "Resi&gn", Qt::CTRL | Qt::Key_R, &MainWindow::resignGame);
    game->addSeparator();
    command(game, "&Quit", Qt::CTRL | Qt::Key_Q, &QWidget::close);

    auto view = bar->addMenu("&View");
    coordinates =
        command(view, "&Coordinates", Qt::Key_C, [this](bool checked) {
          store.setValue("coordinates", checked);
          board.setFocus();
        });
    coordinates->setCheckable(true);
    connect(coordinates, &QAction::toggled, &board,
            &Board::setCoordinatesVisible);
    coordinates->setChecked(preferences::readBool(store, "coordinates"));
    history = command(view, "&History", Qt::CTRL | Qt::Key_H,
                      &MainWindow::showHistory);
    shareAction(history, historyButton);
    marks =
        command(view, "&Score marks", Qt::Key_S, [this] { board.setFocus(); });
    marks->setCheckable(true);
    connect(marks, &QAction::toggled, this, [this](bool checked) {
      scoreMarks.setChecked(checked);
      board.setScoreMarks(checked ? go->scoreMarks() : ScoreMarks{});
    });
    shareAction(marks, scoreMarks);

    auto help = bar->addMenu("&Help");
    command(help, "&About", {}, [this] {
      AboutDialog dialog(this);
      dialog.exec();
    });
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
    auto annotation = new QHBoxLayout;
    annotation->addWidget(&legend, 1);
    annotation->addWidget(&scoreMarks);
    details->addLayout(annotation);
    legend.setWordWrap(true);
    scoreMarks.setAccessibleDescription(
        "Show territory squares and crosses on dead stones.");
    footer->addLayout(details, 1);
    footer->addLayout(controls);
    controls->addStretch();
    for (auto button : {&historyButton, &undo, &pass, &setup}) {
      button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
      controls->addWidget(button);
    }
    buildMenus();
    bindShortcut(pass, Qt::Key_P, "Pass");
    bindShortcut(undo, QKeySequence::Undo, "Undo");
    board.play = [this](QPoint p) {
      if (settings.game == GameType::Go)
        go->play(p);
      else
        gomoku.play(p);
    };
    connect(&pass, &QPushButton::clicked, this, [this] {
      board.setFocus();
      go->pass();
    });
    connect(&undo, &QPushButton::clicked, this, &MainWindow::undoMove);
    gomoku.status = [this](QString message) {
      status.setText(message);
      updateFooter(!gomoku.history().result.code.isEmpty());
      history->setEnabled(true);
      save->setEnabled(true);
      if (historyDialog)
        historyDialog->refresh();
      undo.setEnabled(gomoku.canUndo());
      bool ready = gomoku.canPlay();
      resign->setEnabled(ready);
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
