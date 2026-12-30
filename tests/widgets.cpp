#include "about_dialog.hpp"
#include "fake_gnugo.hpp"
#include "helpers.hpp"
#include "mainwindow.hpp"
#include "sgf_dialog.hpp"
#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTextBrowser>
#include <QTimer>
#include <algorithm>
#include <cassert>
#include <sys/stat.h>

static void selectOption(QWidget &dialog, const QString &text) {
  for (auto box : dialog.findChildren<QComboBox *>()) {
    if (!box->isHidden() && box->findText(text) >= 0) {
      box->setCurrentText(text);
      box->activated(box->currentIndex());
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
  assert(render() == outlined);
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
  press(Qt::Key_Right);
  const auto keyboard = render();
  hover({160, 160});
  assert(render() != keyboard);
  QEvent leave(QEvent::Leave);
  QApplication::sendEvent(&board, &leave);
  assert(render() == keyboard);
  press(Qt::Key_Space);
  assert(move == QPoint(10, 9));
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
  position.lastMove = Move::place({4, 4});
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

static void checkHistoryFollowsLatestMove() {
  GameHistory game;
  HistoryDialog dialog(nullptr, game, {});
  auto list = dialog.findChild<QListWidget *>();
  assert(list && list->currentRow() == 0);

  Position board;
  board.lastMove = Move::place({3, 15});
  board.black.append(board.lastMove.point);
  game.setPositionAt(1, board);
  dialog.refresh();
  assert(list->currentRow() == 1 &&
         list->currentItem()->text() == "1. Black D4");
  const auto labels = dialog.findChildren<QLabel *>();
  assert(std::none_of(labels.begin(), labels.end(), [](const QLabel *label) {
    return label->text().contains("wins");
  }));

  board.lastMove = resignMove;
  game.setPositionAt(2, board);
  game.result = GameResult::resignation(Stone::Black);
  dialog.refresh();
  assert(list->count() == 3 && list->currentRow() == 2);
  assert(list->currentItem()->text() == "2. White Resign");
  assert(std::any_of(labels.begin(), labels.end(), [](const QLabel *label) {
    return label->text() == "Black wins by resignation";
  }));
  // A save started before the reply should not claim the final game was saved.
  dialog.gameSaved(false);
  const auto notice =
      std::find_if(labels.begin(), labels.end(), [](const QLabel *label) {
        return label->text() == "Saved before the latest change";
      });
  assert(notice != labels.end());
  dialog.refresh();
  assert((*notice)->text().isEmpty());
  assert(list->count() == 3 && list->currentRow() == 2);
}

static void checkSgfSaveLimit() {
  QTemporaryDir directory;
  assert(directory.isValid());
  const auto path = directory.filePath("limit.sgf");
  GameHistory game;
  game.positions.resize(SavedGame::maxMoves + 1); // Includes the opening.
  const GameRecord record(game, {});
  const auto expected = record.sgf().toUtf8();
  QTimer::singleShot(0, [&] {
    auto dialog =
        qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
    assert(dialog);
    // A reply while the picker is open must not change the saved snapshot.
    Position resignation;
    resignation.lastMove = resignMove;
    game.setPositionAt(SavedGame::maxMoves + 1, resignation);
    game.result = GameResult::resignation(Stone::White);
    dialog->setFocus();
    dialog->selectFile(path);
    static_cast<QDialog *>(dialog)->accept();
  });
  assert(saveSgf(nullptr, record));
  QFile saved(path);
  assert(saved.open(QIODevice::ReadOnly) && saved.readAll() == expected);

  auto checkLimit = [&](const QString &message) {
    bool warned = false;
    QTimer::singleShot(0, [&] {
      auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
      assert(box && box->icon() == QMessageBox::Warning &&
             box->text().contains(message));
      warned = true;
      box->accept();
    });
    assert(!saveSgf(nullptr, record) && warned);
  };
  checkLimit("1000 moves");
  game = {};
  game.result = parseGoScore(QString(SavedGame::maxBytes / 2, u'é'));
  checkLimit("1 MiB");
}

static void checkSgfFileFailures() {
  QTemporaryDir directory;
  assert(directory.isValid());
  const auto path = directory.filePath("game.sgf");
  QFile missing(path);
  assert(!openSgf(missing) && !missing.isOpen());
  assert(!isRegularFile(-1));
  // QFile must keep its original handle when it rejects a second open.
  {
    QFile existing(directory.filePath("existing.sgf"));
    assert(existing.open(QIODevice::ReadWrite));
    const int handle = existing.handle();
    assert(!openSgf(existing));
    assert(existing.isOpen() && existing.handle() == handle);
  }
  const QByteArray data = "(;GM[1]SZ[19])";
  struct ShortWrite : QSaveFile {
    using QSaveFile::QSaveFile;
    qint64 writeData(const char *bytes, qint64 size) override {
      return QSaveFile::writeData(bytes, size - 1);
    }
  };
  {
    ShortWrite partial(path);
    assert(!writeSgf(partial, data));
  }
  assert(!QFile::exists(path));

  // The temporary file is writable, but a directory blocks the final rename.
  QSaveFile blocked(path);
  QObject::connect(&blocked, &QSaveFile::aboutToClose,
                   [&] { assert(QDir().mkdir(path)); });
  assert(!writeSgf(blocked, data));
  assert(QDir(path).exists());
}

static void checkRuleChanges() {
  Settings saved;
  saved.go.ko = "--no-ko";
  saved.go.setKomi(3.5);
  NewGameDialog dialog(nullptr, saved, true);
  auto komi = dialog.findChild<QDoubleSpinBox *>();
  assert(komi->value() == 3.5 && dialog.collectSettings().go.ko == "--no-ko");
  selectOption(dialog, "Japanese");
  assert(komi->value() == 6.5 &&
         dialog.collectSettings().go.ko == "--simple-ko");
  dialog.findChild<QToolButton *>()->click();
  selectOption(dialog, "Situational superko");
  komi->setValue(5.5);
  selectOption(dialog, "2 black stones");
  komi->setValue(1.5);
  selectOption(dialog, "None");
  assert(komi->value() == 5.5);
  selectOption(dialog, "3 black stones");
  assert(komi->value() == 1.5);
  assert(dialog.collectSettings().go.ko == "--situational-superko");
  selectOption(dialog, "Chinese");
  assert(komi->value() == 0.5);
  assert(dialog.collectSettings().go.ko == "--positional-superko");
  selectOption(dialog, "Disabled");
  komi->setValue(4.5);
  selectOption(dialog, "Chinese");
  assert(komi->value() == 0.5);
  assert(dialog.collectSettings().go.ko == "--positional-superko");
  selectOption(dialog, "None");
  assert(komi->value() == 7.5);
  selectOption(dialog, "Japanese");
  assert(komi->value() == 6.5);
  selectOption(dialog, "3 black stones");
  auto settings = dialog.collectSettings();
  assert(settings.go.komi() == 0.5);
  assert(settings.go.ko == "--simple-ko");
}

template <class Control = QSpinBox>
static Control *setupControl(NewGameDialog &dialog, const QString &label) {
  for (auto field : dialog.findChildren<QLabel *>())
    if (field->text() == label)
      return qobject_cast<Control *>(field->buddy());
  qFatal("Missing setup control: %s", qPrintable(label));
}

static void checkSetupSections() {
  NewGameDialog dialog(nullptr, {}, true);
  dialog.show();
  QApplication::processEvents();
  auto sections = dialog.findChildren<QToolButton *>();
  assert(sections.size() == 2);
  auto advanced = sections.first();
  auto about = sections.last();
  auto komi = dialog.findChild<QDoubleSpinBox *>();
  auto level = setupControl(dialog, "GNU Go level");
  auto gomokuLevel = setupControl<QComboBox>(dialog, "Gomoku level");
  assert(level->isVisible() && gomokuLevel->isHidden());
  auto neverResign = dialog.findChild<QCheckBox *>();
  auto visibleText = [&](const QString &text) {
    for (auto label : dialog.findChildren<QLabel *>())
      if (label->isVisible() && label->text().contains(text))
        return true;
    return false;
  };
  auto toggle = [](QToolButton *button) {
    button->setFocus();
    for (auto type : {QEvent::KeyPress, QEvent::KeyRelease}) {
      QKeyEvent key(type, Qt::Key_Space, Qt::NoModifier);
      QApplication::sendEvent(button, &key);
    }
    assert(button->hasFocus());
  };
  assert(advanced->text() == "Advanced rules" &&
         about->text() == "About these rules");
  assert(!komi->isVisible() && visibleText("Ko: Simple"));
  assert(!visibleText("Japanese rules"));
  toggle(advanced);
  assert(komi->isVisible() && !visibleText("Ko: Simple"));
  selectOption(dialog, "Situational superko");
  komi->setValue(4.5);
  toggle(advanced);
  assert(visibleText("Situational superko") && visibleText(komi->text()));
  assert(dialog.collectSettings().go.komi() == 4.5);
  toggle(about);
  assert(visibleText("Japanese rules"));
  assert(visibleText("same player to move"));
  selectOption(dialog, "Chinese");
  assert(visibleText("Chinese rules") && visibleText("Positional superko"));
  assert(visibleText("any earlier board position"));
  selectOption(dialog, "2 black stones");
  assert(visibleText(komi->text()) && visibleText("White plays first"));
  toggle(about);
  assert(!visibleText("Chinese rules"));
  level->setValue(8);
  neverResign->click();
  selectOption(dialog, "Two players");
  assert(level->isHidden() && neverResign->isHidden() &&
         !visibleText("Computer"));
  selectOption(dialog, "Gomoku");
  assert(advanced->isHidden() && about->isHidden() &&
         visibleText("exactly five"));
  assert(gomokuLevel->isHidden() && !visibleText("Computer"));
  selectOption(dialog, "One player, White");
  assert(level->isHidden() && neverResign->isHidden());
  assert(gomokuLevel->isVisible() && !visibleText("Computer"));
  assert(gomokuLevel->count() == 5 && gomokuLevel->currentText() == "Normal");
  assert(gomokuLevel->itemText(0) == "Beginner" &&
         gomokuLevel->itemText(4) == "Expert");
  gomokuLevel->setFocus();
  QKeyEvent down(QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier);
  QApplication::sendEvent(dialog.focusWidget(), &down);
  assert(dialog.collectSettings().gomoku.level == GomokuLevel::Hard);
  selectOption(dialog, "Go");
  assert(gomokuLevel->isHidden());
  assert(level->isVisible() && level->value() == 8);
  assert(neverResign->isVisible() && neverResign->isChecked());
  selectOption(dialog, "Gomoku");
  assert(gomokuLevel->currentText() == "Hard" &&
         dialog.collectSettings().go.level == 8);
}

static void checkScrollableSetup() {
  NewGameDialog dialog(nullptr, {}, true);
  auto font = dialog.font();
  font.setPointSize(16);
  dialog.setFont(font);
  dialog.show();
  for (auto section : dialog.findChildren<QToolButton *>())
    section->click();
  auto buttons = dialog.findChild<QDialogButtonBox *>();
  assert(buttons->standardButtons() ==
         (QDialogButtonBox::Ok | QDialogButtonBox::Cancel));
  QApplication::processEvents();
  const auto available = dialog.screen()->availableGeometry();
  assert(dialog.frameGeometry().height() <= available.height());
  assert(dialog.frameGeometry().bottom() <= available.bottom());
  auto scroll = dialog.findChild<QScrollArea *>();
  assert(scroll && !scroll->isAncestorOf(buttons));
  // Exercise scrolling even on a tall screen.
  dialog.resize(dialog.width(), 400);
  QApplication::processEvents();
  assert(scroll->verticalScrollBar()->maximum() > 0);
  const auto controls = buttons->geometry();
  assert(dialog.rect().contains(controls) && buttons->isVisible());
  scroll->verticalScrollBar()->setValue(0);
  auto last = dialog.findChild<QCheckBox *>();
  setupControl(dialog, "GNU Go level")->setFocus();
  QKeyEvent tab(QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier);
  QApplication::sendEvent(dialog.focusWidget(), &tab);
  QApplication::processEvents();
  assert(last->hasFocus() && scroll->verticalScrollBar()->value() > 0);
  assert(buttons->geometry() == controls);
}

static void checkNewGameButtonOrder() {
  for (bool goAvailable : {true, false}) {
    NewGameDialog dialog(nullptr, {}, goAvailable);
    dialog.show();
    QApplication::processEvents();
    auto box = dialog.findChild<QDialogButtonBox *>();
    assert(box->button(QDialogButtonBox::Ok)->isDefault());
    auto buttons = box->buttons();
    std::sort(buttons.begin(), buttons.end(), [box](auto a, auto b) {
      return box->isRightToLeft() ? a->x() > b->x() : a->x() < b->x();
    });

    auto tab = [&](Qt::KeyboardModifiers modifiers) {
      QKeyEvent key(QEvent::KeyPress, Qt::Key_Tab, modifiers);
      QApplication::sendEvent(dialog.focusWidget(), &key);
    };
    QWidget *lastSetting = dialog.findChild<QCheckBox *>();
    if (goAvailable) {
      lastSetting->setFocus();
    } else {
      auto level = setupControl<QComboBox>(dialog, "Gomoku level");
      lastSetting = setupControl<QComboBox>(dialog, "Variant");
      assert(level->geometry().bottom() < lastSetting->y());
      level->setFocus();
      tab(Qt::NoModifier);
      assert(dialog.focusWidget() == lastSetting);
    }
    for (auto button : buttons) {
      tab(Qt::NoModifier);
      assert(dialog.focusWidget() == button);
    }
    for (auto it = buttons.crbegin(); it != buttons.crend(); ++it) {
      assert(dialog.focusWidget() == *it);
      tab(Qt::ShiftModifier);
    }
    assert(dialog.focusWidget() == lastSetting);
  }
}

static QAction *menuCommand(QWidget &window, QKeySequence key) {
  for (auto action : window.findChildren<QAction *>())
    if (action->shortcut() == key)
      return action;
  qFatal("Missing menu command: %s", qPrintable(key.toString()));
}

static QPushButton *mainButton(QWidget &window, const QString &name) {
  for (auto button : window.findChildren<QPushButton *>())
    if (button->text() == name)
      return button;
  qFatal("Missing button: %s", qPrintable(name));
}

static QString copySystemReport(QPushButton *copy) {
  QApplication::clipboard()->clear();
  copy->click();
  QTimer timeout;
  timeout.setSingleShot(true);
  timeout.start(5000);
  while (copy->text() != "Copied!" && timeout.isActive())
    QApplication::processEvents(QEventLoop::WaitForMoreEvents);
  assert(copy->text() == "Copied!");
  return QApplication::clipboard()->text();
}

static void checkGnuGoVersionProbe() {
  QTemporaryDir directory;
  assert(directory.isValid());
  ScopedPath path(QFile::encodeName(directory.path()));
  auto check = [&](const QByteArray &script, const QString &expected) {
    QFile engine(directory.filePath("gnugo"));
    if (!engine.open(QIODevice::WriteOnly) ||
        engine.write(script) != script.size() ||
        !engine.setPermissions(QFile::ReadOwner | QFile::WriteOwner |
                               QFile::ExeOwner))
      qFatal("Cannot create test engine: %s", qPrintable(engine.errorString()));
    engine.close();

    AboutDialog dialog(nullptr);
    const auto report =
        copySystemReport(mainButton(dialog, "Copy system info"));
    assert(report.endsWith("GNU Go version: " + expected));
    assert(!report.contains("/private"));
  };

  check("#!/bin/sh\n[ \"$1\" = --version ] || exit 1\necho 'GNU Go "
        "3.8.1'\necho /private\n",
        "3.8.1");
  check("#!/bin/sh\necho 'GNU Go 3.8 /private'\n", "Unavailable");
  check("#!/bin/sh\necho 'GNU Go 3.8'\nexit 1\n", "Unavailable");
  check("#!/nonexistent/qtgo-interpreter\n", "Unavailable");
  // Block on the open input pipe until the dialog's timeout kills the probe.
  check("#!/bin/sh\nread -r unused\n", "Unavailable");
}

static void checkAboutDialog() {
  AboutDialog dialog(nullptr);
  const auto labels = dialog.findChildren<QLabel *>();
  assert(labels.size() == 4 && !labels.first()->pixmap().isNull());
  auto info = labels.at(1);
  assert(info->alignment() == Qt::AlignCenter);
  assert(info->text().contains("Go and Gomoku"));
  assert(info->text().contains("QtGo version: " QTGO_VERSION));
  assert(info->text().contains("License: ISC"));
  assert(info->text().contains(QString("Qt version: %1").arg(qVersion())));
  auto checkLink = [](QLabel *link, const QString &href,
                      const QString &copyLabel, const QString &address) {
    assert(link->openExternalLinks() && link->text().contains(href));
    assert(link->contextMenuPolicy() == Qt::ActionsContextMenu);
    assert(link->actions().size() == 1);
    auto copy = link->actions().first();
    assert(copy->isEnabled() && copy->text() == copyLabel);
    copy->trigger();
    assert(QApplication::clipboard()->text() == address);
  };
  checkLink(labels.at(2),
            "<a href='https://github.com/nirogu/qtgo'>QtGo on GitHub</a>",
            "Copy repository URL", "https://github.com/nirogu/qtgo");
  checkLink(labels.last(),
            "<a href='mailto:code@nicolasrojas.me'>Nicolas Rojas</a>",
            "Copy email address", "code@nicolasrojas.me");
  dialog.adjustSize();
  auto copy = mainButton(dialog, "Copy system info");
  auto ok = mainButton(dialog, "OK");
  assert(copy->geometry().center().y() == ok->geometry().center().y());
  assert(copy->geometry().right() < ok->geometry().left());
  assert(ok->isDefault());
  const auto report = copySystemReport(copy);
  assert(report.startsWith("QtGo version: " QTGO_VERSION "\n"));
  assert(report.contains(QString("Qt version: %1").arg(qVersion())));
  assert(report.contains("Operating system: " + QSysInfo::prettyProductName()));
  assert(
      report.contains("Architecture: " + QSysInfo::currentCpuArchitecture()));
  assert(report.contains("Display platform: " + QApplication::platformName()));
  if (!QStandardPaths::findExecutable("gnugo").isEmpty())
    assert(report.contains(QRegularExpression(R"(GNU Go version: [0-9.]+$)")));
  QTimer timeout;
  timeout.setSingleShot(true);
  timeout.start(4000);
  while (!copy->isEnabled() && timeout.isActive())
    QApplication::processEvents(QEventLoop::WaitForMoreEvents);
  assert(copy->isEnabled() && copy->text() == "Copy system info");
  ScopedPath missing("/nonexistent");
  copy->click();
  assert(
      QApplication::clipboard()->text().endsWith("GNU Go version: Not found"));
}

static void checkFooterLayout(QSettings &store) {
  MainWindow window(store);
  window.show();
  auto status = window.findChild<QLabel *>();
  auto history = mainButton(window, "History");
  window.resize(window.minimumSizeHint().width(), 730);
  QApplication::processEvents();
  assert(status->geometry().bottom() < history->geometry().top());
  window.resize(window.width() + 1000, 730);
  QApplication::processEvents();
  if (window.isRightToLeft())
    assert(history->geometry().right() < status->geometry().left());
  else
    assert(status->geometry().right() < history->geometry().left());
}

static void answerPrompt(QMessageBox::StandardButton answer) {
  if (answer == QMessageBox::NoButton)
    return;
  QTimer::singleShot(0, [answer] {
    auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
    if (!box || !box->button(answer))
      qFatal("Expected button %d, got %s", int(answer),
             box ? qPrintable(box->text()) : "no prompt");
    if (box->windowTitle() == "Resign" && box->button(QMessageBox::Save)) {
      assert(box->button(QMessageBox::Save)->text() == "Save and resign");
      assert(box->button(QMessageBox::Discard)->text() ==
             "Resign without saving");
    }
    if (answer == QMessageBox::Yes || answer == QMessageBox::No)
      assert(box->defaultButton() == box->button(QMessageBox::No));
    else if (answer != QMessageBox::Ok) {
      assert(box->standardButtons() ==
             (QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel));
      assert(box->defaultButton() == box->button(QMessageBox::Cancel));
    }
    box->button(answer)->click();
  });
}

static void checkGomokuFallback(QSettings &store) {
  ScopedPath missing("/nonexistent");
  store.setValue("game", "go");
  MainWindow window(store);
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
    menuCommand(window, QKeySequence::New)->trigger();
  };
  checkDialog(false);
  missing.restore();
  if (!QStandardPaths::findExecutable("gnugo").isEmpty())
    checkDialog(true);
  answerPrompt(QMessageBox::Discard);
  assert(window.close());
  assert(store.value("game") == "go");
}

struct WindowTest {
  explicit WindowTest(QSettings &store) : window(store) {
    window.show();
    QApplication::processEvents();
  }

  MainWindow window;
  QLabel *status = window.findChild<QLabel *>();
  QWidget *board = window.layout()->itemAt(0)->widget();
  QAction *coordinates = menuCommand(window, Qt::Key_C);
  QPushButton *history = mainButton(window, "History");
  const QKeySequence restart = Qt::CTRL | Qt::SHIFT | Qt::Key_N;

  void press(QKeySequence shortcut, bool repeat = false) {
    auto key = shortcut[0];
    QKeyEvent event(QEvent::KeyPress, key.key(), key.keyboardModifiers(), {},
                    repeat);
    auto modal = QApplication::activeModalWidget();
    QApplication::sendEvent(modal ? modal : &window, &event);
  }

  void boardKey(Qt::Key key) {
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
    QApplication::sendEvent(board, &event);
  }

  void play() { boardKey(Qt::Key_Space); }

  void confirm(QKeySequence shortcut, QMessageBox::StandardButton answer) {
    answerPrompt(answer);
    press(shortcut);
    window.activateWindow();
    QApplication::processEvents();
  }

  void newGame(const QStringList &options,
               QMessageBox::StandardButton answer = QMessageBox::NoButton) {
    QTimer::singleShot(0, [options, answer] {
      auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      assert(dialog);
      for (const auto &option : options)
        selectOption(*dialog, option);
      dialog->accept();
      answerPrompt(answer);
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

  bool showsLabel(const QString &prefix) const {
    const auto labels = window.findChildren<QLabel *>();
    return std::ranges::any_of(labels, [&](const QLabel *label) {
      return label->isVisible() && label->text().startsWith(prefix);
    });
  }

  void scoreGoGame() {
    newGame({"Go", "Two players", "9"});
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

  void reviewGame(const std::function<void(QDialog &, QListWidget &)> &check) {
    bool opened = false;
    QTimer::singleShot(0, [&] {
      auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      assert(dialog && dialog->windowTitle() == "Move history");
      auto list = dialog->findChild<QListWidget *>();
      assert(list && dialog->focusWidget() == list);
      opened = true;
      dialog->activateWindow();
      QApplication::processEvents();
      check(*dialog, *list);
      if (dialog->isVisible())
        dialog->reject();
    });
    press(Qt::CTRL | Qt::Key_H);
    window.activateWindow();
    QApplication::processEvents();
    assert(opened && window.focusWidget() == board);
  }

  void resumeFrom(int move,
                  QMessageBox::StandardButton answer = QMessageBox::Yes) {
    reviewGame([=](QDialog &dialog, QListWidget &list) {
      list.setCurrentRow(move);
      // Reach the action from the list using only the keyboard.
      QPushButton *button = nullptr;
      do {
        QKeyEvent tab(QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier);
        QApplication::sendEvent(dialog.focusWidget(), &tab);
        assert(dialog.focusWidget() != &list);
        button = qobject_cast<QPushButton *>(dialog.focusWidget());
      } while (!button || button->text() != "Resume from here");

      QTimer::singleShot(0, [=] {
        auto box =
            qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        assert(box && box->defaultButton() == box->button(QMessageBox::No));
        assert(box->text().contains(move ? QString("move %1?").arg(move)
                                         : QString("starting position?")));
        box->button(answer)->click();
      });
      for (auto type : {QEvent::KeyPress, QEvent::KeyRelease}) {
        QKeyEvent space(type, Qt::Key_Space, Qt::NoModifier);
        QApplication::sendEvent(button, &space);
      }
      assert(dialog.isVisible() == (answer == QMessageBox::No));
      assert(list.currentRow() == move);
    });
  }

  void checkResumeFromHistory() {
    newGame({"Gomoku", "Two players", "19", "Freestyle"});
    play();
    boardKey(Qt::Key_Right);
    play();
    confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Discard);
    resumeFrom(2, QMessageBox::No);
    assert(status->text() == "White wins by resignation");
    resumeFrom(2);
    assert(status->text() == "Black to play");
    resumeFrom(1);
    assert(status->text() == "White to play");
    play();
    assert(status->text().contains("Occupied"));
    boardKey(Qt::Key_Left);
    play();
    reviewGame([&](QDialog &, QListWidget &list) {
      assert(list.count() == 3);
      press(QKeySequence::Copy);
      assert(QApplication::clipboard()->text() ==
             "Gomoku · 19×19 · Freestyle\nTwo players\n"
             "1. Black K10\n2. White J10\n");
    });
    press(QKeySequence::Undo);
    assert(status->text() == "White to play");
    resumeFrom(0);
    assert(status->text() == "Black to play");
    reviewGame([](QDialog &, QListWidget &list) { assert(list.count() == 1); });

    newGame({"One player, Black", "15"});
    play();
    waitForStatus("Black to play");
    resumeFrom(1);
    waitForStatus("Black to play");
    reviewGame([](QDialog &, QListWidget &list) { assert(list.count() == 3); });
    press(QKeySequence::Undo);
    play();
    assert(status->text().contains("Thinking"));
    resumeFrom(0);
    waitPastReplyDelay();
    reviewGame([](QDialog &, QListWidget &list) { assert(list.count() == 1); });
  }

  void checkHistory() {
    newGame({"Gomoku", "Two players", "Standard"});
    play();
    play(); // Occupied
    boardKey(Qt::Key_Right);
    play();
    reviewGame([](QDialog &dialog, QListWidget &list) {
      assert(list.count() == 3 && list.currentRow() == 2);
      assert(list.item(0)->text() == "Start");
      assert(list.item(1)->text() == "1. Black H8");
      assert(list.item(2)->text() == "2. White J8");
      auto button = [&](const QString &name) -> QPushButton * {
        for (auto b : dialog.findChildren<QPushButton *>())
          if (b->text() == name)
            return b;
        qFatal("Missing history button");
      };
      auto key = [&](Qt::Key code,
                     Qt::KeyboardModifiers modifiers = Qt::NoModifier) {
        QKeyEvent event(QEvent::KeyPress, code, modifiers);
        QApplication::sendEvent(&list, &event);
      };
      auto view = dialog.findChild<QWidget *>("reviewBoard");
      assert(view && !view->isEnabled());
      const auto final = view->grab().toImage();
      assert(!button("Next")->isEnabled() && !button("Last")->isEnabled());
      assert(!button("Resume from here")->isEnabled());
      key(Qt::Key_Up);
      assert(button("Resume from here")->isEnabled());
      assert(list.currentRow() == 1 && view->grab().toImage() != final);
      list.setCurrentRow(-1);
      assert(!button("Resume from here")->isEnabled());
      key(Qt::Key_Home);
      assert(list.currentRow() == 0 && !button("First")->isEnabled());
      assert(!button("Previous")->isEnabled());
      key(Qt::Key_Down);
      assert(list.currentRow() == 1);
      key(Qt::Key_End);
      assert(!button("Resume from here")->isEnabled());
      assert(list.currentRow() == 2 && view->grab().toImage() == final);
      button("Previous")->click();
      assert(list.currentRow() == 1);
      button("Next")->click();
      assert(list.currentRow() == 2);
      button("First")->click();
      assert(list.currentRow() == 0);
      button("Last")->click();
      assert(list.currentRow() == 2);
      list.setCurrentRow(1);
      key(Qt::Key_C, Qt::ControlModifier);
      assert(
          QApplication::clipboard()->text() ==
          "Gomoku · 15×15 · Standard\nTwo players\n1. Black H8\n2. White J8\n");
      button("Close")->click();
    });
    assert(status->text() == "Black to play");
    press(QKeySequence::Undo);
    assert(status->text() == "White to play");
    confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Discard);
    assert(status->text() == "Black wins by resignation" &&
           window.focusWidget() == board);
    reviewGame([](QDialog &, QListWidget &list) {
      assert(list.count() == 3 && list.item(2)->text() == "2. White Resign");
      QKeyEvent copy(QEvent::KeyPress, Qt::Key_C, Qt::ControlModifier);
      QApplication::sendEvent(&list, &copy);
      assert(QApplication::clipboard()->text().endsWith(
          "1. Black H8\n2. White Resign\nBlack wins by resignation\n"));
    });
    press(restart);
    reviewGame([](QDialog &, QListWidget &list) {
      assert(list.count() == 1 && list.currentRow() == 0);
    });
    newGame({"One player, Black"});
    play();
    reviewGame([this](QDialog &, QListWidget &list) {
      assert(list.count() == 2);
      list.setCurrentRow(0);
      waitForStatus("Black to play");
      assert(list.count() == 3 && list.currentRow() == 0);
    });
    assert(status->text() == "Black to play");
  }

  void gameFile(QKeySequence shortcut, const QString &path,
                QMessageBox::StandardButton replace = QMessageBox::NoButton,
                const QString &error = {}) {
    auto owner = QApplication::activeModalWidget();
    if (!owner)
      owner = &window;
    auto expectedFocus = owner == &window ? board : owner->focusWidget();
    bool chosen = false, confirmed = false, warned = false;
    QTimer dialogs;
    QObject::connect(&dialogs, &QTimer::timeout, [&] {
      auto modal = QApplication::activeModalWidget();
      if (auto file = qobject_cast<QFileDialog *>(modal)) {
        assert(!chosen);
        chosen = true;
        assert((file->acceptMode() == QFileDialog::AcceptSave) ==
               (shortcut == QKeySequence::Save));
        if (shortcut == QKeySequence::Save)
          assert(file->windowTitle() == "Save game" &&
                 file->defaultSuffix() == "sgf");
        if (path.isEmpty())
          return file->reject();
        if (QFileInfo(path).isSymbolicLink())
          file->setOption(QFileDialog::DontConfirmOverwrite);
        file->setFocus();
        file->selectFile(path);
        static_cast<QDialog *>(file)->accept();
        // Simulate a destination becoming unavailable after selection.
        if (shortcut == QKeySequence::Save && !error.isEmpty() &&
            !QFile::exists(path))
          assert(QDir().mkdir(path));
      } else if (auto box = qobject_cast<QMessageBox *>(modal)) {
        if (box->icon() == QMessageBox::Question) {
          assert(!confirmed && box->button(replace));
          assert(box->defaultButton() == box->button(QMessageBox::Cancel));
          confirmed = true;
          box->button(replace)->click();
        } else {
          assert(!warned && !error.isEmpty() && box->text().contains(error));
          warned = true;
          box->accept();
        }
      }
    });
    dialogs.start(5);
    press(shortcut);
    dialogs.stop();
    owner->activateWindow();
    QApplication::processEvents();
    assert(chosen && confirmed == (replace != QMessageBox::NoButton) &&
           warned == !error.isEmpty() && owner->focusWidget() == expectedFocus);
  }

  QString checkMatchingSave(const QString &path) {
    const auto historyPath = path + ".history.sgf";
    reviewGame([&](QDialog &dialog, QListWidget &list) {
      // Saving from an earlier move includes the whole game and keeps focus.
      list.setCurrentRow(0);
      gameFile(QKeySequence::Save, historyPath);
      assert(list.currentRow() == 0 && dialog.focusWidget() == &list);
      const auto labels = dialog.findChildren<QLabel *>();
      assert(std::any_of(labels.begin(), labels.end(), [](const QLabel *label) {
        return label->text() == "Game saved";
      }));
    });
    QFile a(path), b(historyPath);
    assert(a.open(QIODevice::ReadOnly) && b.open(QIODevice::ReadOnly));
    assert(a.readAll() == b.readAll());
    return historyPath;
  }

  static void chooseSave(const QString &path,
                         const std::function<void()> &afterSelection = {}) {
    QTimer::singleShot(0, [path, afterSelection] {
      auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
      assert(box && box->button(QMessageBox::Save));
      box->button(QMessageBox::Save)->click();
      QTimer::singleShot(0, [path, afterSelection] {
        auto file =
            qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
        assert(file && file->acceptMode() == QFileDialog::AcceptSave);
        if (path.isEmpty())
          return file->reject();
        file->setOption(QFileDialog::DontConfirmOverwrite);
        file->setFocus();
        file->selectFile(path);
        static_cast<QDialog *>(file)->accept();
        if (afterSelection)
          afterSelection();
      });
    });
  }

  void checkSaveBeforeLeaving(QSettings &store) {
    QTemporaryDir directory;
    assert(directory.isValid());
    newGame({"Gomoku", "Two players", "15"});
    play();
    history->setFocus();
    QTimer::singleShot(0, [] {
      auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
      assert(box && box->defaultButton() == box->button(QMessageBox::Cancel));
      QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
      QApplication::sendEvent(box, &escape);
    });
    assert(!window.close() && window.isVisible() &&
           window.focusWidget() == board);
    assert(!store.contains("geometry"));
    chooseSave({});
    assert(!window.close());
    const auto blocked = directory.filePath("blocked.sgf");
    chooseSave(blocked, [&] {
      assert(QDir().mkdir(blocked));
      answerPrompt(QMessageBox::Ok);
    });
    assert(!window.close() && status->text() == "White to play");
    assert(!store.contains("geometry"));

    window.activateWindow();
    QApplication::processEvents();
    confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Cancel);
    assert(status->text() == "White to play");
    chooseSave({});
    press(Qt::CTRL | Qt::Key_R);
    window.activateWindow();
    QApplication::processEvents();
    assert(status->text() == "White to play" && window.focusWidget() == board);
    const auto path = directory.filePath("before-resigning.sgf");
    chooseSave(path);
    press(Qt::CTRL | Qt::Key_R);
    assert(status->text() == "Black wins by resignation");
    window.activateWindow();
    QApplication::processEvents();
    gameFile(QKeySequence::Open, path);
    assert(status->text() == "White to play");
    boardKey(Qt::Key_Right);
    play();
    press(QKeySequence::Undo);
    confirm(restart, QMessageBox::Yes); // Back at the saved position.
    play();
    confirm(restart, QMessageBox::Cancel); // A fresh game with the same move.
    reviewGame([&](QDialog &, QListWidget &) {
      gameFile(QKeySequence::Save, directory.filePath("history.sgf"));
    });
    assert(window.close());
  }

  void checkSaveDuringReply() {
    QTemporaryDir directory;
    assert(directory.isValid());
    newGame({"Gomoku", "One player, Black"});
    play();
    const auto path = directory.filePath("thinking.sgf");
    chooseSave(path, [this] {
      waitForStatus("Black to play");
      answerPrompt(QMessageBox::Cancel);
    });
    assert(!window.close());
    assert(status->text() == "Black to play");
    QFile file(path);
    assert(file.open(QIODevice::ReadOnly));
    assert(SgfReader::read(file.readAll()).replay.moves.size() == 1);
    const auto latest = directory.filePath("latest.sgf");
    chooseSave(latest);
    assert(window.close());
    QFile saved(latest);
    assert(saved.open(QIODevice::ReadOnly));
    assert(SgfReader::read(saved.readAll()).replay.moves.size() == 2);
  }

  void checkSaveDuringWinningReply() {
    QTemporaryDir directory;
    const auto position = directory.filePath("position.sgf");
    writeFixture(
        position,
        "(;GM[4]QC[white];B[aa];W[ba];B[ac];W[bb];B[ae];W[bc];B[ag];W[bd])");
    gameFile(QKeySequence::Open, position);
    play();
    assert(status->text().contains("Thinking"));
    const auto path = directory.filePath("before.sgf");
    chooseSave(path, [this] { waitForStatus("White wins"); });
    assert(window.close());
    QFile file(path);
    assert(file.open(QIODevice::ReadOnly));
    const auto game = SgfReader::read(file.readAll());
    assert(game.error.isEmpty() && game.replay.moves.size() == 9);
  }

  void checkCloseAfterResignation() {
    newGame({"Gomoku", "Two players"});
    play();
    confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Discard);
    assert(status->text() == "Black wins by resignation");
    assert(window.close());
  }

  void checkSaveOverLoad() {
    QTemporaryDir directory;
    const auto path = directory.filePath("game.sgf");
    const QByteArray original("(;GM[4];B[aa];W[ac])");
    writeFixture(path, original);
    newGame({"Gomoku", "Two players", "15"});
    play();
    auto loadAfterSave = [&](const QString &destination) {
      QTimer::singleShot(0, [path, destination] {
        auto open =
            qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
        assert(open);
        open->setFocus();
        open->selectFile(path);
        static_cast<QDialog *>(open)->accept();
        chooseSave(destination, [path, destination] {
          if (path == destination)
            answerPrompt(QMessageBox::Ok);
        });
      });
      press(QKeySequence::Open);
      window.activateWindow();
      QApplication::processEvents();
    };
    loadAfterSave(path);
    QFile file(path);
    assert(file.open(QIODevice::ReadOnly) && file.readAll() == original);
    assert(status->text() == "White to play");
    answerPrompt(QMessageBox::Cancel);
    assert(!window.close());

    // Saving to a different file should preserve both games.
    window.activateWindow();
    QApplication::processEvents();
    const auto copy = directory.filePath("current.sgf");
    loadAfterSave(copy);
    assert(status->text() == "Black to play");
    QFile previous(copy);
    assert(previous.open(QIODevice::ReadOnly));
    assert(SgfReader::read(previous.readAll()).replay.moves ==
           QList<Move>{Move::place({7, 7})});
    assert(window.close());
  }

  void checkComputerOpeningPrompt() {
    newGame({"Gomoku", "One player, White"});
    waitForStatus("White to play");
    confirm(restart, QMessageBox::No);
    QTemporaryDir directory;
    gameFile(QKeySequence::Save, directory.filePath("opening.sgf"));
    assert(window.close());
  }

  static void writeFixture(const QString &path, const QByteArray &data) {
    QFile file(path);
    assert(file.open(QIODevice::WriteOnly) && file.write(data) == data.size());
  }

  void checkInvalidSgfFiles() {
    QTemporaryDir directory;
    assert(directory.isValid());
    const auto broken = directory.filePath("broken.sgf");
    newGame({"Gomoku", "Two players"});
    play();
    boardKey(Qt::Key_Right);
    play();
    const auto link = directory.filePath("link.sgf");
    writeFixture(broken, "original");
    assert(QFile::link(broken, link));
    gameFile(QKeySequence::Save, link, QMessageBox::NoButton, "symbolic link");
    QFile original(link);
    assert(original.open(QIODevice::ReadOnly) &&
           original.readAll() == "original");
    const auto pipe = directory.filePath("pipe.sgf");
    assert(mkfifo(QFile::encodeName(pipe), 0600) == 0);
    gameFile(QKeySequence::Open, pipe, QMessageBox::NoButton,
             "regular SGF file");
    writeFixture(broken, "invalid");
    gameFile(QKeySequence::Open, broken, QMessageBox::NoButton, "Invalid");
    writeFixture(broken, "(;FF[4]GM[4]SZ[15]RU[Standard];B[ao];W[ao])");
    gameFile(QKeySequence::Open, broken, QMessageBox::Discard,
             "Invalid Gomoku");
    writeFixture(broken, "(;GM[4]RU[Renju])");
    gameFile(QKeySequence::Open, broken, QMessageBox::NoButton,
             "Unsupported Gomoku rules");
    reviewGame([](QDialog &, QListWidget &list) { assert(list.count() == 3); });
    writeFixture(broken, "(;GM[4]SZ[15];B[hh]C[note](;W[ig])(;W[ff]))");
    gameFile(QKeySequence::Open, broken, QMessageBox::Discard,
             "side variations");
    reviewGame([](QDialog &, QListWidget &list) {
      assert(list.count() == 3 && list.item(2)->text() == "2. White J9");
    });
  }

  void checkGomokuSaveAndLoad(QSettings &store) {
    QTemporaryDir directory;
    assert(directory.isValid());
    const auto path = directory.filePath("saved.sgf");
    const auto broken = directory.filePath("broken.sgf");
    newGame({"Gomoku", "Two players", "19", "Freestyle"});
    play();
    gameFile(QKeySequence::Save, {});
    gameFile(QKeySequence::Save, path);
    const auto localHistorySave = checkMatchingSave(path);
    boardKey(Qt::Key_Right);
    play();
    reviewGame([&](QDialog &, QListWidget &list) {
      list.setCurrentRow(1);
      gameFile(QKeySequence::Save, {});
      assert(list.currentRow() == 1);
      const auto retry = directory.filePath("retry.sgf");
      gameFile(QKeySequence::Save, retry, QMessageBox::NoButton,
               "Could not save");
      assert(list.currentRow() == 1 && QDir().rmdir(retry));
      gameFile(QKeySequence::Save, retry);
      assert(list.currentRow() == 1 && QFile::exists(retry));
    });
    gameFile(QKeySequence::Open, {});
    press(QKeySequence::Undo);
    gameFile(QKeySequence::Open, path, QMessageBox::Cancel);
    assert(status->text() == "White to play");
    boardKey(Qt::Key_Left);
    boardKey(Qt::Key_Left);
    play(); // Same move count as the last save, different continuation.
    assert(status->text() == "Black to play");
    gameFile(QKeySequence::Open, path, QMessageBox::Discard);
    assert(status->text() == "White to play");

    newGame({"Standard", "15", "One player, Black"});
    gameFile(QKeySequence::Open, localHistorySave);
    assert(status->text() == "White to play");
    assert(preferences::load(store).gomoku.size == 15);
    reviewGame([](QDialog &, QListWidget &list) {
      assert(list.count() == 2 && list.item(1)->text() == "1. Black K10");
    });
    play();
    assert(status->text().contains("Occupied"));
    press(QKeySequence::Undo);
    assert(status->text() == "Black to play");
    confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Yes);
    const auto resigned = directory.filePath("resigned.sgf");
    gameFile(QKeySequence::Save, resigned);
    press(restart);
    gameFile(QKeySequence::Open, resigned);
    play();
    assert(status->text() == "White wins by resignation");
    reviewGame([](QDialog &, QListWidget &list) {
      assert(list.count() == 2 &&
             list.currentItem()->text() == "1. Black Resign");
    });
    press(QKeySequence::Undo);
    assert(status->text() == "Black to play" && window.focusWidget() == board);

    writeFixture(
        broken, "(;GM[4]RE[W+];B[aa];W[ab];B[ca];W[bb];B[ea];W[cb];B[ga];W[db];"
                "B[ia];W[eb])");
    gameFile(QKeySequence::Open, broken);
    assert(status->text() == "White wins");
    writeFixture(broken, "(;GM[4]RE[0];B[hh])");
    gameFile(QKeySequence::Open, broken, QMessageBox::NoButton,
             "disagrees with the board");
    assert(status->text() == "White to play");
  }

  void checkGoMoveLimit() {
    QTemporaryDir directory;
    const auto path = directory.filePath("long.sgf");
    writeFixture(path, "(;SZ[9]QK[disabled]QC[black]" + longGoMoves() + ")");
    gameFile(QKeySequence::Open, path);
    // Loading must pause before the computer asks for move 1,001.
    const auto limit = status->text();
    assert(limit.contains("1000-move limit") && history->isEnabled());
    assert(!mainButton(window, "Pass")->isEnabled());
    assert(!menuCommand(window, Qt::CTRL | Qt::Key_R)->isEnabled());
    press(QKeySequence::Undo);
    waitForStatus("White to play");
    press(Qt::Key_P);
    waitForStatus(limit);
    const auto copy = directory.filePath("copy.sgf");
    gameFile(QKeySequence::Save, copy);
    QFile file(copy);
    assert(file.open(QIODevice::ReadOnly));
    const auto saved = SgfReader::read(file.readAll());
    assert(saved.error.isEmpty() &&
           saved.replay.moves.size() == SavedGame::maxMoves &&
           saved.replay.moves.last() == passMove);
  }

  void checkGoSaveAndLoad() {
    QTemporaryDir directory;
    assert(directory.isValid());
    newGame({"Gomoku", "Two players"});
    const auto path = directory.filePath("gomoku.sgf");
    writeFixture(path, "(;GM[4];B[hh])");
    const auto broken = directory.filePath("broken.sgf");
    const auto goPath = directory.filePath("go.sgf");
    writeFixture(broken, "(;FF[4]GM[1]SZ[9]RU[Japanese];B[ai];W[ai])");
    {
      ScopedPath missing("/nonexistent");
      gameFile(QKeySequence::Open, broken, QMessageBox::NoButton,
               "GNU Go is required");
    }
    if (QStandardPaths::findExecutable("gnugo").isEmpty())
      return;
    // Cancel the restore before the replacement engine publishes a position.
    writeFixture(broken, "(;SZ[9];B[dd])");
    QTimer::singleShot(0, [broken] {
      auto file =
          qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
      assert(file);
      file->setFocus();
      file->selectFile(broken);
      static_cast<QDialog *>(file)->accept();
      QTimer::singleShot(0, [] {
        auto progress =
            qobject_cast<QProgressDialog *>(QApplication::activeModalWidget());
        assert(progress);
        progress->reject();
      });
    });
    press(QKeySequence::Open);
    window.activateWindow();
    QApplication::processEvents();
    assert(window.windowTitle() == "QtGo — Gomoku" &&
           status->text() == "Black to play");
    writeFixture(broken, "(;SZ[9]KM[6.5]RE[B+5];B[];W[]TB[aa]TW[aa]QD[cc])");
    gameFile(QKeySequence::Open, broken, QMessageBox::NoButton,
             "a result that disagrees with the board");
    assert(status->text() == "White wins by 6.5 points");
    assert(!menuCommand(window, Qt::Key_S)->isVisible());
    writeFixture(broken, "(;SZ[9]RE[W+1];B[aa];W[];B[]QD[bb])");
    gameFile(QKeySequence::Open, broken, QMessageBox::NoButton,
             "score marks that disagree with the board");
    assert(status->text() == "Saved score · White wins by 1 point");
    assert(!menuCommand(window, Qt::Key_S)->isVisible());
    auto details = mainButton(window, "Score details");
    assert(details->isVisible() && !details->isChecked());
    details->click();
    assert(showsLabel("Japanese rules") && showsLabel("Both players passed") &&
           !showsLabel("Territory"));
    writeFixture(broken, "(;FF[4]GM[1]SZ[9]RU[Japanese];B[ai];W[ai])");
    // The same E/F columns and dead B5 stone as the keyboard scoring test.
    const auto fixture = directory.filePath("score.sgf");
    writeFixture(
        fixture,
        "(;SZ[9]RE[B+3.5];B[ea];W[fa];B[eb];W[fb];B[ec];W[fc]"
        ";B[ed];W[fd];B[ee];W[fe];B[ef];W[ff];B[eg];W[fg]"
        ";B[eh];W[fh];B[ei];W[fi];B[];W[be];B[];W[]TB[aa]TW[ii]QD[be])");
    gameFile(QKeySequence::Open, fixture);
    assert(status->text() == "Saved score · Black wins by 3.5 points");
    assert(!details->isChecked() && !showsLabel("Japanese rules"));
    press(Qt::Key_D);
    assert(details->isChecked() &&
           showsLabel("The marks differ from the recorded score") &&
           !showsLabel("Total"));
    press(Qt::Key_D);
    QApplication::processEvents();
    const auto scored = board->grab().toImage();
    gameFile(QKeySequence::Save, goPath);
    const auto goHistorySave = checkMatchingSave(goPath);
    gameFile(QKeySequence::Open, goPath);
    assert(board->grab().toImage() == scored);
    gameFile(QKeySequence::Open, path);
    assert(window.windowTitle() == "QtGo — Gomoku");
    assert(details->isHidden());
    gameFile(QKeySequence::Open, broken, QMessageBox::NoButton,
             "could not restore");
    assert(status->text() == "White to play");
    gameFile(QKeySequence::Open, goHistorySave);
    assert(window.windowTitle() == "QtGo — Go");
    assert(status->text() == "Saved score · Black wins by 3.5 points");
    assert(board->grab().toImage() == scored);
    reviewGame([](QDialog &, QListWidget &list) {
      assert(list.count() == 23 && list.item(1)->text() == "1. Black E9");
      assert(list.item(22)->text() == "22. White Pass");
    });
    press(QKeySequence::Undo);
    waitForStatus("White to play - Opponent passed");
    gameFile(QKeySequence::Open, broken, QMessageBox::Discard,
             "could not restore");
    confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Discard);
    waitForStatus("Black wins by resignation");
    const auto goResigned = directory.filePath("go-resigned.sgf");
    gameFile(QKeySequence::Save, goResigned);
    gameFile(QKeySequence::Open, goResigned);
    assert(status->text() == "Black wins by resignation");
    assert(!showsLabel("Estimated score"));
    press(Qt::Key_D);
    assert(showsLabel("Estimated score at resignation  ·  Black +"));
    assert(menuCommand(window, Qt::Key_S)->isChecked());
    reviewGame([](QDialog &, QListWidget &list) {
      assert(list.count() == 23 && list.item(21)->text() == "21. Black Pass");
      assert(list.currentItem()->text() == "22. White Resign");
    });
    press(QKeySequence::Undo);
    waitForStatus("White to play - Opponent passed");
    press(Qt::Key_P);
    waitForStatus("Black wins by 3.5 points");

    writeFixture(broken, "(;SZ[9]RU[Chinese]RE[?];B[dd];W[gg];B[];W[]QS[GNU Go "
                         "score - unknown])");
    gameFile(QKeySequence::Open, broken);
    assert(status->text() == "Saved score · GNU Go score - unknown");
    reviewGame([&](QDialog &, QListWidget &) {
      press(QKeySequence::Copy);
      assert(QApplication::clipboard()->text().endsWith(status->text() + "\n"));
    });
  }

  void checkScoreMarks() {
    QCheckBox *marks = nullptr;
    for (auto box : window.findChildren<QCheckBox *>())
      if (box->text() == "Score marks")
        marks = box;
    auto toggle = menuCommand(window, Qt::Key_S);
    auto pass = mainButton(window, "Pass");
    auto setup = mainButton(window, "New game");
    auto details = mainButton(window, "Score details");
    assert(details->isHidden());
    assert(marks && marks->isHidden() && !toggle->isVisible());
    scoreGoGame();
    assert(details->isVisible() && !details->isChecked());
    assert(!showsLabel("Both players passed") &&
           !showsLabel("Japanese rules") && !showsLabel("Squares mark") &&
           !marks->isVisible());
    press(Qt::Key_D);
    assert(showsLabel("Both players passed  ·  22 moves"));
    assert(showsLabel("Japanese rules  ·  6.5 komi"));
    assert(details->isChecked() && showsLabel("Territory") &&
           showsLabel("Captures") && showsLabel("Dead opposing stones") &&
           showsLabel("37") && showsLabel("33.5"));
    press(Qt::Key_D, true);
    assert(details->isChecked());
    assert(marks->isVisible() && marks->isChecked());
    assert(pass->isHidden() && setup->isVisible());
    assert(toggle->isVisible() && toggle->isChecked());
    marks->click();
    assert(!toggle->isChecked() && !marks->isChecked());
    toggle->trigger();
    assert(marks->isChecked());
    press(Qt::Key_D);
    assert(!details->isChecked() && !showsLabel("Territory") &&
           !showsLabel("Both players passed") &&
           !showsLabel("Japanese rules") && !marks->isVisible() &&
           toggle->isChecked());
    QApplication::processEvents();
    QPushButton *button = nullptr;
    for (auto action : window.findChildren<QPushButton *>())
      if (action->text() == "Undo and resume")
        button = action;
    assert(button && button->isEnabled());
    auto marked = board->grab().toImage();
    reviewGame([](QDialog &dialog, QListWidget &list) {
      assert(list.count() == 23 && list.currentRow() == 22);
      assert(list.item(21)->text() == "21. Black Pass");
      assert(list.item(22)->text() == "22. White Pass");
      list.setCurrentRow(0);
      const auto labels = dialog.findChildren<QLabel *>();
      assert(std::any_of(labels.begin(), labels.end(), [](const QLabel *label) {
        return label->isVisible() &&
               label->text() == "Black wins by 3.5 points";
      }));
    });
    assert(marks->isChecked() && board->grab().toImage() == marked);
    press(Qt::Key_S);
    assert(!marks->isChecked() && board->grab().toImage() != marked);
    press(Qt::Key_S, true);
    assert(!marks->isChecked());
    press(Qt::Key_S);
    assert(marks->isChecked() && board->grab().toImage() == marked);
    press(Qt::Key_D);
    marks->setFocus();
    press(QKeySequence::Undo);
    waitForStatus("White to play - Opponent passed");
    assert(window.focusWidget() == board && button->text() == "Undo");
    assert(marks->isHidden() && !marks->isChecked());
    assert(!toggle->isVisible() && pass->isVisible() && setup->isHidden());
    assert(!showsLabel("Both players passed"));
    press(Qt::Key_S);
    assert(!marks->isChecked());
    confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Discard);
    waitForStatus("Black wins by resignation");
    assert(!showsLabel("Estimated score") && !showsLabel("Japanese rules"));
    assert(button->text() == "Undo and resume" && button->isEnabled());
    details->setFocus();
    for (auto type : {QEvent::KeyPress, QEvent::KeyRelease}) {
      QKeyEvent space(type, Qt::Key_Space, Qt::NoModifier);
      QApplication::sendEvent(details, &space);
    }
    assert(details->isChecked() && showsLabel("Estimated points"));
    assert(showsLabel("Estimated score at resignation  ·  Black +"));
    assert(showsLabel("Japanese rules  ·  6.5 komi"));
    assert(marks->isVisible() && marks->isChecked());
    const auto size = window.size();
    window.resize(window.minimumSizeHint());
    QApplication::processEvents();
    assert(board->geometry().bottom() < status->geometry().top());
    window.resize(size);
    press(Qt::Key_S);
    assert(!marks->isChecked());
    assert(details->isChecked());
    press(QKeySequence::Undo);
    waitForStatus("White to play - Opponent passed");
    assert(window.focusWidget() == board && marks->isHidden());
    assert(!showsLabel("Estimated score"));
    assert(details->isHidden() && !details->isChecked());
    press(Qt::Key_P);
    waitForStatus("Black wins by 3.5 points");
    QApplication::processEvents(); // Let the board finish resizing.
    assert(marks->isChecked() && board->grab().toImage() == marked);
    resumeFrom(19);
    assert(status->text() == "White to play - Opponent passed");
    assert(marks->isHidden() && !marks->isChecked() &&
           button->text() == "Undo");
    reviewGame([](QDialog &, QListWidget &list) {
      assert(list.count() == 20 &&
             list.currentItem()->text() == "19. Black Pass");
    });
    press(Qt::Key_P);
    waitForStatus("Black wins by 2.5 points");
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
      history->setFocus();
      confirm(restart, QMessageBox::Ok);
      // Starting a replacement engine can fail while the original still works.
      QTimer warning;
      QObject::connect(&warning, &QTimer::timeout, [&] {
        auto box =
            qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (box && box->icon() == QMessageBox::Warning) {
          assert(box->windowTitle() == "Resume from here");
          assert(box->text().contains("could not restore"));
          warning.stop();
          box->accept();
        }
      });
      warning.start(5);
      resumeFrom(0);
      assert(!warning.isActive());
    }
    assert(window.focusWidget() == board && status->text() == "White to play");
    press(QKeySequence::Undo);
    waitForStatus("Black to play");
    history->setFocus();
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
    confirm(restart, QMessageBox::Cancel);
    assert(status->text() == "White to play - Opponent passed");
    confirm(restart, QMessageBox::Discard);
    waitForStatus("Black to play");
    confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Yes);
    assert(status->text() == "White wins by resignation");
    assert(!showsLabel("Estimated score"));
    press(Qt::Key_D);
    assert(showsLabel("Estimated score at resignation  ·  White +6.5"));
    assert(showsLabel("Estimated points") && showsLabel("Total"));
    assert(!menuCommand(window, Qt::Key_S)->isVisible());
    play();
    assert(status->text() == "White wins by resignation");
    press(QKeySequence::Undo);
    waitForStatus("Black to play");
    assert(window.focusWidget() == board);
    press(Qt::Key_P);
    waitForStatus("White to play - Opponent passed");
    QTemporaryDir directory;
    assert(directory.isValid());
    const auto path = directory.filePath("pass.sgf");
    chooseSave(path);
    press(restart);
    waitForStatus("Black to play");
    window.activateWindow();
    QApplication::processEvents();
    gameFile(QKeySequence::Open, path);
    assert(status->text() == "White to play - Opponent passed");
  }

  void checkGomokuActions() {
    press(Qt::Key_C);
    assert(coordinates->isChecked());
    newGame({"Gomoku", "One player, Black"});
    assert(coordinates->isChecked());
    coordinates->trigger();
    assert(!coordinates->isChecked());
    press(Qt::Key_P);
    assert(status->text() == "Black to play");
    auto resign = menuCommand(window, Qt::CTRL | Qt::Key_R);
    assert(resign->isVisible() && resign->isEnabled());
    history->setFocus();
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
    confirm(restart, QMessageBox::Discard);
    waitPastReplyDelay();
    assert(coordinates->isChecked() && window.focusWidget() == board);
    assert(status->text() == "Black to play");
    play();
    assert(status->text().contains("Thinking"));
    press(QKeySequence::Undo);
    confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Yes);
    assert(status->text() == "White wins by resignation" &&
           !resign->isEnabled());
    press(restart);
    assert(status->text() == "Black to play" && resign->isEnabled());
    confirm(restart, QMessageBox::No);
    assert(window.focusWidget() == board && status->text() == "Black to play");
  }

  void checkUserManual() {
    press(Qt::Key_F1);
    QApplication::processEvents();
    auto reader = window.findChild<QTextBrowser *>();
    assert(reader && reader->isVisible() && reader->isReadOnly());
    auto dialog = reader->window();
    assert(dialog->windowTitle() == "QtGo User Manual" && !dialog->isModal());
    auto document = reader->document();
    for (auto name : {"new-game", "score", "gomoku", "history"}) {
      QUrl url(QString("screenshots/%1.jpg").arg(name));
      auto image = document->resource(QTextDocument::ImageResource, url);
      assert(!image.value<QImage>().isNull());
    }

    selectOption(*dialog, "Keyboard shortcuts");
    assert(reader->textCursor().block().text() == "Keyboard shortcuts");
    assert(reader->verticalScrollBar()->value() > 0);
    QKeyEvent find(QEvent::KeyPress, Qt::Key_F, Qt::ControlModifier);
    QApplication::sendEvent(reader, &find);
    auto search = dialog->findChild<QLineEdit *>();
    assert(search && search->hasFocus());
    auto topic = reader->textCursor().position();
    search->returnPressed();
    assert(reader->textCursor().position() == topic);
    assert(dialog->findChild<QLabel *>()->text().isEmpty());

    search->setText("Ctrl+F");
    search->returnPressed();
    assert(reader->textCursor().selectedText() == search->text());
    assert(reader->textCursor().selectionStart() > topic);

    search->setText("Positional superko");
    search->returnPressed();
    assert(reader->textCursor().selectedText() == search->text());
    assert(reader->textCursor().selectionStart() < topic);
    search->setText("no such topic");
    search->returnPressed();
    assert(dialog->findChild<QLabel *>()->text() == "No matches");

    QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QApplication::sendEvent(search, &escape);
    assert(!dialog->isVisible());
    menuCommand(window, Qt::Key_F1)->trigger();
    assert(dialog->isVisible());
    dialog->close();
  }

  void checkMenus() {
    assert(coordinates && coordinates->isVisible() &&
           !coordinates->isChecked());
    for (auto action : window.findChildren<QAction *>())
      if (!action->shortcut().isEmpty())
        assert(!action->autoRepeat());
    for (auto button : window.findChildren<QAbstractButton *>()) {
      if (auto shortcut = button->findChild<QShortcut *>()) {
        assert(!shortcut->autoRepeat());
        assert(button->toolTip().contains(
            shortcut->key().toString(QKeySequence::NativeText)));
      }
    }
    auto bar = window.findChild<QMenuBar *>();
    assert(bar && bar->actions().size() == 4);
    auto game = bar->actions().first()->menu();
    auto view = bar->actions().at(1)->menu();
    auto help = bar->actions().last()->menu();
    assert(help->title() == "&Help" && help->actions().size() == 4);
    assert(help->actions().first() == menuCommand(window, Qt::Key_F1));
    assert(help->actions().first()->text() == "&User Manual");
    auto report = help->actions().at(1);
    assert(report->text() == "&Report issue");
    QTextBrowser receiver;
    QUrl opened;
    QObject::connect(&receiver, &QTextBrowser::anchorClicked,
                     [&](const QUrl &url) { opened = url; });
    QDesktopServices::setUrlHandler("https", &receiver, "anchorClicked");
    report->trigger();
    QDesktopServices::unsetUrlHandler("https");
    assert(opened == QUrl("https://github.com/nirogu/qtgo/issues/new/choose"));
    auto about = help->actions().last();
    assert(about->text() == "&About");
    bool shown = false;
    QTimer::singleShot(0, &window, [&shown] {
      auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      assert(dialog && dialog->windowTitle() == "About QtGo");
      shown = true;
      mainButton(*dialog, "OK")->click();
    });
    about->trigger();
    window.activateWindow();
    QApplication::processEvents();
    assert(shown);
    assert(game->title() == "&Game" && view->title() == "&View");
    const QKeySequence quit = Qt::CTRL | Qt::Key_Q;
    auto checkCommand = [&](QMenu *menu, QKeySequence key,
                            const QString &label) {
      auto action = menuCommand(window, key);
      assert(menu->actions().contains(action));
      assert(action->text().remove('&') == label);
    };
    checkCommand(game, QKeySequence::New, "New game…");
    checkCommand(game, restart, "Restart");
    checkCommand(game, QKeySequence::Open, "Load…");
    checkCommand(game, QKeySequence::Save, "Save…");
    checkCommand(game, Qt::CTRL | Qt::Key_R, "Resign");
    checkCommand(game, quit, "Quit");
    checkCommand(view, Qt::Key_C, "Coordinates");
    checkCommand(view, Qt::Key_S, "Score marks");
    checkCommand(view, Qt::CTRL | Qt::Key_H, "History");

    newGame({"Gomoku", "Two players"});
    auto setup = mainButton(window, "New game");
    auto pass = mainButton(window, "Pass");
    assert(setup->isHidden() && pass->isHidden() && history->isVisible());
    assert(
        history->toolTip().contains(menuCommand(window, Qt::CTRL | Qt::Key_H)
                                        ->shortcut()
                                        .toString(QKeySequence::NativeText)));
    play();
    confirm(quit, QMessageBox::Cancel);
    assert(window.isVisible() && window.focusWidget() == board);
    confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Discard);
    assert(setup->isVisible() && pass->isHidden());
    QTimer::singleShot(0, [] {
      auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      assert(dialog && dialog->windowTitle() == "New game");
      dialog->reject();
    });
    setup->click();
    window.activateWindow();
    QApplication::processEvents();
    assert(window.focusWidget() == board);
    press(QKeySequence::Undo);
    assert(setup->isHidden() && pass->isHidden());
    answerPrompt(QMessageBox::Discard);
    press(quit);
    assert(!window.isVisible());
  }
};

