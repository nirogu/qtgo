#include "helpers.hpp"
#include "mainwindow.hpp"
#include <QApplication>
#include <QStandardPaths>
#include <cassert>
#include <utility>

static void selectOption(QWidget &dialog, const QString &text) {
  for (auto box : dialog.findChildren<QComboBox *>()) {
    if (box->findText(text) >= 0) {
      box->setCurrentText(text);
      return;
    }
  }
  assert(false && "Missing dialog option");
}

static void checkBoardCoordinates() {
  Board board;
  board.resize(320, 320);
  auto plain = board.grab().toImage();
  board.setCoordinatesVisible(true);
  assert(board.grab().toImage() != plain);

  QPoint move = noPoint;
  board.play = [&](QPoint point) { move = point; };
  auto click = [&](QPointF point, Qt::MouseButton button = Qt::LeftButton) {
    QMouseEvent event(QEvent::MouseButtonPress, point, point, button, button,
                      Qt::NoModifier);
    QApplication::sendEvent(&board, &event);
  };
  click({8, 24}); // Row label
  assert(move == noPoint);
  click({24, 24}, Qt::RightButton);
  assert(move == noPoint);
  click({24, 24}); // Top left intersection
  assert(move == QPoint(0, 0));
  board.reset(15);
  board.setCoordinatesVisible(false);
  board.reset(19);
  assert(board.grab().toImage() == plain);
}

static void checkBoardPreview() {
  Board board;
  board.resize(320, 320);
  board.setFocusPolicy(Qt::StrongFocus);
  board.show();
  board.setFocus();
  QApplication::processEvents();
  assert(board.hasFocus());
  board.setCoordinatesVisible(true);
  assert(board.hasMouseTracking());
  auto hover = [&](QPointF point) {
    QMouseEvent event(QEvent::MouseMove, point, point, Qt::NoButton,
                      Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(&board, &event);
  };
  auto render = [&] { return board.grab().toImage(); };
  auto press = [&](Qt::Key key, bool repeat = false) {
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier, {}, repeat);
    QApplication::sendEvent(&board, &event);
    return event.isAccepted();
  };
  const auto plain = render();
  hover({24, 24});
  assert(render() == plain);
  board.setPreviewColor(Stone::Black);
  const auto black = render();
  assert(black != plain);
  press(Qt::Key_Right);
  assert(render() != black);
  press(Qt::Key_Left);
  assert(render() == black);
  press(Qt::Key_Up);
  assert(render() == black);
  press(Qt::Key_Down);
  assert(render() != black);
  press(Qt::Key_Up);
  assert(render() == black);
  board.setPreviewColor(Stone::White);
  const auto white = render();
  assert(white != plain && white != black);
  board.setPreviewColor(Stone::Empty);
  assert(render() == plain);

  Position position;
  position.black.append({0, 0});
  board.setPosition(position);
  const auto occupied = render();
  assert(occupied != black);
  board.setPreviewColor(Stone::White);
  const auto outlined = render();
  assert(outlined != occupied);
  position.white.append({1, 0});
  board.setPosition(position);
  hover({39, 24});
  const auto whiteOutlined = render();
  board.setPreviewColor(Stone::Empty);
  assert(render() != whiteOutlined);
  position.white.clear();
  board.setPosition(position);
  board.setPreviewColor(Stone::White);
  hover({24, 24});
  assert(render() == outlined);
  hover({8, 24});
  assert(render() == occupied);
  hover({160, 160});
  assert(render() != occupied);
  hover({161, 161});
  QPoint move = noPoint;
  board.play = [&](QPoint point) { move = point; };
  assert(!press(Qt::Key_A));
  press(Qt::Key_Return, true);
  assert(move == noPoint);
  press(Qt::Key_Space);
  assert(move == QPoint(9, 9));
  press(Qt::Key_Left);
  press(Qt::Key_Enter);
  assert(move == QPoint(8, 9));
  press(Qt::Key_Home);
  press(Qt::Key_Return);
  assert(move == QPoint(9, 9));
  hover({160, 160});
  QEvent leave(QEvent::Leave);
  QApplication::sendEvent(&board, &leave);
  assert(render() == occupied);
}

