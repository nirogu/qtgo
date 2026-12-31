#include "checks.hpp"
#include "fake_gnugo.hpp"
#include "helpers.hpp"
#include "history_dialog.hpp"
#include "window.hpp"
#include <QTemporaryDir>

void checkMoveAnnouncements() {
  QTemporaryDir directory;
  assert(directory.isValid());
  QSettings store(directory.filePath("moves.ini"), QSettings::IniFormat);
  store.setValue("game", "gomoku");
  store.setValue("Gomoku/overlines", "forbidden");
  store.setValue("computer", "none");
  {
    WindowTest game(store);
    expectAnnouncements({"Black played H8. White to play"},
                        [&] { game.play(); }, game.board,
                        {"H8, black stone, last move. White to play"});
    assert(game.status->accessibleDescription() == "Black played H8.");
    expectAnnouncements({"H8 is occupied. White to play"},
                        [&] { game.play(); });
    expectAnnouncements({"Move undone. Black to play"},
                        [&] { game.press(QKeySequence::Undo); }, game.board,
                        {"H8, empty. Black to play"});
    assert(game.status->accessibleDescription() == "Move undone.");
    for (int i = 0; i < 4; ++i) {
      game.play();
      game.boardKey(Qt::Key_Up);
      game.play();
      game.boardKey(Qt::Key_Right);
      game.boardKey(Qt::Key_Down);
    }
    // Leave a gap at M8. Filling it would connect six black stones.
    game.boardKey(Qt::Key_Right);
    game.play();
    game.boardKey(Qt::Key_Up);
    game.play();
    expectAnnouncements({"N9 is occupied. Black to play"},
                        [&] { game.play(); });
    game.boardKey(Qt::Key_Left);
    game.boardKey(Qt::Key_Down);
    expectAnnouncements(
        {"Playing at M8 would make more than five. Black to play"},
        [&] { game.play(); });
    game.press(QKeySequence::Undo);
    game.press(QKeySequence::Undo);
    expectAnnouncements({"Black played M8. Black wins"}, [&] { game.play(); },
                        game.board,
                        {"M8, black stone, last move, winning line"});
    assert(game.status->text() == "Black wins");
    game.reviewGame([](QDialog &dialog, QListWidget &) {
      auto view = dialog.findChild<QWidget *>("reviewBoard");
      assert(view &&
             view->accessibleDescription() == "H8, black stone, winning line");
    });
  }
  store.setValue("computer", "white");
  {
    WindowTest game(store);
    // Orca also reads changes to the focused board's description.
    expectAnnouncements({"Black played H8. White is thinking"},
                        [&] { game.play(); }, game.board,
                        {"H8, black stone, last move"});
    game.waitForStatus("Black to play");
    assert(game.board->accessibleDescription() ==
           "H8, black stone. Black to play");
  }
  store.setValue("computer", "black");
  {
    WindowTest game(store);
    game.boardKey(Qt::Key_Left);
    expectAnnouncements({"Black played H8. White to play"},
                        [&] { game.waitForStatus("White to play"); });
    assert(game.board->accessibleDescription() == "G8, empty. White to play");
    expectAnnouncements({"H8, black stone, last move"},
                        [&] { game.boardKey(Qt::Key_End); }, game.board,
                        {"H8, black stone, last move. White to play"});
    assert(game.board->accessibleDescription() ==
           "H8, black stone, last move. White to play");
    // Pressing End again repeats the location without changing the board.
    expectAnnouncements(
        {"H8, black stone, last move"}, [&] { game.boardKey(Qt::Key_End); },
        game.board);
  }

  store.setValue("game", "go");
  store.setValue("computer", "none");
  {
    FakeGnuGo engine("unused", "");
    WindowTest game(store);
    game.waitForStatus("Black to play");
    for (int i = 0; i < 6; ++i) {
      game.boardKey(Qt::Key_Left);
      game.boardKey(Qt::Key_Down);
    }
    expectAnnouncements({"Black played D4. White to play"},
                        [&] {
                          game.play();
                          game.waitForStatus("White to play");
                        },
                        game.board,
                        {"D4, empty", "D4, black stone, last move",
                         "D4, black stone, last move. White to play"});
    game.boardKey(Qt::Key_Home);
    game.boardKey(Qt::Key_End);
    assert(game.board->accessibleDescription() ==
           "D4, black stone, last move. White to play");
  }
  store.setValue("computer", "white");
  {
    FakeGnuGo engine("play black K10", "? illegal move");
    WindowTest game(store);
    game.waitForStatus("Black to play");
    game.play();
    game.boardKey(Qt::Key_Right);
    game.play(); // Ignored while the first placement is pending.
    expectAnnouncements({"Illegal move at K10. Black to play"}, [&] {
      game.waitForStatus("Black to play - Illegal move");
    });
    assert(game.status->accessibleDescription() == "Illegal move at K10.");
  }
  {
    FakeGnuGo engine("genmove white", "= pass");
    WindowTest game(store);
    game.waitForStatus("Black to play");
    expectAnnouncements({"Black passed. White is thinking",
                         "White passed. White wins by 6.5 points"},
                        [&] {
                          game.press(Qt::Key_P);
                          game.waitForStatus("White wins by 6.5 points");
                        });
    game.press(Qt::Key_D);
    assert(mainButton(game.window, "Score details")->isChecked());
    // Undo collapses the panel without a separate closing announcement.
    expectAnnouncements({"2 moves undone. Black to play"}, [&] {
      game.press(QKeySequence::Undo);
      game.waitForStatus("Black to play");
    });
  }
}