static void checkGnuGoSelection() {
  QTemporaryDir directory;
  assert(directory.isValid());
  QSettings store(directory.filePath("game.ini"), QSettings::IniFormat);
  FakeGnuGo engine("unused", {});
  const auto program = gnugo::resolve();
  assert(!program.isEmpty());
  assert(gnugo::resolve("relative/gnugo").isEmpty());
  QFile invalid(directory.filePath("other"));
  assert(invalid.open(QIODevice::WriteOnly));
  invalid.write("#!/bin/sh\necho 'Other program 1.0'\n");
  invalid.close();
  assert(invalid.setPermissions(QFile::ReadOwner));
  assert(gnugo::resolve(invalid.fileName()).isEmpty());
  assert(invalid.setPermissions(QFile::ReadOwner | QFile::ExeOwner));

  GnuGoDialog picker(nullptr, store);
  picker.show();
  auto ok =
      picker.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
  auto path = picker.findChild<QLineEdit *>();
  auto shows = [&](const QString &text) {
    return std::ranges::any_of(
        picker.findChildren<QLabel *>(),
        [&](auto label) { return label->text().startsWith(text); });
  };
  auto waitForMessage = [&](const QString &text) {
    QTimer timeout;
    timeout.setSingleShot(true);
    timeout.start(5000);
    while (!shows(text) && timeout.isActive())
      QApplication::processEvents(QEventLoop::WaitForMoreEvents);
    assert(shows(text));
  };
  waitForMessage("GNU Go 3.8 detected");
  assert(ok->isEnabled() && path->text() == program);

  // Switching to custom must not validate the automatic executable.
  picker.findChildren<QRadioButton *>().last()->click();
  assert(path->text().isEmpty() && !ok->isEnabled());
  assert(shows("Choose a trusted GNU Go executable"));

  auto browse = mainButton(picker, "&Browse…");
  for (bool choose : {false, true}) {
    QTimer::singleShot(0, [&, choose] {
      auto dialog =
          qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
      assert(dialog);
      if (!choose)
        return dialog->reject();
      dialog->selectFile(invalid.fileName());
      static_cast<QDialog *>(dialog)->accept();
    });
    browse->click();
    if (!choose)
      assert(path->text().isEmpty() && !ok->isEnabled());
  }
  waitForMessage("Could not verify GNU Go");
  assert(path->text() == invalid.fileName() && !ok->isEnabled());

  // Let a valid probe finish after its selection has been superseded.
  picker.selectFile(program);
  picker.selectFile(directory.path());
  auto probes = qApp->findChildren<QProcess *>();
  auto active = std::ranges::find_if(probes, [&](auto probe) {
    return probe->program() == program &&
           probe->state() != QProcess::NotRunning;
  });
  assert(active != probes.end() && (*active)->waitForFinished(5000));
  assert(shows("File missing or not executable"));
  assert(!ok->isEnabled() && !store.contains(gnugo::preference));
}

