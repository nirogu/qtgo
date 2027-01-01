#pragma once
#include "about_dialog.hpp"
#include "board.hpp"
#include "confirmation.hpp"
#include "gnugo_dialog.hpp"
#include "go.hpp"
#include "gomoku_game.hpp"
#include "history_dialog.hpp"
#include "manual_dialog.hpp"
#include "new_game_dialog.hpp"
#include "preferences.hpp"
#include "score_details.hpp"
#include "sgf_dialog.hpp"
#include "shortcuts.hpp"
#include <QActionGroup>
#include <QCheckBox>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QProgressDialog>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QShortcut>
#include <QSoundEffect>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <memory>
#include <optional>
#include <utility>

class MainWindow : public QWidget {
  Board board;
  QScrollArea scoreScroll;
  QWidget scorePanel;
  QLabel status, rules, summary;
  QLabel legend{"Squares mark territory. x marks a dead stone."};
  QBoxLayout *footer = new QHBoxLayout;
  QHBoxLayout *controls = new QHBoxLayout;
  QCheckBox scoreMarks{"Score marks"};
  QPushButton showDetails{"Score details"};
  ScoreDetails breakdown;
  QPushButton historyButton{"History"}, undo{"Undo"}, pass{"Pass"},
      setup{"New game"};
  QAction *stoneSounds;
  std::optional<QSoundEffect> stoneSound;
  QAction *coordinates, *marks, *history, *save, *saveAs, *resign;
  QAction *defaultTheme, *defaultStones;
  BoardAppearance appearance;
  HistoryDialog *historyDialog = nullptr;
  ManualDialog *manual = nullptr;
  QSettings &store;
  QByteArray geometryAtReset;
  Settings settings;
  qsizetype announcedMoves = 0;
  QPoint attemptedPoint = noPoint;
  bool useDefaultsForNewGame = false;
  struct Snapshot {
    QList<Move> moves;
    QString result;
    ScoreMarks marks;
    bool operator==(const Snapshot &) const = default;
  };
  Snapshot saved;
  QString gamePath;
  QProgressDialog *waitingForGo = nullptr;
  std::unique_ptr<Go> go = std::make_unique<Go>();
  GomokuGame gomoku;

  bool hasGnuGo() const { return !gnugo::executable(store).isEmpty(); }

  QString scoreContext(bool includeKomi) const {
    QStringList context{settings.go.rules == Rules::Japanese ? "Japanese rules"
                                                             : "Chinese rules"};
    if (includeKomi)
      context << QString("%1 komi").arg(settings.go.komi());
    if (settings.go.handicap)
      context << QString("%1 handicap stones").arg(settings.go.handicap);
    if (settings.computer != Stone::Empty)
      context << QString("GNU Go plays %1 at level %2")
                     .arg(playerName(settings.computer))
                     .arg(settings.go.level);
    return context.join("  -  ");
  }

  void updateFooter(bool finished, const QString &goSummary = {}) {
    // Hide the outgoing button first so a narrow window doesn't grow.
    if (finished)
      pass.hide();
    setup.setVisible(finished);
    if (!finished)
      pass.setVisible(settings.game == GameType::Go);
    const bool review = !goSummary.isEmpty();
    if (review) {
      summary.setText(goSummary);
      rules.setText(scoreContext(!go->scoreDetails()));
    }
    showDetails.setChecked(false);
    showDetails.setVisible(review);
    breakdown.setVisible(review && go->scoreDetails().has_value());
    if (review && go->scoreDetails())
      breakdown.setScore(*go->scoreDetails());
    const bool annotated = review && !go->history().marks.empty();
    legend.setVisible(annotated);
    scoreMarks.setVisible(annotated);
    marks->setVisible(annotated);
    marks->setChecked(annotated);
    undo.setText(review ? "Undo and resume" : "Undo");
    // Measure the new buttons before Qt processes the next layout request.
    controls->invalidate();
    auto font = status.font();
    font.setBold(finished);
    status.setFont(font);
  }

