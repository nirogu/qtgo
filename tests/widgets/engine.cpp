#include "about_dialog.hpp"
#include "checks.hpp"
#include "fake_gnugo.hpp"
#include "window.hpp"
#include <QFile>
#include <QFileDialog>
#include <QScopedValueRollback>
#include <QStandardPaths>
#include <QTemporaryDir>

void checkGnuGoDiscovery() {
  FakeGnuGo engine("unused", {});
  const auto program = gnugo::resolve();
  assert(!program.isEmpty());
  QTemporaryDir first, second;
  assert(first.isValid() && second.isValid());
  const auto local = second.filePath("gnugo");
  const auto system = first.filePath("gnugo");
  assert(QFile::link(program, local));
  QScopedValueRollback directories(gnugo::fallbackDirectories,
                                   QStringList{first.path(), second.path()});
  assert(gnugo::resolve() == program);
  assert(gnugo::resolve(local) == local);

  ScopedPath missing("/nonexistent");
  assert(gnugo::resolve() == local);
  assert(QFile::link(program, system));
  assert(gnugo::resolve() == system);
  assert(gnugo::resolve(local) == local);
  assert(QFile::remove(local));
  assert(gnugo::resolve(local).isEmpty());
  assert(QFile::remove(system));
  assert(gnugo::resolve().isEmpty());
}