static void checkBoardIndicators() {
  Board board;
  board.resize(320, 320);
  board.reset(9);
  Position position;
  position.white.append({4, 4});
  board.setPosition(position);
  const auto plain = board.grab().toImage();
  const QPoint center(plain.width() / 2, plain.height() / 2);
  ScoreMarks marks;
  marks.dead.append({4, 4});
  board.setScoreMarks(marks);
  const auto cross = board.grab().toImage().pixelColor(center);
  assert(cross.red() > cross.green() && cross.red() > cross.blue());
  board.setScoreMarks({});
  assert(board.grab().toImage() == plain);
  position.lastMove = {4, 4};
  board.setPosition(position);
  const auto marked = board.grab().toImage();
  assert(qGray(marked.pixel(center)) < qGray(plain.pixel(center)));

  board.reset(15);
  position = {};
  for (int x = 5; x <= 9; ++x)
    position.black.append({x, 7});
  board.setPosition(position);
  const auto stones = board.grab().toImage();
  position.winningLine = QLine(position.black.first(), position.black.last());
  board.setPosition(position);
  const auto win = board.grab().toImage();
  assert(win.pixel(center) != stones.pixel(center));
}

static void checkRuleChanges() {
  NewGameDialog dialog(nullptr, {}, true);
  auto komi = dialog.findChild<QDoubleSpinBox *>();
  selectOption(dialog, "Situational superko");
  komi->setValue(5.5);
  selectOption(dialog, "2 black stones");
  komi->setValue(1.5);
  selectOption(dialog, "Chinese");
  assert(komi->value() == 0.5);
  assert(dialog.collectSettings().go.ko() == "--positional-superko");
  selectOption(dialog, "None");
  assert(komi->value() == 7.5);
  selectOption(dialog, "Japanese");
  assert(komi->value() == 5.5);
  selectOption(dialog, "3 black stones");
  auto settings = dialog.collectSettings();
  assert(settings.go.komi() == 1.5);
  assert(settings.go.ko() == "--situational-superko");
}

static void waitPastReplyDelay() {
  QEventLoop loop;
  QTimer::singleShot(500, &loop, &QEventLoop::quit);
  loop.exec();
}

static void checkFooterLayout() {
  MainWindow window;
  window.show();
  auto status = window.findChild<QLabel *>();
  auto coordinates = window.findChild<QCheckBox *>();
  window.resize(window.minimumSizeHint().width(), 730);
  QApplication::processEvents();
  assert(status->geometry().bottom() < coordinates->geometry().top());
  window.resize(window.width() + 1000, 730);
  QApplication::processEvents();
  assert(status->geometry().right() < coordinates->geometry().left());
}

static void checkGomokuFallback() {
  ScopedPath missing("/nonexistent");
  MainWindow window;
  assert(window.windowTitle() == "QtGo — Gomoku");
  auto status = window.findChild<QLabel *>();
  assert(status->text() == "Black to play");
  QKeyEvent play(QEvent::KeyPress, Qt::Key_Space, Qt::NoModifier);
  QApplication::sendEvent(window.layout()->itemAt(0)->widget(), &play);
  assert(status->text().contains("Thinking"));

  auto checkDialog = [&](bool available) {
    QTimer::singleShot(0, [available] {
      auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      assert(dialog);
      for (auto box : dialog->findChildren<QComboBox *>()) {
        if (box->findText("Gomoku") < 0)
          continue;
        assert(box->currentText() == "Gomoku");
        int go = box->findData(QVariant::fromValue(GameType::Go));
        assert(go >= 0);
        auto flags = box->model()->index(go, 0).flags();
        assert(flags.testFlag(Qt::ItemIsEnabled) == available);
        assert(box->itemText(go).contains("GNU Go") == !available);
        dialog->reject();
        return;
      }
      assert(false && "Missing game selector");
    });
    for (auto button : window.findChildren<QPushButton *>())
      if (button->text() == "New game…") {
        button->click();
        return;
      }
    assert(false && "Missing New game button");
  };
  checkDialog(false);
  missing.restore();
  if (!QStandardPaths::findExecutable("gnugo").isEmpty())
    checkDialog(true);
}