static void checkCustomGnuGo() {
  QTemporaryDir directory;
  QSettings store(directory.filePath("game.ini"), QSettings::IniFormat);
  FakeGnuGo engine("unused", {});
  const auto program = QFileInfo(gnugo::resolve()).dir().filePath("my GNU Go");
  assert(QFile::link(gnugo::resolve(), program));
  ScopedPath missing("/nonexistent");
  assert(gnugo::executable(store).isEmpty());
  assert(gnugo::resolve(directory.path()).isEmpty());

  WindowTest test(store);
  QTimer::singleShot(0, [&] {
    auto dialog =
        dynamic_cast<NewGameDialog *>(QApplication::activeModalWidget());
    assert(dialog);
    QTimer::singleShot(0, [&] {
      auto picker =
          dynamic_cast<GnuGoDialog *>(QApplication::activeModalWidget());
      assert(picker);
      auto ok =
          picker->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
      picker->selectFile(directory.path());
      assert(!ok->isEnabled());
      picker->selectFile(program);
      QTimer timeout;
      timeout.setSingleShot(true);
      timeout.start(5000);
      while (!ok->isEnabled() && timeout.isActive())
        QApplication::processEvents(QEventLoop::WaitForMoreEvents);
      assert(ok->isEnabled());
      assert(gnugo::executable(store).isEmpty());
      ok->click();
    });
    auto locate = mainButton(*dialog, "Locate GNU Go…");
    locate->setFocus();
    for (auto type : {QEvent::KeyPress, QEvent::KeyRelease}) {
      QKeyEvent space(type, Qt::Key_Space, Qt::NoModifier);
      QApplication::sendEvent(locate, &space);
    }
    assert(locate->isHidden());
    assert(dialog->collectSettings().game == GameType::Go);
    dialog->accept();
  });
  test.press(QKeySequence::New);
  assert(gnugo::executable(store) == program);
  test.waitForStatus("Black to play");
  assert(engine.arguments().contains("gtp"));
  AboutDialog about(nullptr, store.value(gnugo::preference).toString());
  assert(
      copySystemReport(mainButton(about, "Copy system info")).endsWith("3.8"));

  missing.restore();
  assert(QFile::remove(program));
  assert(gnugo::executable(store).isEmpty());
  MainWindow fallback(store);
  assert(fallback.windowTitle() == "QtGo — Gomoku");
  auto menu = fallback.findChild<QMenuBar *>()->actions().at(2)->menu();
  for (bool save : {false, true}) {
    QTimer::singleShot(0, [save] {
      auto picker =
          dynamic_cast<GnuGoDialog *>(QApplication::activeModalWidget());
      assert(picker);
      auto buttons = picker->findChild<QDialogButtonBox *>();
      assert(!buttons->button(QDialogButtonBox::Ok)->isEnabled());
      picker->findChild<QRadioButton *>()->click();
      buttons->button(save ? QDialogButtonBox::Ok : QDialogButtonBox::Cancel)
          ->click();
    });
    menu->actions().first()->trigger();
    assert(store.contains(gnugo::preference) != save);
  }
  assert(gnugo::executable(store) == gnugo::resolve());
}