void checkGoCaptureAnnouncements() {
  QTemporaryDir directory;
  assert(directory.isValid());
  QSettings store(directory.filePath("captures.ini"), QSettings::IniFormat);
  store.setValue("computer", "none");
  store.setValue("Go/size", 9);
  WindowTest game(store);
  game.waitForStatus("Black to play");
  // Black surrounds two white stones in the bottom left corner.
  for (int i = 0; i < 4; ++i)
    game.boardKey(Qt::Key_Left);
  for (int i = 0; i < 3; ++i)
    game.boardKey(Qt::Key_Down);
  for (int i = 0; i < 2; ++i) {
    game.play();
    game.waitForStatus("White to play");
    game.boardKey(Qt::Key_Down);
    game.play();
    game.waitForStatus("Black to play");
    game.boardKey(Qt::Key_Right);
    if (i == 0) {
      expectAnnouncements({"Black played B1, capturing 1 stone. White to play"},
                          [&] {
                            game.play();
                            game.waitForStatus("White to play");
                          });
      game.press(QKeySequence::Undo);
      game.waitForStatus("Black to play");
      game.boardKey(Qt::Key_Up);
    }
  }
  expectAnnouncements({"Black played C1, capturing 2 stones. White to play"},
                      [&] {
                        game.play();
                        game.waitForStatus("White to play");
                      });
  assert(game.status->accessibleDescription() ==
         "Black played C1, capturing 2 stones.");
}

void checkLargeHistory() {
  const auto original = QApplication::font();
  auto font = original;
  font.setPixelSize(32);
  QApplication::setFont(font);
  GameHistory game;
  game.setPositionAt(1, Position{.black = {{3, 15}},
                                 .white = {},
                                 .lastMove = Move::place({3, 15})});
  game.result = {"White wins by 32.5 points", "W+32.5", true};
  HistoryDialog dialog(nullptr, game, {});
  dialog.resize(800, 550);
  dialog.show();
  dialog.gameSaved(false);
  QApplication::processEvents();
  assert(dialog.width() <= 800 && dialog.height() <= 550);
  auto list = dialog.findChild<QListWidget *>();
  auto board = dialog.findChild<QWidget *>("reviewBoard");
  assert(list->hasFocus() && !list->geometry().intersects(board->geometry()));
  QKeyEvent tab(QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier);
  QApplication::sendEvent(list, &tab);
  assert(board->hasFocus());
  for (auto button : dialog.findChildren<QPushButton *>()) {
    assert(dialog.rect().contains(button->geometry()));
    assert(button->width() >= button->sizeHint().width());
  }
  dialog.close();
  QApplication::setFont(original);
}