struct WindowTest {
  MainWindow window;
  QLabel *status = window.findChild<QLabel *>();
  QWidget *board = window.layout()->itemAt(0)->widget();
  QCheckBox *coordinates = window.findChild<QCheckBox *>();
  const QKeySequence restart = Qt::CTRL | Qt::SHIFT | Qt::Key_N;

  void press(QKeySequence shortcut, bool repeat = false) {
    auto key = shortcut[0];
    QKeyEvent event(QEvent::KeyPress, key.key(), key.keyboardModifiers(), {},
                    repeat);
    QApplication::sendEvent(&window, &event);
  }

  void boardKey(Qt::Key key) {
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
    QApplication::sendEvent(board, &event);
  }

  void play() { boardKey(Qt::Key_Space); }

  void confirm(QKeySequence shortcut, QMessageBox::StandardButton answer) {
    QTimer::singleShot(0, [answer] {
      auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
      assert(box && box->button(answer));
      box->button(answer)->click();
    });
    press(shortcut);
    window.activateWindow();
    QApplication::processEvents();
  }

  void newGame(const QStringList &options) {
    QTimer::singleShot(0, [options] {
      auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      assert(dialog);
      for (const auto &option : options)
        selectOption(*dialog, option);
      dialog->accept();
    });
    press(QKeySequence::New);
    window.activateWindow();
    QApplication::processEvents();
  }

  void waitForStatus(const QString &expected) {
    QTimer timeout;
    timeout.setSingleShot(true);
    timeout.start(15000);
    while (timeout.isActive() && status->text() != expected)
      QApplication::processEvents(QEventLoop::WaitForMoreEvents);
    if (status->text() != expected)
      qFatal("Expected '%s', got '%s'", qPrintable(expected),
             qPrintable(status->text()));
  }

  void scoreGoGame() {
    newGame({"Two players", "9"});
    waitForStatus("Black to play");
    boardKey(Qt::Key_Home);
    for (int i = 0; i < 4; ++i)
      boardKey(Qt::Key_Up);
    // Fill E and F, then leave a dead white stone at B5.
    for (int row = 9; row >= 1; --row) {
      play();
      waitForStatus("White to play");
      boardKey(Qt::Key_Right);
      play();
      waitForStatus("Black to play");
      boardKey(Qt::Key_Left);
      boardKey(Qt::Key_Down);
    }
    press(Qt::Key_P);
    waitForStatus("White to play - Opponent passed");
    boardKey(Qt::Key_Home);
    for (int i = 0; i < 3; ++i)
      boardKey(Qt::Key_Left);
    play();
    waitForStatus("Black to play");
    press(Qt::Key_P);
    waitForStatus("White to play - Opponent passed");
    press(Qt::Key_P);
    waitForStatus("Black wins by 3.5 points");
    QApplication::processEvents();
  }

  void checkScoreMarks() {
    QCheckBox *marks = nullptr;
    for (auto box : window.findChildren<QCheckBox *>())
      if (box->text() == "Score marks")
        marks = box;
    assert(marks && marks->isHidden());
    scoreGoGame();
    assert(marks->isVisible() && marks->isChecked());
    QPushButton *button = nullptr;
    for (auto action : window.findChildren<QPushButton *>())
      if (action->text() == "Undo and resume")
        button = action;
    assert(button && button->isEnabled());
    auto marked = board->grab().toImage();
    press(Qt::Key_S);
    assert(!marks->isChecked() && board->grab().toImage() != marked);
    press(Qt::Key_S, true);
    assert(!marks->isChecked());
    press(Qt::Key_S);
    assert(marks->isChecked() && board->grab().toImage() == marked);
    marks->setFocus();
    press(QKeySequence::Undo);
    waitForStatus("White to play - Opponent passed");
    assert(window.focusWidget() == board && button->text() == "Undo");
    assert(marks->isHidden() && !marks->isChecked());
    press(Qt::Key_S);
    assert(!marks->isChecked());
    press(Qt::Key_P);
    waitForStatus("Black wins by 3.5 points");
    assert(marks->isChecked());
    press(restart);
    waitForStatus("Black to play");
    assert(marks->isHidden() && !marks->isChecked());
  }

