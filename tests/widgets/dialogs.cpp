#include "about_dialog.hpp"
#include "checks.hpp"
#include "helpers.hpp"
#include "new_game_dialog.hpp"
#include "window.hpp"
#include <QDesktopServices>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTextBrowser>

void checkRuleChanges() {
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
      if (auto control = qobject_cast<Control *>(field->buddy()))
        return control;
  qFatal("Missing setup control: %s", qPrintable(label));
}

void checkSetupSections() {
  NewGameDialog dialog(nullptr, {}, true);
  dialog.show();
  QApplication::processEvents();
  auto sections = dialog.findChildren<QToolButton *>();
  assert(sections.size() == 2);
  auto advanced = sections.first();
  auto about = sections.last();
  auto komi = dialog.findChild<QDoubleSpinBox *>();
  auto level = setupControl(dialog, "Computer level");
  auto gomokuLevel = setupControl<QComboBox>(dialog, "Computer level");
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
  assert(neverResign->text() == "Computer never resigns");
  assert(!visibleText("<b>Rules</b>") && !visibleText("<b>Computer</b>"));
  assert(!komi->isVisible() && visibleText("Ko: Simple"));
  assert(!visibleText("Japanese rules"));
  const int initialWidth = dialog.width();
  toggle(advanced);
  assert(dialog.width() == initialWidth);
  assert(komi->isVisible() && !visibleText("Ko: Simple"));
  selectOption(dialog, "Situational superko");
  komi->setValue(4.5);
  toggle(advanced);
  assert(dialog.width() == initialWidth);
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
         visibleText("exactly five") && !visibleText("Standard"));
  selectOption(dialog, "Freestyle");
  assert(visibleText("five or more"));
  selectOption(dialog, "Forbidden overlines");
  assert(visibleText("Longer lines are forbidden"));
  assert(gomokuLevel->isHidden() && !visibleText("Computer"));
  selectOption(dialog, "Play as White");
  assert(level->isHidden() && neverResign->isHidden());
  assert(gomokuLevel->isVisible() && visibleText("Computer level"));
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

void checkScrollableSetup() {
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
  // Switching games must restore the expanded form without moving focus.
  const auto expanded = dialog.size();
  auto game = setupControl<QComboBox>(dialog, "Game");
  game->setFocus();
  for (auto key : {Qt::Key_Down, Qt::Key_Up}) {
    QKeyEvent change(QEvent::KeyPress, key, Qt::NoModifier);
    QApplication::sendEvent(game, &change);
    QApplication::processEvents();
    assert(game->hasFocus());
    assert(dialog.findChild<QDoubleSpinBox *>()->isVisible() ==
           (key == Qt::Key_Up));
  }
  assert(dialog.size() == expanded);
  // Exercise scrolling even on a tall screen.
  dialog.resize(dialog.width(), 400);
  QApplication::processEvents();
  assert(scroll->verticalScrollBar()->maximum() > 0);
  const auto controls = buttons->geometry();
  assert(dialog.rect().contains(controls) && buttons->isVisible());
  scroll->verticalScrollBar()->setValue(0);
  auto last = dialog.findChild<QCheckBox *>();
  setupControl(dialog, "Computer level")->setFocus();
  QKeyEvent tab(QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier);
  QApplication::sendEvent(dialog.focusWidget(), &tab);
  QApplication::processEvents();
  assert(last->hasFocus() && scroll->verticalScrollBar()->value() > 0);
  assert(buttons->geometry() == controls);
}

