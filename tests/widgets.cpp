#include "mainwindow.h"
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
  auto click = [&](QPointF point) {
    QMouseEvent event(QEvent::MouseButtonPress, point, point, Qt::LeftButton,
                      Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(&board, &event);
  };
  click({8, 24}); // Row label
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
  auto press = [&](Qt::Key key) {
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
    QApplication::sendEvent(&board, &event);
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
  hover({24, 24});
  assert(render() == outlined);
  hover({8, 24});
  assert(render() == occupied);
  hover({160, 160});
  assert(render() != occupied);
  QPoint move = noPoint;
  board.play = [&](QPoint point) { move = point; };
  press(Qt::Key_Space);
  assert(move == QPoint(9, 9));
  press(Qt::Key_Left);
  press(Qt::Key_Home);
  press(Qt::Key_Return);
  assert(move == QPoint(9, 9));
  hover({160, 160});
  QEvent leave(QEvent::Leave);
  QApplication::sendEvent(&board, &leave);
  assert(render() == occupied);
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

static void checkGomokuFallback() {
  const auto path = qgetenv("PATH");
  qputenv("PATH", "/nonexistent");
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
  qputenv("PATH", path);
  if (!QStandardPaths::findExecutable("gnugo").isEmpty())
    checkDialog(true);
}

static void checkGameSwitchAndUndo() {
  MainWindow window;
  auto status = window.findChild<QLabel *>();
  auto board = window.layout()->itemAt(0)->widget();
  auto press = [&](QKeySequence shortcut, bool repeat = false) {
    auto key = shortcut[0];
    QKeyEvent event(QEvent::KeyPress, key.key(), key.keyboardModifiers(), {},
                    repeat);
    QApplication::sendEvent(&window, &event);
  };
  const QKeySequence restart = Qt::CTRL | Qt::SHIFT | Qt::Key_N;
  auto confirm = [&](QKeySequence shortcut,
                     QMessageBox::StandardButton answer) {
    QTimer::singleShot(0, [answer] {
      auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
      assert(box);
      box->button(answer)->click();
    });
    press(shortcut);
    window.activateWindow();
    QApplication::processEvents();
  };
  window.show();
  QApplication::processEvents();
  auto coordinates = window.findChild<QCheckBox *>();
  assert(coordinates && coordinates->isVisible() && !coordinates->isChecked());
  for (auto button : window.findChildren<QAbstractButton *>()) {
    auto shortcut = button->findChild<QShortcut *>();
    assert(shortcut && !shortcut->autoRepeat());
    assert(button->toolTip().contains(
        shortcut->key().toString(QKeySequence::NativeText)));
  }
  if (!QStandardPaths::findExecutable("gnugo").isEmpty()) {
    assert(window.windowTitle() == "QtGo — Go");
    QTimer::singleShot(0, [] {
      auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      assert(dialog);
      selectOption(*dialog, "Two players");
      dialog->accept();
    });
    press(QKeySequence::New);
    window.activateWindow();
    QApplication::processEvents();
    auto waitForStatus = [&](const QString &expected) {
      QTimer timeout;
      timeout.setSingleShot(true);
      timeout.start(15000);
      while (timeout.isActive() && status->text() != expected)
        QApplication::processEvents(QEventLoop::WaitForMoreEvents);
      assert(status->text() == expected);
    };
    waitForStatus("Black to play");
    coordinates->setFocus();
    press(Qt::Key_P);
    assert(window.focusWidget() == board);
    waitForStatus("White to play - Opponent passed");
    press(Qt::Key_P, true);
    assert(status->text() == "White to play - Opponent passed");
    confirm(restart, QMessageBox::No);
    assert(status->text() == "White to play - Opponent passed");
    confirm(restart, QMessageBox::Yes);
    waitForStatus("Black to play");
    press(Qt::Key_P);
    waitForStatus("White to play - Opponent passed");
  }
  press(Qt::Key_C);
  assert(coordinates->isChecked());
  QTimer::singleShot(0, [] {
    auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
    assert(dialog);
    selectOption(*dialog, "Gomoku");
    selectOption(*dialog, "One player, Black");
    dialog->accept();
  });
  press(QKeySequence::New);
  window.activateWindow();
  QApplication::processEvents();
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
  QKeyEvent play(QEvent::KeyPress, Qt::Key_Space, Qt::NoModifier);
  QApplication::sendEvent(board, &play);
  assert(status->text().contains("Thinking"));
  assert(!resign->isEnabled());
  press(QKeySequence::Undo);
  waitPastReplyDelay();
  assert(status->text() == "Black to play");
  assert(resign->isEnabled());
  press(Qt::Key_C);
  QApplication::sendEvent(board, &play);
  assert(status->text().contains("Thinking"));
  confirm(restart, QMessageBox::Yes);
  waitPastReplyDelay();
  assert(coordinates->isChecked() && window.focusWidget() == board);
  assert(status->text() == "Black to play");
  QApplication::sendEvent(board, &play);
  assert(status->text().contains("Thinking"));
  press(QKeySequence::Undo);
  confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Yes);
  assert(status->text() == "Black resigned" && !resign->isEnabled());
  press(restart);
  assert(status->text() == "Black to play" && resign->isEnabled());
}

static void checkLocalResignation() {
  GomokuGame game;
  QString status;
  game.positionChanged = [](Position) {};
  game.status = [&](QString message) { status = message; };
  game.start({}, Stone::Empty);
  game.play({7, 7});
  game.resign();
  assert(!game.canUndo() && !game.canResign());
  game.undo();
  game.play({8, 7});
  assert(status == "White resigned");
  game.start({}, Stone::Empty);
  assert(game.canResign() && status == "Black to play");
}

static void checkRestartDuringReply() {
  GomokuGame game;
  Position board;
  game.positionChanged = [&](Position p) { board = std::move(p); };
  game.status = [](QString) {};
  game.start({}, Stone::White);
  game.play({7, 7});
  assert(board.black.size() == 1);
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
  auto waitForMove = [&] {
    QTimer timeout;
    QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
    timeout.start(5000);
    loop.exec();
    assert(timeout.isActive());
  };
  game.start({}, Stone::Black);
  waitForMove();
  assert(board.black.size() == 1 && !game.canUndo());
  const auto opening = board.lastMove;
  game.play({0, 0});
  waitForMove();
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
  checkRuleChanges();
  checkLocalResignation();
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
  checkGomokuFallback();
  checkGameSwitchAndUndo();
  if (offscreen)
    qInstallMessageHandler(previous);
}