  void checkGoActions() {
    assert(window.windowTitle() == "QtGo — Go");
    newGame({"Two players"});
    waitForStatus("Black to play");
    play();
    waitForStatus("White to play");
    {
      ScopedPath missing("/nonexistent");
      coordinates->setFocus();
      confirm(restart, QMessageBox::Ok);
    }
    assert(window.focusWidget() == board && status->text() == "White to play");
    press(QKeySequence::Undo);
    waitForStatus("Black to play");
    coordinates->setFocus();
    press(Qt::Key_P);
    assert(window.focusWidget() == board);
    waitForStatus("White to play - Opponent passed");
    press(Qt::Key_P, true);
    assert(status->text() == "White to play - Opponent passed");
    press(Qt::Key_P);
    waitForStatus("White wins by 6.5 points");
    play();
    press(Qt::Key_P);
    assert(status->text() == "White wins by 6.5 points");
    press(QKeySequence::Undo);
    waitForStatus("White to play - Opponent passed");
    assert(window.focusWidget() == board);
    confirm(restart, QMessageBox::No);
    assert(status->text() == "White to play - Opponent passed");
    confirm(restart, QMessageBox::Yes);
    waitForStatus("Black to play");
    confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Yes);
    assert(status->text() == "Black resigned");
    play();
    assert(status->text() == "Black resigned");
    press(restart);
    waitForStatus("Black to play");
    press(Qt::Key_P);
    waitForStatus("White to play - Opponent passed");
  }

  void checkGomokuActions() {
    press(Qt::Key_C);
    assert(coordinates->isChecked());
    newGame({"Gomoku", "One player, Black"});
    assert(coordinates->isChecked());
    coordinates->click();
    assert(!coordinates->isChecked());
    press(Qt::Key_P);
    assert(status->text() == "Black to play");
    QPushButton *resign = nullptr;
    for (auto button : window.findChildren<QPushButton *>())
      if (button->text() == "Resign")
        resign = button;
    assert(resign && !resign->isHidden() && resign->isEnabled());
    resign->setFocus();
    confirm(Qt::CTRL | Qt::Key_R, QMessageBox::No);
    assert(status->text() == "Black to play");
    assert(window.focusWidget() == board);
    play();
    assert(status->text().contains("Thinking"));
    assert(!resign->isEnabled());
    press(QKeySequence::Undo);
    waitPastReplyDelay();
    assert(status->text() == "Black to play");
    assert(resign->isEnabled());
    press(Qt::Key_C);
    play();
    assert(status->text().contains("Thinking"));
    confirm(restart, QMessageBox::Yes);
    waitPastReplyDelay();
    assert(coordinates->isChecked() && window.focusWidget() == board);
    assert(status->text() == "Black to play");
    play();
    assert(status->text().contains("Thinking"));
    press(QKeySequence::Undo);
    confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Yes);
    assert(status->text() == "Black resigned" && !resign->isEnabled());
    press(restart);
    assert(status->text() == "Black to play" && resign->isEnabled());
  }

  void checkGameSwitchAndUndo() {
    window.show();
    QApplication::processEvents();
    assert(coordinates && coordinates->isVisible() &&
           !coordinates->isChecked());
    for (auto button : window.findChildren<QAbstractButton *>()) {
      auto shortcut = button->findChild<QShortcut *>();
      assert(shortcut && !shortcut->autoRepeat());
      assert(button->toolTip().contains(
          shortcut->key().toString(QKeySequence::NativeText)));
    }
    if (!QStandardPaths::findExecutable("gnugo").isEmpty()) {
      checkGoActions();
      checkScoreMarks();
    }
    checkGomokuActions();
  }
};

static void checkLocalResignation() {
  GomokuGame game;
  QString status;
  game.positionChanged = [](Position) {};
  game.status = [&](QString message) { status = message; };
  game.start({}, Stone::Empty);
  game.undo();
  assert(!game.inProgress() && status == "Black to play");
  game.play({7, 7});
  assert(game.inProgress());
  game.resign();
  assert(!game.canUndo() && !game.canResign());
  assert(!game.inProgress());
  game.resign();
  game.undo();
  game.play({8, 7});
  assert(status == "White resigned");
  game.start({}, Stone::Empty);
  assert(game.canResign() && status == "Black to play");
}