  void prepareBoard(qsizetype existingMoves = 0) {
    announcedMoves = existingMoves;
    attemptedPoint = noPoint;
    bool isGo = settings.game == GameType::Go;
    gamePath.clear();
    // A newly loaded score needs its own marks even after another scored game.
    marks->setChecked(false);
    const int size = settings.boardSize();
    board.setAccessibleName(
        QString("%1 board, %2 by %2").arg(isGo ? "Go" : "Gomoku").arg(size));
    board.reset(size);
    board.setFocus();
  }

  void startGame() {
    saved = {};
    prepareBoard();
    if (settings.game == GameType::Go) {
      gomoku.stop();
      go->start(settings.go, settings.computer, {}, gnugo::executable(store));
    } else {
      go->stop();
      gomoku.start(settings.gomoku, settings.computer);
    }
  }

  const GameHistory &currentHistory() const {
    return settings.game == GameType::Go ? go->history() : gomoku.history();
  }

  Snapshot snapshot() const {
    const auto &game = currentHistory();
    return {game.moves(), game.result.code, game.marks};
  }

  void updateTitle() {
    QString title =
        settings.game == GameType::Go ? "QtGo - Go" : "QtGo - Gomoku";
    if (!gamePath.isEmpty())
      title += " - " + QFileInfo(gamePath).fileName();
    if (snapshot() != saved)
      title += " *";
    setWindowTitle(title);
  }

  bool hasUnsavedGame() const {
    const auto &game = currentHistory();
    if (!game.inProgress())
      return false;
    // A computer opening alone needs no save prompt, even with a handicap.
    if (game.moveCount() == 1 && settings.computer == game.firstPlayer() &&
        saved.moves.empty())
      return false;
    return snapshot() != saved;
  }

  bool saveGame(const QString &loadingPath = {}, bool chooseFile = false) {
    QWidget *parent = this;
    if (historyDialog)
      parent = historyDialog;
    // Match the snapshot written by saveSgf, even if a reply arrives while
    // the file dialog is open.
    const auto before = snapshot();
    const auto path = saveSgf(parent, GameRecord(currentHistory(), settings),
                              chooseFile ? QString{} : gamePath, loadingPath);
    if (path.isEmpty())
      return false;
    gamePath = path;
    saved = before;
    updateTitle();
    if (historyDialog)
      historyDialog->gameSaved(snapshot() == saved);
    return true;
  }

  bool waitForGo() {
    if (settings.game != GameType::Go || !go->busy())
      return true;
    // Wait for validation, board refresh or scoring before comparing snapshots.
    QProgressDialog progress("Waiting for GNU Go...", "Cancel", 0, 0, this);
    waitingForGo = &progress;
    const auto result = progress.exec();
    waitingForGo = nullptr;
    return result == QDialog::Accepted;
  }

  bool confirmLeave(const QString &question, const QString &confirmation = {},
                    const QString &loadingPath = {}) {
    if (!waitForGo())
      return false;
    if (!currentHistory().result.code.isEmpty())
      return true;
    if (!confirmation.isEmpty() && !hasUnsavedGame() &&
        !confirmAction(this, "QtGo", confirmation))
      return false;
    QString message = question;
    while (hasUnsavedGame()) {
      QMessageBox prompt(
          QMessageBox::Question, "QtGo", message,
          QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, this);
      const auto answer = execConfirmation(prompt, QMessageBox::Cancel);
      if (answer == QMessageBox::Discard)
        return true;
      if (answer != QMessageBox::Save || !saveGame(loadingPath) || !waitForGo())
        return false;
      message = "The game changed while you were saving. " + question;
    }
    return true;
  }