void checkHistoryFollowsLatestMove() {
  GameHistory game;
  HistoryDialog dialog(nullptr, game, {});
  auto review = dialog.findChild<QWidget *>("reviewBoard");
  assert(review &&
         review->accessibleName() == "Position under review, read-only");
  assert(review->accessibleDescription() == "K10, empty");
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

void WindowTest::resumeFrom(int move, QMessageBox::StandardButton answer) {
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
      auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
      assert(box && box->defaultButton() == box->button(QMessageBox::No));
      checkConfirmationDescription(box);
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

void WindowTest::checkResumeFromHistory() {
  newGame({"Gomoku", "Two players", "19", "Freestyle"});
  assert(board->accessibleName() == "Gomoku board, 19 by 19");
  play();
  assert(board->accessibleDescription() ==
         "K10, black stone, last move. White to play");
  boardKey(Qt::Key_Right);
  play();
  confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Discard);
  QTemporaryDir directory;
  assert(directory.isValid());
  gameFile(QKeySequence::Save, directory.filePath("original.sgf"));
  resumeFrom(2, QMessageBox::No);
  assert(window.windowTitle().endsWith("original.sgf"));
  assert(status->text() == "White wins by resignation");
  resumeFrom(2);
  assert(window.windowTitle() == "QtGo - Gomoku *");
  gameFile(QKeySequence::Save, {});
  assert(status->text() == "Black to play");
  resumeFrom(1);
  assert(status->accessibleDescription().isEmpty());
  assert(status->text() == "White to play");
  play();
  assert(status->text().contains("Occupied"));
  boardKey(Qt::Key_Left);
  play();
  reviewGame([&](QDialog &, QListWidget &list) {
    assert(list.count() == 3);
    press(QKeySequence::Copy);
    assert(QApplication::clipboard()->text() ==
           "Gomoku - 19x19 - Freestyle\nTwo players\n"
           "1. Black K10\n2. White J10\n");
  });
  press(QKeySequence::Undo);
  assert(status->text() == "White to play");
  resumeFrom(0);
  assert(status->text() == "Black to play");
  reviewGame([](QDialog &, QListWidget &list) { assert(list.count() == 1); });

  newGame({"Play as Black", "15"});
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

void WindowTest::checkHistory() {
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
      QApplication::sendEvent(dialog.focusWidget(), &event);
    };
    auto view = dialog.findChild<QWidget *>("reviewBoard");
    assert(view && view->isEnabled());
    const auto final = view->grab().toImage();
    key(Qt::Key_Tab);
    assert(dialog.focusWidget() == view && view->grab().toImage() != final);
    assert(view->accessibleDescription() == "H8, black stone");
    expectAnnouncements({"J8, white stone, last move"},
                        [&] { key(Qt::Key_Right); });
    assert(view->accessibleDescription() == "J8, white stone, last move");
    key(Qt::Key_Backtab, Qt::ShiftModifier);
    assert(dialog.focusWidget() == &list && list.currentRow() == 2);
    assert(view->grab().toImage() == final);
    assert(!button("Next")->isEnabled() && !button("Last")->isEnabled());
    assert(!button("Resume from here")->isEnabled());
    key(Qt::Key_Up);
    assert(button("Resume from here")->isEnabled());
    assert(list.currentRow() == 1 && view->grab().toImage() != final);
    key(Qt::Key_Tab);
    assert(dialog.focusWidget() == view);
    assert(view->accessibleDescription() == "J8, empty");
    for (auto code : {Qt::Key_Space, Qt::Key_Return, Qt::Key_Enter})
      key(code);
    assert(dialog.isVisible() && dialog.focusWidget() == view);
    assert(list.currentRow() == 1 &&
           view->accessibleDescription() == "J8, empty");
    key(Qt::Key_End);
    assert(list.currentRow() == 1 &&
           view->accessibleDescription() == "H8, black stone, last move");
    key(Qt::Key_Right);
    key(Qt::Key_Home);
    assert(view->accessibleDescription() == "H8, black stone, last move");
    const QPointF center = view->rect().center();
    QMouseEvent click(QEvent::MouseButtonPress, center, center, Qt::LeftButton,
                      Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(view, &click);
    assert(view->accessibleDescription() == "H8, black stone, last move");
    key(Qt::Key_Backtab, Qt::ShiftModifier);
    assert(dialog.focusWidget() == &list && list.currentRow() == 1);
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
        "Gomoku - 15x15 - Standard\nTwo players\n1. Black H8\n2. White J8\n");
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
  newGame({"Play as Black"});
  play();
  reviewGame([this](QDialog &, QListWidget &list) {
    assert(list.count() == 2);
    list.setCurrentRow(0);
    waitForStatus("Black to play");
    assert(list.count() == 3 && list.currentRow() == 0);
  });
  assert(status->text() == "Black to play");
}

void WindowTest::scoreGoGame() {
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

static void checkScrollableScore(WindowTest &game, QCheckBox *marks) {
  auto &window = game.window;
  auto scroll = window.findChild<QScrollArea *>();
  assert(scroll && scroll->isAncestorOf(marks));
  const auto original = window.size();
  window.resize(680, 440);
  QApplication::processEvents();
  const auto compact = window.size();
  const auto boardSize = game.board->size();

  game.press(Qt::Key_D);
  QApplication::processEvents();
  assert(window.size() == compact && scroll->isVisible());
  assert(window.rect().contains(scroll->geometry()));
  assert(game.history->geometry().bottom() < scroll->geometry().top());
  auto bar = scroll->verticalScrollBar();
  assert(bar->maximum() > 0 && bar->value() == 0);
  game.press(Qt::Key_PageDown);
  assert(bar->value() > 0 && window.focusWidget() == game.board);
  game.press(Qt::Key_PageUp);
  assert(bar->value() == 0);
  for (int i = 0; i < 8 && !marks->hasFocus(); ++i) {
    QKeyEvent tab(QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier);
    QApplication::sendEvent(window.focusWidget(), &tab);
  }
  QApplication::processEvents();
  assert(marks->hasFocus() && !marks->visibleRegion().isEmpty());
  assert(bar->value() > 0);
  game.press(Qt::Key_D);
  QApplication::processEvents();
  assert(window.size() == compact && game.board->size() == boardSize);

  game.board->setFocus();
  game.press(Qt::Key_D);
  QApplication::processEvents();
  assert(bar->value() == 0);
  window.resize(1000, 1200);
  QApplication::processEvents();
  assert(bar->maximum() == 0);
  game.press(Qt::Key_D);
  window.resize(original);
  QApplication::processEvents();
}

void WindowTest::checkScoreMarks() {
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
  assert(!showsLabel("Both players passed") && !showsLabel("Japanese rules") &&
         !showsLabel("Squares mark") && !marks->isVisible());
  expectAnnouncements(
      {"Score details. Both players passed. 22 moves. Japanese rules. "
       "6.5 komi. Points. Black 37, White 33.5. Territory. Black 36, White 27. "
       "Captures. Black 0, White 0. Dead opposing stones. Black 1, White 0."},
      [&] { press(Qt::Key_D); });
  assert(window.focusWidget() == board);
  assert(showsLabel("Both players passed  -  22 moves"));
  assert(showsLabel("Japanese rules") &&
         !showsLabel("Japanese rules  -  6.5 komi") && showsLabel("Komi") &&
         showsLabel("6.5"));
  assert(details->isChecked() && showsLabel("Territory") &&
         showsLabel("Captures") && showsLabel("Dead opposing stones") &&
         showsLabel("37") && showsLabel("33.5"));
  expectAnnouncements({}, [&] { press(Qt::Key_D, true); });
  assert(details->isChecked());
  assert(marks->isVisible() && marks->isChecked());
  assert(pass->isHidden() && setup->isVisible());
  assert(toggle->isVisible() && toggle->isChecked());
  marks->click();
  assert(!toggle->isChecked() && !marks->isChecked());
  toggle->trigger();
  assert(marks->isChecked());
  expectAnnouncements({"Score details closed."}, [&] { press(Qt::Key_D); });
  assert(!details->isChecked() && !showsLabel("Territory") &&
         !showsLabel("Both players passed") && !showsLabel("Japanese rules") &&
         !marks->isVisible() && toggle->isChecked());
  checkScrollableScore(*this, marks);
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
      return label->isVisible() && label->text() == "Black wins by 3.5 points";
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
  assert(showsLabel("Estimated score at resignation  -  Black +"));
  assert(showsLabel("Japanese rules") &&
         !showsLabel("Japanese rules  -  6.5 komi") && showsLabel("Komi") &&
         showsLabel("6.5"));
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
  assert(marks->isHidden() && !marks->isChecked() && button->text() == "Undo");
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

void WindowTest::checkGoActions() {
  assert(window.windowTitle() == "QtGo - Go");
  newGame({"Two players", "19"});
  waitForStatus("Black to play");
  assert(board->accessibleName() == "Go board, 19 by 19");
  play();
  waitForStatus("White to play");
  assert(board->accessibleDescription() ==
         "K10, black stone, last move. White to play");
  {
    ScopedPath missing("/nonexistent");
    history->setFocus();
    confirm(restart, QMessageBox::Ok);
    // Starting a replacement engine can fail while the original still works.
    QTimer warning;
    QObject::connect(&warning, &QTimer::timeout, [&] {
      auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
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
  expectAnnouncements({"Black resigned. White wins"},
                      [&] { confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Yes); });
  assert(status->text() == "White wins by resignation");
  assert(!showsLabel("Estimated score"));
  press(Qt::Key_D);
  assert(showsLabel("Estimated score at resignation  -  White +6.5"));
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

void WindowTest::checkGomokuActions() {
  press(Qt::Key_C);
  assert(coordinates->isChecked());
  newGame({"Gomoku", "Play as Black"});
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
  assert(status->text() == "White wins by resignation" && !resign->isEnabled());
  press(restart);
  assert(status->text() == "Black to play" && resign->isEnabled());
  confirm(restart, QMessageBox::No);
  assert(window.focusWidget() == board && status->text() == "Black to play");
}