static void checkCloseDuringGoMove() {
  QTemporaryDir directory;
  QSettings store(directory.filePath("game.ini"), QSettings::IniFormat);
  store.setValue("computer", "none");
  FakeGnuGo engine("play black PASS", "= pass");
  WindowTest test(store);
  test.waitForStatus("Black to play");
  test.press(Qt::Key_P);
  assert(!menuCommand(test.window, QKeySequence::Save)->isEnabled());
  // Canceling the wait keeps the original game and its pending move alive.
  QTimer::singleShot(0, [] {
    auto progress =
        qobject_cast<QProgressDialog *>(QApplication::activeModalWidget());
    assert(progress);
    progress->reject();
  });
  assert(!test.window.close() && test.window.isVisible());
  QTimer prompts;
  QObject::connect(&prompts, &QTimer::timeout, [&] {
    if (auto box =
            qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
      assert(test.status->text() == "White to play - Opponent passed");
      prompts.stop();
      box->button(QMessageBox::Cancel)->click();
    }
  });
  prompts.start(5);
  assert(!test.window.close() && !prompts.isActive());
  const auto path = directory.filePath("pass.sgf");
  WindowTest::chooseSave(path);
  assert(test.window.close());
  QFile file(path);
  assert(file.open(QIODevice::ReadOnly));
  assert(SgfReader::read(file.readAll()).replay.moves == QList<Move>{passMove});
}