void checkGnuGoVersionProbe() {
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

void checkGomokuFallback(QSettings &store) {
  ScopedPath missing("/nonexistent");
  store.setValue("game", "go");
  MainWindow window(store);
  assert(window.windowTitle() == "QtGo - Gomoku");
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

void checkGnuGoSelection() {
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
    assert(waitUntil([&] { return shows(text); }));
  };
  assert(shows("QtGo will run the selected file"));
  waitForMessage("GNU Go 3.8 detected");
  assert(ok->isEnabled() && path->text() == program);

  // Switching to custom must not validate the automatic executable.
  picker.findChildren<QRadioButton *>().last()->click();
  assert(path->text().isEmpty() && !ok->isEnabled());
  assert(shows("Select the GNU Go program"));

  auto browse = mainButton(picker, "&Browse...");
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

  // Automatic detection must also wait for a successful version check.
  assert(QFile::link(invalid.fileName(), directory.filePath("gnugo")));
  {
    ScopedPath invalidPath(QFile::encodeName(directory.path()));
    picker.findChild<QRadioButton *>()->click();
    assert(shows("Checking GNU Go") && !ok->isEnabled());
    waitForMessage("Could not verify GNU Go");
    assert(!ok->isEnabled());
  }

  {
    ScopedPath missing("/nonexistent");
    GnuGoDialog automatic(nullptr, store);
    assert(automatic.findChild<QDialogButtonBox *>()
               ->button(QDialogButtonBox::Ok)
               ->isEnabled());
  }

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

void checkCustomGnuGo() {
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
    auto locate = mainButton(*dialog, "Locate GNU Go...");
    QTimer::singleShot(0, [] {
      auto picker =
          dynamic_cast<GnuGoDialog *>(QApplication::activeModalWidget());
      assert(picker);
      picker->reject();
    });
    locate->click();
    assert(locate->isVisible() &&
           dialog->collectSettings().game == GameType::Gomoku);

    QTimer::singleShot(0, [&] {
      auto picker =
          dynamic_cast<GnuGoDialog *>(QApplication::activeModalWidget());
      assert(picker);
      auto ok =
          picker->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
      picker->selectFile(directory.path());
      assert(!ok->isEnabled());
      picker->selectFile(program);
      assert(waitUntil([&] { return ok->isEnabled(); }));
      assert(gnugo::executable(store).isEmpty());
      ok->click();
    });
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
  assert(fallback.windowTitle() == "QtGo - Gomoku");
  auto menu = fallback.findChild<QMenuBar *>()->actions().at(2)->menu();
  for (bool save : {false, true}) {
    QTimer::singleShot(0, [save] {
      auto picker =
          dynamic_cast<GnuGoDialog *>(QApplication::activeModalWidget());
      assert(picker);
      auto buttons = picker->findChild<QDialogButtonBox *>();
      assert(!buttons->button(QDialogButtonBox::Ok)->isEnabled());
      picker->findChild<QRadioButton *>()->click();
      assert(waitUntil(
          [&] { return buttons->button(QDialogButtonBox::Ok)->isEnabled(); }));
      buttons->button(save ? QDialogButtonBox::Ok : QDialogButtonBox::Cancel)
          ->click();
    });
    menu->actions().first()->trigger();
    assert(store.contains(gnugo::preference) != save);
  }
  assert(gnugo::executable(store) == gnugo::resolve());
}

void checkCloseDuringGoMove() {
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

void checkChineseScoreDetails() {
  QTemporaryDir directory;
  QSettings store(directory.filePath("game.ini"), QSettings::IniFormat);
  store.setValue("Go/size", 9);
  store.setValue("Go/rules", "chinese");
  store.setValue("Go/handicap", 2);
  store.setValue("Go/level", 0);
  {
    store.setValue("computer", "none");
    FakeGnuGo engine("final_score", "= W+0.5");
    WindowTest game(store);
    game.waitForStatus("White to play");
    game.press(Qt::Key_P);
    game.waitForStatus("Black to play - Opponent passed");
    game.press(Qt::Key_P);
    game.waitForStatus("White wins by 0.5 points");
    expectAnnouncements(
        {"Score details. Both players passed. 2 moves. Chinese rules. "
         "0.5 komi. 2 handicap stones. Points. Black 3, White 3.5. "
         "Territory. Black 1, White 1. Living stones. Black 2, White 0. "
         "Handicap compensation. Black 0, White 2."},
        [&] { game.press(Qt::Key_D); });
    assert(game.showsLabel("Handicap compensation") &&
           game.showsLabel("Total"));
  }
  store.setValue("computer", "white");
  FakeGnuGo engine("genmove white", "= RESIGN");
  WindowTest test(store);
  test.waitForStatus("Black wins by resignation");
  assert(!test.showsLabel("Estimated score") &&
         !test.showsLabel("Chinese rules"));
  auto details = mainButton(test.window, "Score details");
  details->setFocus();
  expectAnnouncements(
      {"Score details. Estimated score at resignation. White leads by 4.2. "
       "1 move. Chinese rules. 0.5 komi. 2 handicap stones. GNU Go plays White "
       "at level 0. The marks differ from GNU Go's estimate, so totals are "
       "hidden. Territory. Black 1, White 1. Living stones. Black 2, White 0."},
      [&] {
        for (auto type : {QEvent::KeyPress, QEvent::KeyRelease}) {
          QKeyEvent space(type, Qt::Key_Space, Qt::NoModifier);
          QApplication::sendEvent(details, &space);
        }
      });
  assert(test.window.focusWidget() == details);
  assert(test.showsLabel(
      "Estimated score at resignation  -  White +4.2  -  1 move"));
  assert(test.showsLabel("Chinese rules  -  2 handicap stones  -  "
                         "GNU Go plays White at level 0"));
  assert(test.showsLabel("Living stones") && !test.showsLabel("Captures") &&
         !test.showsLabel("Dead opposing stones") &&
         test.showsLabel("The marks differ from GNU Go's estimate") &&
         !test.showsLabel("Total"));
}

void checkCloseDuringScoring() {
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

void checkEngineFailureBeforeFirstMove() {
  QTemporaryDir directory;
  QSettings store(directory.filePath("game.ini"), QSettings::IniFormat);
  FakeGnuGo engine("clear_board", {});
  WindowTest test(store);
  test.waitForStatus("GNU Go stopped - Start a new game");
  assert(!menuCommand(test.window, QKeySequence::Save)->isEnabled());
  assert(mainButton(test.window, "New game")->isVisible());
  assert(test.window.close());
}

void checkSaveAfterEngineFailure() {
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