static void checkRejectedMoves() {
  GomokuGame game;
  QString status;
  int updates = 0;
  game.positionChanged = [&](Position) { ++updates; };
  game.status = [&](QString message) { status = message; };
  game.start({15, Overlines::Forbidden}, Stone::Empty);
  for (int x : {0, 1, 2, 4, 5}) {
    game.play({x, 0});
    game.play({x, 1});
  }
  const int before = updates;
  game.play({0, 15});
  assert(status == "Black to play");
  game.play({0, 0});
  assert(status == "Occupied - Try another point");
  game.play({3, 0});
  assert(status == "More than five - Try another point");
  assert(updates == before && game.turn() == Stone::Black);
  game.play({3, 2});
  assert(updates == before + 1 && status == "White to play");
}

static void checkLocalDraw() {
  GomokuGame game;
  QString status;
  game.positionChanged = [](Position) {};
  game.status = [&](QString message) { status = message; };
  GomokuSettings settings;
  game.start(settings, Stone::Empty);
  for (auto move : drawMoves(settings.size))
    game.play(move);
  assert(status == "Draw" && !game.inProgress() && !game.canResign());
  game.undo();
  assert(status == "Black to play" && game.inProgress());
}

static void checkRestartDuringReply() {
  GomokuGame game;
  Position board;
  game.positionChanged = [&](Position p) { board = std::move(p); };
  game.status = [](QString) {};
  game.start({}, Stone::White);
  game.play({7, 7});
  assert(board.black.size() == 1);
  game.play({8, 7});
  game.resign();
  assert(board.white.empty() && game.inProgress() && !game.canResign());
  game.start({}, Stone::Empty);
  waitPastReplyDelay();
  assert(board.black.empty() && board.white.empty() && !game.canUndo());
}

static void checkUndoAfterWin() {
  GomokuGame game;
  Position board;
  QString status;
  game.positionChanged = [&](Position p) { board = std::move(p); };
  game.status = [&](QString message) { status = message; };
  game.start({}, Stone::Empty);
  for (int x = 0; x < 4; ++x) {
    game.play({x, 0});
    game.play({x, 1});
  }
  game.play({4, 0});
  assert(!board.winningLine.isNull() && game.canUndo());
  assert(!game.canResign());
  game.play({4, 1});
  assert(status == "Black wins");
  game.undo();
  assert(board.winningLine.isNull() && board.lastMove == QPoint(3, 1));
  game.play({5, 0});
  assert(board.black.contains(QPoint(5, 0)) &&
         !board.black.contains(QPoint(4, 0)));
}

static void checkComputerOpeningAndUndo() {
  GomokuGame game;
  Position board;
  QEventLoop loop;
  game.positionChanged = [&](Position position) {
    board = position;
    loop.quit();
  };
  game.status = [](QString) {};
  game.start({}, Stone::Black);
  waitForReply(loop);
  assert(board.black.size() == 1 && !game.canUndo());
  const auto opening = board.lastMove;
  game.play({0, 0});
  waitForReply(loop);
  assert(board.black.size() == 2 && board.white.size() == 1 && game.canUndo());
  game.undo();
  assert(board.black.size() == 1 && board.white.empty() &&
         board.lastMove == opening);
  assert(!game.canUndo());
}

int main(int argc, char **argv) {
  QApplication app(argc, argv);
  checkBoardCoordinates();
  checkBoardPreview();
  checkBoardIndicators();
  checkRuleChanges();
  checkLocalResignation();
  checkRejectedMoves();
  checkLocalDraw();
  checkRestartDuringReply();
  checkUndoAfterWin();
  checkComputerOpeningAndUndo();
  // Qt's offscreen plugin cannot propagate dialog size changes.
  static QtMessageHandler previous;
  const bool offscreen = QApplication::platformName() == "offscreen";
  if (offscreen)
    previous = qInstallMessageHandler([](QtMsgType type,
                                         const QMessageLogContext &context,
                                         const QString &message) {
      if (type != QtWarningMsg ||
          message != "This plugin does not support propagateSizeHints()")
        previous(type, context, message);
    });
  checkFooterLayout();
  checkGomokuFallback();
  WindowTest{}.checkGameSwitchAndUndo();
  if (offscreen)
    qInstallMessageHandler(previous);
}