static void checkChineseScoreDetails() {
  QTemporaryDir directory;
  QSettings store(directory.filePath("game.ini"), QSettings::IniFormat);
  store.setValue("computer", "white");
  store.setValue("Go/size", 9);
  store.setValue("Go/rules", "chinese");
  store.setValue("Go/handicap", 2);
  store.setValue("Go/level", 0);
  FakeGnuGo engine("genmove white", "= RESIGN");
  WindowTest test(store);
  test.waitForStatus("Black wins by resignation");
  assert(!test.showsLabel("Estimated score") &&
         !test.showsLabel("Chinese rules"));
  test.press(Qt::Key_D);
  assert(test.showsLabel(
      "Estimated score at resignation  ·  White +4.2  ·  1 move"));
  assert(test.showsLabel("Chinese rules  ·  0.5 komi  ·  2 handicap stones  ·  "
                         "GNU Go plays White at level 0"));
  assert(test.showsLabel("Living stones") && !test.showsLabel("Captures") &&
         !test.showsLabel("Dead opposing stones") &&
         test.showsLabel("The marks differ from GNU Go’s estimate") &&
         !test.showsLabel("Total"));
}

static void checkCloseDuringScoring() {
  QTemporaryDir directory;
  QSettings store(directory.filePath("game.ini"), QSettings::IniFormat);
  store.setValue("computer", "none");
  store.setValue("Go/size", 9);
  store.setValue("Go/handicap", 2);
  FakeGnuGo engine("final_score", "= B+4.5");
  WindowTest test(store);
  test.waitForStatus("White to play");
  test.press(Qt::Key_P);
  test.waitForStatus("Black to play - Opponent passed");
  answerPrompt(QMessageBox::Cancel);
  assert(!test.window.close());
  test.window.activateWindow();
  QApplication::processEvents();
  test.press(Qt::Key_P);
  // The wait must cover both the board refresh and the following score.
  assert(test.window.close());
  assert(test.status->text() == "Black wins by 4.5 points");
}