  int reviewHistory() {
    HistoryDialog dialog(this, currentHistory(), settings, appearance);
    QShortcut saveShortcut(QKeySequence::Save, &dialog, save,
                           &QAction::trigger);
    saveShortcut.setAutoRepeat(false);
    QShortcut saveAsShortcut(QKeySequence::SaveAs, &dialog, saveAs,
                             &QAction::trigger);
    saveAsShortcut.setAutoRepeat(false);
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

  // Compare published positions only. GNU Go can still be validating a
  // placement or refreshing the captured stones when its busy status arrives.
  QString moveFeedback(Stone next, bool ready) {
    const auto &game = currentHistory();
    const auto count = game.moveCount();
    const auto previous = std::exchange(announcedMoves, count);
    const auto attempt = std::exchange(attemptedPoint, noPoint);
    if (count < previous)
      return previous - count == 1
                 ? QString("Move undone.")
                 : QString("%1 moves undone.").arg(previous - count);

    const auto &after = game.positions.last();
    const bool isGo = settings.game == GameType::Go;
    const int size = settings.boardSize();
    if (count == previous) {
      if (!ready || attempt == noPoint)
        return {};
      const auto point = boardCoordinate(size, attempt);
      if (after.black.contains(attempt) || after.white.contains(attempt))
        return point + " is occupied.";
      return isGo ? "Illegal move at " + point + "."
                  : "Playing at " + point + " would make more than five.";
    }

    const auto move = after.lastMove;
    const auto player = playerName(opposite(next));
    if (move.kind == Move::Pass)
      return player + " passed.";
    if (move.kind == Move::Resign)
      return player + " resigned.";
    if (stoneSound)
      stoneSound->play();
    auto text = player + " played " + boardCoordinate(size, move.point);
    const auto &before = game.positions.at(count - 1);
    const auto captures = next == Stone::Black
                              ? before.black.size() - after.black.size()
                              : before.white.size() - after.white.size();
    if (captures == 1)
      text += ", capturing 1 stone";
    else if (captures > 1)
      text += QString(", capturing %1 stones").arg(captures);
    return text + ".";
  }

  void announceStatus(Stone next, bool ready, bool thinking) {
    const auto feedback = moveFeedback(next, ready);
    status.setAccessibleDescription(feedback);
    auto message = status.text();
    if (ready && !feedback.isEmpty())
      message = playerName(next) + " to play";
    else if (thinking)
      message = playerName(next) + " is thinking";
    if (!feedback.isEmpty()) {
      if (currentHistory().positions.last().lastMove == resignMove)
        message = playerName(next) + " wins";
      message = feedback + " " + message;
    }
    if (isVisible())
      board.announce(message);
  }

  void updateStatus(const QString &message, bool ready, bool canUndo) {
    updateTitle();
    status.setText(message);
    layoutFooter();
    if (historyDialog)
      historyDialog->refresh();
    undo.setEnabled(canUndo);
    resign->setEnabled(ready);
  }

  void connectGo() {
    go->positionChanged = [this](Position position) {
      board.setPosition(std::move(position));
    };
    go->status = [this](const QString &message, Go::Phase phase) {
      const bool ready = phase == Go::Phase::Ready;
      updateFooter(phase == Go::Phase::Finished || phase == Go::Phase::Stopped,
                   go->scoreSummary());
      if (waitingForGo && phase != Go::Phase::Busy)
        waitingForGo->accept();
      history->setEnabled(phase != Go::Phase::Busy);
      // If the engine failed, the last published moves are still safe to save.
      save->setEnabled(
          phase != Go::Phase::Busy &&
          (phase != Go::Phase::Stopped || go->history().moveCount() > 0));
      pass.setEnabled(ready);
      board.setPreviewColor(ready ? go->turn() : Stone::Empty);
      updateStatus(message, ready, go->canUndo());
      if (phase == Go::Phase::Busy)
        status.setAccessibleDescription({});
      else
        announceStatus(go->turn(), ready, phase == Go::Phase::Thinking);
    };
  }

  void connectGomoku() {
    gomoku.positionChanged = [this](Position position) {
      board.setPosition(std::move(position),
                        gomoku.canPlay() ? gomoku.turn() : Stone::Empty);
    };
    gomoku.status = [this](const QString &message) {
      const bool finished = !gomoku.history().result.code.isEmpty();
      const bool ready = gomoku.canPlay();
      updateFooter(finished);
      history->setEnabled(true);
      save->setEnabled(true);
      updateStatus(message, ready, gomoku.canUndo());
      announceStatus(gomoku.turn(), ready, !ready && !finished);
    };
  }

  void showSkipped(const QStringList &items) {
    if (items.empty())
      return;
    QMessageBox notice(QMessageBox::Information, "Load game",
                       "Game loaded. QtGo skipped some information.",
                       QMessageBox::Ok, this);
    if (items.size() > 3)
      notice.setDetailedText(items.join("\n"));
    else
      notice.setText("Game loaded. QtGo skipped " + items.join(", ") + ".");
    notice.setInformativeText(
        "Save to a new file to keep the original intact.");
    notice.exec();
  }

  bool loadGame(const QString &path) {
    auto loaded = loadSgf(this, path);
    if (!loaded)
      return false;
    const bool isGo = loaded->settings.game == GameType::Go;
    if (isGo && !hasGnuGo()) {
      QMessageBox::warning(this, "Load game",
                           "GNU Go is required to load Go games. Check "
                           "Settings -> GNU Go executable.");
      return false;
    }
    if (!confirmLeave("Save before loading another game?", {}, path) ||
        !restoreGame(loaded->settings, loaded->replay, "Load game"))
      return false;
    saved = snapshot();
    if (isGo && !loaded->replay.marks.empty() && go->history().marks.empty() &&
        !loaded->replay.result.code.isEmpty())
      loaded->skipped.append("score marks that disagree with the board");
    if (!loaded->replay.result.code.isEmpty() &&
        loaded->replay.result.code != saved.result)
      loaded->skipped.append("a result that disagrees with the board");
    if (loaded->skipped.empty() && !QFileInfo(path).isSymbolicLink())
      gamePath = QFileInfo(path).absoluteFilePath();
    updateTitle();
    showSkipped(loaded->skipped);
    return true;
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
    prepareBoard(gomoku.history().moveCount());
    gomoku.publishState();
    return true;
  }

  bool restoreGo(const Settings &options, const GameReplay &replay,
                 const QString &title) {
    // Keep the current controller alive until GNU Go accepts the whole game.
    auto restored = std::make_unique<Go>();
    QProgressDialog progress("Restoring Go moves...", "Cancel", 0, 0, this);
    progress.setWindowTitle(title);
    QString statusText;
    Go::Phase phase = Go::Phase::Busy;
    restored->status = [&](QString message, Go::Phase next) {
      if (next == Go::Phase::Busy)
        return;
      statusText = message;
      phase = next;
      progress.accept();
    };
    QTimer::singleShot(0, &progress, [&] {
      restored->start(options.go, options.computer, replay,
                      gnugo::executable(store));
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
    prepareBoard(go->history().moveCount());
    board.setPosition(go->history().positions.last());
    go->status(statusText, phase);
    return true;
  }

  void restoreDefaults() {
    QMessageBox prompt(QMessageBox::Question, "Restore defaults",
                       "Restore default settings?", QMessageBox::Cancel, this);
    prompt.setInformativeText(
        "This resets game preferences, board appearance, sounds, window "
        "settings and "
        "GNU Go detection. Your current rules and players stay the same.");
    auto restore =
        prompt.addButton("Restore defaults", QMessageBox::AcceptRole);
    execConfirmation(prompt, QMessageBox::Cancel);
    if (prompt.clickedButton() == restore) {
      store.clear();
      useDefaultsForNewGame = true;
      coordinates->setChecked(false);
      stoneSounds->setChecked(false);
      defaultTheme->setChecked(true);
      defaultStones->setChecked(true);
      geometryAtReset = saveGeometry();
    }
    board.setFocus();
  }

  void newGame() {
    NewGameDialog dialog(this, useDefaultsForNewGame ? Settings{} : settings,
                         hasGnuGo());
    dialog.locate = [&] {
      GnuGoDialog picker(&dialog, store);
      return picker.exec() == QDialog::Accepted && hasGnuGo();
    };
    if (dialog.exec() == QDialog::Accepted &&
        confirmLeave("Save before starting a new game?")) {
      settings = dialog.collectSettings();
      useDefaultsForNewGame = false;
      preferences::save(store, settings);
      startGame();
    } else
      board.setFocus();
  }

  void restartGame() {
    if (settings.game == GameType::Go && !hasGnuGo()) {
      QMessageBox::warning(
          this, "QtGo",
          "GNU Go is required to restart Go. Check Settings -> "
          "GNU Go executable.");
      board.setFocus();
      return;
    }
    if (!confirmLeave("Save before restarting?",
                      "Restart the game and clear its move history?")) {
      board.setFocus();
      return;
    }
    startGame();
  }

  bool confirmResignation() {
    if (!hasUnsavedGame())
      return confirmAction(this, "Resign", "Resign the game?");
    QMessageBox prompt(
        QMessageBox::Question, "Resign",
        "Resign the game? Saving keeps the position before resignation.",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, this);
    prompt.button(QMessageBox::Save)->setText("Save and resign");
    prompt.button(QMessageBox::Discard)->setText("Resign without saving");
    const auto answer = execConfirmation(prompt, QMessageBox::Cancel);
    return answer == QMessageBox::Discard ||
           (answer == QMessageBox::Save && saveGame());
  }

  void resignGame() {
    if (!confirmResignation()) {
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
    if (!confirmLeave("Save before quitting?")) {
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
    const int available = width() - margins.left() - margins.right();
    const bool review = !showDetails.isHidden();
    int needed = controls->sizeHint().width() + footer->spacing();
    if (review)
      needed += showDetails.sizeHint().width() + footer->spacing() +
                status.fontMetrics().horizontalAdvance(status.text());
    else
      needed +=
          status.fontMetrics().horizontalAdvance("White wins by 12.5 points");
    footer->setDirection(available < needed ? QBoxLayout::TopToBottom
                                            : QBoxLayout::LeftToRight);
    // On short displays, let the score and board share the same minimum
    // height whether the panel is open or closed.
    int boardHeight = review ? 160 : 320;
    if (showDetails.isChecked()) {
      scoreScroll.setMaximumHeight(scorePanel.heightForWidth(available));
      boardHeight -=
          scoreScroll.minimumSizeHint().height() + layout()->spacing();
    }
    board.setMinimumHeight(boardHeight);
    setMinimumHeight(layout()->totalMinimumSize().height());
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

  QAction *appearanceMenu(QMenu *view, const QString &title, const QString &key,
                          const auto &names, auto &option) {
    auto menu = view->addMenu(title);
    auto group = new QActionGroup(menu);
    const auto fallback = option;
    const auto selected = names.key(store.value(key).toString(), fallback);
    QAction *defaultAction = nullptr;
    for (auto [value, name] : names.asKeyValueRange()) {
      auto label = "&" + name.left(1).toUpper() + name.mid(1);
      auto action = command(menu, label, {}, [this, key, name] {
        store.setValue(key, name);
        board.setFocus();
      });
      group->addAction(action);
      action->setCheckable(true);
      connect(action, &QAction::toggled, this,
              [this, &option, value](bool checked) {
                if (checked) {
                  option = value;
                  board.setAppearance(appearance);
                }
              });
      if (value == fallback)
        defaultAction = action;
      action->setChecked(value == selected);
    }
    return defaultAction;
  }

  void buildMenus() {
    auto bar = new QMenuBar(this);
    layout()->setMenuBar(bar);
    auto game = bar->addMenu("&Game");
    auto start =
        command(game, "&New game...", QKeySequence::New, &MainWindow::newGame);
    shareAction(start, setup);
    command(game, "&Restart", Qt::CTRL | Qt::SHIFT | Qt::Key_N,
            &MainWindow::restartGame);
    game->addSeparator();
    command(game, "&Load...", QKeySequence::Open, [this] {
      openDocument(
          QFileDialog::getOpenFileName(this, "Load game", {}, sgfFilter));
    });
    auto saveCurrent = [this](bool chooseFile) {
      saveGame({}, chooseFile);
      if (!historyDialog)
        board.setFocus();
    };
    save = command(game, "&Save", QKeySequence::Save,
                   [saveCurrent] { saveCurrent(false); });
    saveAs = command(game, "Save &As...", QKeySequence::SaveAs,
                     [saveCurrent] { saveCurrent(true); });
    connect(save, &QAction::enabledChanged, saveAs, &QAction::setEnabled);
    game->addSeparator();
    resign =
        command(game, "Resi&gn", Qt::CTRL | Qt::Key_R, &MainWindow::resignGame);
    game->addSeparator();
    command(game, "&Quit", Qt::CTRL | Qt::Key_Q, &QWidget::close)
        ->setMenuRole(QAction::QuitRole);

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
    history =
        command(view, "&History", historyShortcut, &MainWindow::showHistory);
    shareAction(history, historyButton);
    marks = command(view, "&Score marks", Qt::Key_S, [this] {
      board.setFocus();
      board.announceCursor();
    });
    marks->setCheckable(true);
    connect(marks, &QAction::toggled, this, [this](bool checked) {
      scoreMarks.setChecked(checked);
      board.setScoreMarks(checked ? go->history().marks : ScoreMarks{});
    });
    shareAction(marks, scoreMarks);
    view->addSeparator();
    defaultTheme = appearanceMenu(view, "&Board theme", "boardTheme",
                                  settingNames::boardThemes, appearance.theme);
    defaultStones =
        appearanceMenu(view, "Stone s&tyle", "stoneStyle",
                       settingNames::stoneStyles, appearance.stones);

    auto preferencesMenu = bar->addMenu("&Settings");
    command(preferencesMenu, "&GNU Go executable...", {}, [this] {
      GnuGoDialog dialog(this, store);
      dialog.exec();
      board.setFocus();
    });
    stoneSounds =
        command(preferencesMenu, "&Stone sounds", {}, [this](bool checked) {
          store.setValue("stoneSounds", checked);
          board.setFocus();
        });
    stoneSounds->setCheckable(true);
    connect(stoneSounds, &QAction::toggled, this, [this](bool enabled) {
      if (enabled)
        stoneSound.emplace(this).setSource(QUrl("qrc:/assets/stone.wav"));
      else
        stoneSound.reset();
    });
    stoneSounds->setChecked(preferences::readBool(store, "stoneSounds"));
    command(preferencesMenu, "&Restore defaults...", {},
            &MainWindow::restoreDefaults);

    auto help = bar->addMenu("&Help");
    command(help, "&User Manual", Qt::Key_F1, [this] {
      if (!manual)
        manual = new ManualDialog(this);
      manual->showNormal();
      manual->raise();
      manual->activateWindow();
    });
    command(help, "&Report issue", {}, [this] {
      const QUrl url("https://github.com/nirogu/qtgo/issues/new/choose");
      if (!QDesktopServices::openUrl(url))
        QMessageBox::warning(this, "Report issue",
                             "Could not open the browser. Visit " +
                                 url.toString());
    });
    help->addSeparator();
    command(help, "&About", {}, [this] {
      AboutDialog dialog(this, store.value(gnugo::preference).toString());
      dialog.exec();
    })->setMenuRole(QAction::AboutRole);
  }

  void buildLayout() {
    board.setMinimumWidth(320);
    auto layout = new QVBoxLayout(this);
    layout->addWidget(&board, 3);
    layout->addLayout(footer);
    status.setTextFormat(Qt::PlainText);
    status.setWordWrap(true);
    auto result = new QHBoxLayout;
    result->addWidget(&status, 1);
    result->addWidget(&showDetails);
    footer->addLayout(result, 1);
    footer->addLayout(controls);
    layout->addWidget(&scoreScroll, 2);
    scoreScroll.setFrameShape(QFrame::NoFrame);
    scoreScroll.setWidgetResizable(true);
    scoreScroll.setAccessibleName("Score details");
    scoreScroll.setFocusPolicy(Qt::NoFocus);
    scoreScroll.setWidget(&scorePanel);
    auto bar = scoreScroll.verticalScrollBar();
    new QShortcut(Qt::Key_PageUp, &scoreScroll, [bar] {
      bar->triggerAction(QAbstractSlider::SliderPageStepSub);
    });
    new QShortcut(Qt::Key_PageDown, &scoreScroll, [bar] {
      bar->triggerAction(QAbstractSlider::SliderPageStepAdd);
    });
    auto details = new QVBoxLayout(&scorePanel);
    details->setContentsMargins(0, 0, 0, 0);
    summary.setWordWrap(true);
    rules.setWordWrap(true);
    details->addWidget(&summary);
    details->addWidget(&rules);
    details->addWidget(&breakdown);
    scoreScroll.hide();
    showDetails.setCheckable(true);
    showDetails.setAccessibleDescription(
        "Show or hide game settings, move count and scoring information.");
    connect(&showDetails, &QPushButton::toggled, this,
            [this, bar](bool expanded) {
              scoreScroll.setVisible(expanded);
              bar->setValue(0);
              layoutFooter();
            });
    auto annotation = new QHBoxLayout;
    annotation->addWidget(&legend, 1);
    annotation->addWidget(&scoreMarks);
    details->addLayout(annotation);
    legend.setWordWrap(true);
    scoreMarks.setAccessibleDescription(
        "Show territory squares and crosses on dead stones.");
    // Tab can enter the panel directly from a button outside the scroll area.
    connect(qApp, &QApplication::focusChanged, &scoreMarks,
            [this](QWidget *, QWidget *current) {
              if (current == &scoreMarks)
                scoreScroll.ensureWidgetVisible(&scoreMarks);
            });
    controls->addStretch();
    for (auto button : {&historyButton, &undo, &pass, &setup}) {
      button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
      controls->addWidget(button);
    }
  }

  void connectControls() {
    bindShortcut(showDetails, Qt::Key_D, "Score details");
    // Automatic panel resets change the checked state without a click.
    connect(&showDetails, &QPushButton::clicked, this, [this](bool expanded) {
      if (!expanded)
        return board.announce("Score details closed.");
      auto text =
          "Score details. " + summary.text() + ". " + scoreContext(true) + ". ";
      text.replace("  -  ", ". ").replace(" +", " leads by ");
      board.announce(text + (breakdown.isHidden()
                                 ? "Score breakdown unavailable."
                                 : breakdown.spokenBreakdown()));
    });
    bindShortcut(pass, Qt::Key_P, "Pass");
    bindShortcut(undo, QKeySequence::Undo, "Undo");
    board.play = [this](QPoint p) {
      // Keep the submitted coordinate even if the cursor moves before a reply.
      if (settings.game == GameType::Go && go->busy())
        return;
      attemptedPoint = p;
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
  }

public:
  void openDocument(const QString &path) {
    loadGame(path);
    board.setFocus();
  }

  explicit MainWindow(QSettings &preferencesStore, const QString &path = {})
      : store(preferencesStore), settings(preferences::load(store)) {
    buildLayout();
    buildMenus();
    connectControls();
    connectGo();
    connectGomoku();
    if (!hasGnuGo())
      settings.game = GameType::Gomoku;
    if (!restoreGeometry(store.value("geometry").toByteArray()))
      resize(680, 730);
    if (path.isEmpty() || !loadGame(path))
      startGame();
  }
};