void checkNewGameButtonOrder() {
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
      auto level = setupControl<QComboBox>(dialog, "Computer level");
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

static void checkLicenses(QPushButton *button) {
  bool opened = false;
  QTimer::singleShot(0, button, [&opened] {
    auto dialog = QApplication::activeModalWidget();
    assert(dialog && dialog->windowTitle() == "Third-party licenses");
    auto box = dialog->findChild<QComboBox *>();
    auto text = dialog->findChild<QPlainTextEdit *>();
    assert(box && !box->accessibleName().isEmpty());
    assert(text && text->isReadOnly() && text->tabChangesFocus());
    assert(text->toPlainText().contains("GNU LESSER GENERAL PUBLIC LICENSE"));
    QApplication::processEvents();
    box->setFocus();
    QKeyEvent down(QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier);
    QApplication::sendEvent(box, &down);
    assert(text->toPlainText().contains("GNU GENERAL PUBLIC LICENSE"));
#ifdef Q_OS_WIN
    QApplication::sendEvent(box, &down);
    assert(
        text->toPlainText().contains("Copyright (C) 2019 The Qt Company Ltd."));
#endif
    QKeyEvent tab(QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier);
    QApplication::sendEvent(box, &tab);
    assert(dialog->focusWidget() == text);
    opened = true;
    QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QApplication::sendEvent(text, &escape);
  });
  for (auto type : {QEvent::KeyPress, QEvent::KeyRelease}) {
    QKeyEvent space(type, Qt::Key_Space, Qt::NoModifier);
    QApplication::sendEvent(button, &space);
  }
  assert(opened);

  QTemporaryDir dir;
  assert(dir.isValid() && QDir(dir.path()).mkdir("qt"));
  for (const auto &name : {"ThirdParty.txt", "qt/Sources.txt", "qt/qtbase.txt",
                           "qt/GPL-3.0-only.txt"}) {
    QFile file(dir.filePath(name));
    assert(file.open(QIODevice::WriteOnly) && file.write(name) > 0);
  }
  LicensesDialog installed(nullptr, dir.path());
  auto box = installed.findChild<QComboBox *>();
  auto text = installed.findChild<QPlainTextEdit *>();
  assert(box->findText("GPL-3.0-only") == -1);
  box->setCurrentText("Bundled software");
  assert(text->toPlainText() == "ThirdParty.txt");
  box->setCurrentText("Sources");
  assert(text->toPlainText() == "qt/Sources.txt");
  box->setCurrentText("qtbase");
  assert(text->toPlainText() == "qt/qtbase.txt");
}

void checkAboutDialog() {
  AboutDialog dialog(nullptr);
  const auto labels = dialog.findChildren<QLabel *>();
  assert(labels.size() == 5 && !labels.first()->pixmap().isNull());
  auto info = labels.at(1);
  assert(info->alignment() == Qt::AlignCenter);
  assert(info->text().contains("QtGo " QTGO_VERSION));
  assert(info->text().contains("ISC License"));
  assert(!info->text().contains("Qt version"));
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
  checkLink(labels.at(3),
            "<a href='mailto:code@nicolasrojas.me'>Nicolas Rojas</a>",
            "Copy email address", "code@nicolasrojas.me");
  assert(labels.at(4)->text().contains("GNU LGPL version 3"));
  assert(labels.at(4)->text().contains("© The Qt Company Ltd."));
  dialog.show();
  QApplication::processEvents();
  auto licenses = mainButton(dialog, "Third-party licenses");
  assert(licenses->focusPolicy() & Qt::TabFocus);
  licenses->setFocus();
  checkLicenses(licenses);
  assert(dialog.focusWidget() == licenses);
  QKeyEvent tab(QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier);
  QApplication::sendEvent(licenses, &tab);
  assert(dialog.focusWidget() == mainButton(dialog, "Copy system info"));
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
  assert(waitUntil([&] { return copy->isEnabled(); }, 4000));
  assert(copy->text() == "Copy system info");
  ScopedPath missing("/nonexistent");
  copy->click();
  assert(
      QApplication::clipboard()->text().endsWith("GNU Go version: Not found"));
}

void WindowTest::checkUserManual() {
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
  assert(search->placeholderText().contains(
      QKeySequence(QKeySequence::Find).toString(QKeySequence::NativeText)));
  auto topic = reader->textCursor().position();
  auto findNext = [&](const QStringList &expected) {
    expectAnnouncements(expected, [&] {
      QKeyEvent enter(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
      QApplication::sendEvent(search, &enter);
    });
    assert(search->hasFocus());
  };
  findNext({});
  assert(reader->textCursor().position() == topic);
  assert(dialog->findChild<QLabel *>()->text().isEmpty());

  search->setText("Ctrl+F");
  findNext({"Ctrl+F in the manual"});
  assert(reader->textCursor().selectedText() == search->text());
  assert(reader->textCursor().selectionStart() > topic);

  search->setText("Positional superko");
  findNext({"Back to the beginning. Japanese rules default to Simple ko and "
            "Chinese rules to Positional superko."});
  assert(reader->textCursor().selectedText() == search->text());
  assert(reader->textCursor().selectionStart() < topic);
  search->setText("no such topic");
  findNext({"No matches"});
  assert(dialog->findChild<QLabel *>()->text() == "No matches");

  reader->setPlainText("First match. Second match. " +
                       QString("Before ").repeated(20) + "match" +
                       QString(" after").repeated(20) + ".");
  search->setText("match");
  findNext({"First match."});
  findNext({"Second match."});
  findNext({QString("Before ").repeated(11) + "match" +
            QString(" after").repeated(11)});
  findNext({"Back to the beginning. First match."});

  QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
  QApplication::sendEvent(search, &escape);
  assert(!dialog->isVisible());
  menuCommand(window, Qt::Key_F1)->trigger();
  assert(dialog->isVisible());
  dialog->close();
}

void WindowTest::checkMenus() {
  assert(coordinates && coordinates->isVisible() && !coordinates->isChecked());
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
  assert(about->text() == "&About" && about->menuRole() == QAction::AboutRole);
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
  auto checkCommand = [&](QMenu *menu, QKeySequence key, const QString &label) {
    auto action = menuCommand(window, key);
    assert(menu->actions().contains(action));
    assert(action->text().remove('&') == label);
  };
  checkCommand(game, QKeySequence::New, "New game...");
  checkCommand(game, restart, "Restart");
  checkCommand(game, QKeySequence::Open, "Load...");
  checkCommand(game, QKeySequence::Save, "Save");
  checkCommand(game, QKeySequence::SaveAs, "Save As...");
  checkCommand(game, Qt::CTRL | Qt::Key_R, "Resign");
  checkCommand(game, quit, "Quit");
  assert(menuCommand(window, quit)->menuRole() == QAction::QuitRole);
#ifdef Q_OS_MACOS
  assert(historyShortcut != (Qt::CTRL | Qt::Key_H));
#endif
  checkCommand(view, Qt::Key_C, "Coordinates");
  checkCommand(view, Qt::Key_S, "Score marks");
  checkCommand(view, historyShortcut, "History");

  newGame({"Gomoku", "Two players"});
  auto setup = mainButton(window, "New game");
  auto pass = mainButton(window, "Pass");
  assert(setup->isHidden() && pass->isHidden() && history->isVisible());
  assert(history->toolTip().contains(menuCommand(window, historyShortcut)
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