static void checkEngineFailureBeforeFirstMove() {
  QTemporaryDir directory;
  QSettings store(directory.filePath("game.ini"), QSettings::IniFormat);
  FakeGnuGo engine("clear_board", {});
  WindowTest test(store);
  test.waitForStatus("GNU Go stopped - Start a new game");
  assert(!menuCommand(test.window, QKeySequence::Save)->isEnabled());
  assert(mainButton(test.window, "New game")->isVisible());
  assert(test.window.close());
}

static void checkSaveAfterEngineFailure() {
  QTemporaryDir directory;
  assert(directory.isValid());
  QSettings store(directory.filePath("game.ini"), QSettings::IniFormat);
  store.setValue("computer", "none");
  FakeGnuGo engine("play white PASS", {});
  WindowTest test(store);
  test.waitForStatus("Black to play");
  test.press(Qt::Key_P);
  test.waitForStatus("White to play - Opponent passed");
  test.press(Qt::Key_P);
  test.waitForStatus("GNU Go stopped - Start a new game");
  assert(mainButton(test.window, "New game")->isVisible());
  assert(mainButton(test.window, "Pass")->isHidden());
  assert(menuCommand(test.window, QKeySequence::Save)->isEnabled());
  const auto path = directory.filePath("recovered.sgf");
  test.gameFile(QKeySequence::Save, path);
  QFile file(path);
  assert(file.open(QIODevice::ReadOnly));
  const auto recovered = SgfReader::read(file.readAll());
  assert(recovered.error.isEmpty() &&
         recovered.replay.moves == QList<Move>{passMove});
  assert(test.window.close());
}

static void checkPreferencesAcrossWindows(const QString &path) {
  QSize savedSize;
  {
    QSettings store(path, QSettings::IniFormat);
    WindowTest first(store);
    first.newGame({"Gomoku", "Two players", "Freestyle"});
    first.press(Qt::Key_C);
    first.play();
    assert(first.status->text() == "White to play");
    first.window.resize(540, 560);
    // The footer's minimum width depends on the controls and system font.
    savedSize = first.window.size();
    answerPrompt(QMessageBox::Discard);
    assert(first.window.close());
  }
  {
    QSettings store(path, QSettings::IniFormat);
    WindowTest next(store);
    assert(next.window.size() == savedSize);
    assert(next.window.windowTitle() == "QtGo — Gomoku");
    assert(next.coordinates->isChecked());
    assert(next.status->text() == "Black to play");
    next.play();
    assert(next.status->text() == "White to play");
    QTimer::singleShot(0, [] {
      auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      assert(dialog);
      selectOption(*dialog, "Standard");
      selectOption(*dialog, "One player, White");
      dialog->reject();
    });
    next.press(QKeySequence::New);
    answerPrompt(QMessageBox::Discard);
    assert(next.window.close());
  }
  QSettings store(path, QSettings::IniFormat);
  const auto saved = preferences::load(store);
  assert(saved.computer == Stone::Empty);
  assert(saved.gomoku.overlines == Overlines::Freestyle);
}

static QList<QAction *> viewOptions(QWidget &window, const QString &title) {
  auto view = window.findChild<QMenuBar *>()->actions().at(1)->menu();
  for (auto action : view->actions())
    if (action->menu() && action->text().remove('&') == title)
      return action->menu()->actions();
  qFatal("Missing View submenu: %s", qPrintable(title));
}

static void checkBoardAppearance(QSettings &store) {
  store.clear();
  store.setValue("game", "gomoku");
  store.setValue("computer", "none");
  store.setValue("boardTheme", "unknown");
  store.setValue("stoneStyle", "unknown");
  auto surface = [](const QImage &image) {
    const int side = qMin(image.width(), image.height());
    return image.pixelColor((image.width() - side) / 2 + 3,
                            (image.height() - side) / 2 + 3);
  };
  {
    WindowTest test(store);
    const auto themes = viewOptions(test.window, "Board theme");
    const auto styles = viewOptions(test.window, "Stone style");
    assert(themes.size() == 4 && styles.size() == 2);
    assert(themes.first()->isChecked() && styles.first()->isChecked());
    test.play();
    test.boardKey(Qt::Key_Right);
    test.play();
    auto render = [&] { return test.board->grab().toImage(); };
    const auto honey = render();
    assert(surface(honey) == QColor("#e7bc80"));
    QSet<QRgb> colors;
    for (auto theme : themes) {
      theme->trigger();
      for (auto other : themes)
        assert(other->isChecked() == (other == theme));
      colors.insert(surface(render()).rgb());
    }
    assert(colors.size() == themes.size());
    const auto shaded = render();
    styles.last()->trigger();
    assert(styles.last()->isChecked() && !styles.first()->isChecked());
    const auto flat = render();
    assert(flat != shaded && surface(flat) == surface(shaded));
    assert(flat.pixelColor(flat.rect().center()) == Qt::black);
    assert(test.window.focusWidget() == test.board);
    assert(store.value("boardTheme") == "slate");
    assert(store.value("stoneStyle") == "flat");
    test.reviewGame([&](QDialog &dialog, QListWidget &list) {
      assert(list.count() == 3);
      auto review =
          dialog.findChild<QWidget *>("reviewBoard")->grab().toImage();
      assert(surface(review) == surface(flat));
      assert(review.pixelColor(review.rect().center()) == Qt::black);
    });
    answerPrompt(QMessageBox::Discard);
    assert(test.window.close());
  }
  WindowTest next(store);
  assert(viewOptions(next.window, "Board theme").last()->isChecked());
  assert(viewOptions(next.window, "Stone style").last()->isChecked());
  assert(surface(next.board->grab().toImage()) == QColor("#adbfce"));
}

static void checkRestoreDefaults(QSettings &store, bool resizeAfterReset) {
  store.clear();
  store.setValue("obsolete/option", 42);
  store.setValue("game", "gomoku");
  store.setValue("coordinates", true);
  store.setValue("boardTheme", "walnut");
  store.setValue("stoneStyle", "flat");
  store.setValue("computer", "none");
  store.setValue("Gomoku/overlines", "freestyle");
  {
    MainWindow first(store);
    first.show();
    QApplication::processEvents();
    first.move(21, 34);
    first.resize(540, 500);
    first.close();
  }
  WindowTest test(store);
  assert(test.window.windowTitle() == "QtGo — Gomoku");
  const auto geometry = test.window.geometry();
  test.play();

  auto menu = test.window.findChild<QMenuBar *>()->actions().at(2)->menu();
  assert(menu->title() == "&Settings");
  auto restore = menu->actions().last();
  assert(restore->text() == "&Restore defaults…");
  for (bool confirm : {false, true}) {
    QTimer::singleShot(0, [confirm] {
      auto prompt =
          qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
      assert(prompt &&
             prompt->defaultButton() == prompt->button(QMessageBox::Cancel));
      if (!confirm) {
        QKeyEvent enter(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
        QApplication::sendEvent(prompt, &enter);
        return;
      }
      for (auto button : prompt->buttons()) {
        if (button->text() == "Restore defaults") {
          button->setFocus();
          for (auto type : {QEvent::KeyPress, QEvent::KeyRelease}) {
            QKeyEvent space(type, Qt::Key_Space, Qt::NoModifier);
            QApplication::sendEvent(button, &space);
          }
          return;
        }
      }
      assert(false);
    });
    restore->trigger();
    test.window.activateWindow();
    QApplication::processEvents();
    assert(test.window.geometry() == geometry);
    assert(test.window.focusWidget() == test.board);
    assert(test.status->text() == "White to play");
    assert(test.coordinates->isChecked() == !confirm);
    assert(viewOptions(test.window, "Board theme").first()->isChecked() ==
           confirm);
    assert(viewOptions(test.window, "Stone style").first()->isChecked() ==
           confirm);
    if (!confirm) {
      assert(preferences::load(store).gomoku.overlines == Overlines::Freestyle);
      assert(preferences::readBool(store, "coordinates"));
      assert(store.contains("obsolete/option"));
    }
  }
  assert(store.allKeys().isEmpty());
  QTimer::singleShot(0, [] {
    auto dialog =
        dynamic_cast<NewGameDialog *>(QApplication::activeModalWidget());
    assert(dialog);
    const auto options = dialog->collectSettings();
    const bool hasGo = !QStandardPaths::findExecutable("gnugo").isEmpty();
    assert(options.game == (hasGo ? GameType::Go : GameType::Gomoku));
    assert(options.computer == Stone::White);
    assert(options.gomoku.overlines == Overlines::ExactFive);
    dialog->reject();
  });
  menuCommand(test.window, QKeySequence::New)->trigger();
  assert(store.allKeys().isEmpty());
  answerPrompt(QMessageBox::Discard);
  if (resizeAfterReset)
    test.window.resize(640, 520);
  test.window.close();
  assert(store.contains("geometry") == resizeAfterReset);
  MainWindow reopened(store);
  assert(reopened.size() ==
         (resizeAfterReset ? QSize(640, 520) : QSize(680, 730)));
}

static void checkStartupFile() {
  QTemporaryDir directory;
  assert(directory.isValid());
  QSettings store(directory.filePath("qtgo.ini"), QSettings::IniFormat);
  const auto path = directory.filePath("saved game.sgf");
  store.setValue("game", "go");
  WindowTest::writeFixture(path, "(;GM[4];B[hh])");
  {
    MainWindow window(store, path);
    assert(window.windowTitle() == "QtGo — Gomoku");
    assert(window.findChild<QLabel *>()->text() == "White to play");
    assert(window.close());
    assert(store.value("game") == "go");
  }

  store.setValue("game", "gomoku");
  WindowTest::writeFixture(path, "(;GM[1]SZ[9];B[dd])");
  if (!QStandardPaths::findExecutable("gnugo").isEmpty()) {
    MainWindow window(store, path);
    assert(window.windowTitle() == "QtGo — Go");
    assert(window.findChild<QLabel *>()->text() == "White to play");
    assert(window.close());
    assert(store.value("game") == "gomoku");
  }

  ScopedPath missing("/nonexistent");
  answerPrompt(QMessageBox::Ok);
  MainWindow fallback(store, path);
  assert(fallback.windowTitle() == "QtGo — Gomoku");
  assert(fallback.findChild<QLabel *>()->text() == "Black to play");
}

int main(int argc, char **argv) {
  QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
  QApplication app(argc, argv);
  checkBoardCoordinates();
  checkBoardPreview();
  checkBoardIndicators();
  checkHistoryFollowsLatestMove();
  checkRuleChanges();
  checkSetupSections();
  checkNewGameButtonOrder();
  checkScrollableSetup();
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
  QTemporaryDir directory;
  assert(directory.isValid());
  QSettings store(directory.filePath("qtgo.ini"), QSettings::IniFormat);
  checkStartupFile();
  checkSgfSaveLimit();
  checkSgfFileFailures();
  checkAboutDialog();
  checkCloseDuringGoMove();
  checkChineseScoreDetails();
  checkCloseDuringScoring();
  checkEngineFailureBeforeFirstMove();
  checkSaveAfterEngineFailure();
  checkGnuGoVersionProbe();
  checkGnuGoSelection();
  checkCustomGnuGo();
  checkFooterLayout(store);
  checkGomokuFallback(store);
  store.clear();
  WindowTest(store).checkUserManual();
  store.clear();
  WindowTest(store).checkMenus();
  store.clear();
  if (!QStandardPaths::findExecutable("gnugo").isEmpty()) {
    WindowTest(store).checkGoMoveLimit();
    WindowTest(store).checkGoActions();
    WindowTest(store).checkScoreMarks();
  }
  WindowTest(store).checkGomokuActions();
  store.clear();
  WindowTest(store).checkHistory();
  WindowTest(store).checkResumeFromHistory();
  WindowTest(store).checkInvalidSgfFiles();
  WindowTest(store).checkGomokuSaveAndLoad(store);
  WindowTest(store).checkGoSaveAndLoad();
  store.clear();
  WindowTest(store).checkSaveBeforeLeaving(store);
  WindowTest(store).checkSaveDuringReply();
  WindowTest(store).checkSaveDuringWinningReply();
  WindowTest(store).checkCloseAfterResignation();
  WindowTest(store).checkSaveOverLoad();
  WindowTest(store).checkComputerOpeningPrompt();
  checkPreferencesAcrossWindows(directory.filePath("reopen.ini"));
  checkBoardAppearance(store);
  checkRestoreDefaults(store, false);
  {
    ScopedPath missing("/nonexistent");
    checkRestoreDefaults(store, true);
  }
  if (offscreen)
    qInstallMessageHandler(previous);
}
