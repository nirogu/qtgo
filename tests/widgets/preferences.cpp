#include "checks.hpp"
#include "window.hpp"
#include <QSet>
#include <QStandardPaths>

void checkFooterLayout(QSettings &store) {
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

void checkPreferencesAcrossWindows(const QString &path) {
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
    assert(next.window.windowTitle() == "QtGo - Gomoku");
    assert(next.coordinates->isChecked());
    assert(next.status->text() == "Black to play");
    next.play();
    assert(next.status->text() == "White to play");
    QTimer::singleShot(0, [] {
      auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      assert(dialog);
      selectOption(*dialog, "Standard");
      selectOption(*dialog, "Play as White");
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

void checkBoardAppearance(QSettings &store) {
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

void checkRestoreDefaults(QSettings &store, bool resizeAfterReset) {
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
    auto menu = first.findChild<QMenuBar *>()->actions().at(2)->menu();
    auto sounds = menu->actions().at(1);
    assert(sounds->text() == "&Stone sounds" && sounds->isCheckable());
    assert(!sounds->isChecked() && !first.findChild<QSoundEffect *>());
    sounds->trigger();
    assert(preferences::readBool(store, "stoneSounds"));
    assert(first.findChild<QSoundEffect *>());
    first.move(21, 34);
    first.resize(540, 500);
    first.close();
  }
  WindowTest test(store);
  assert(test.window.windowTitle() == "QtGo - Gomoku");
  const auto geometry = test.window.geometry();
  test.play();

  auto menu = test.window.findChild<QMenuBar *>()->actions().at(2)->menu();
  assert(menu->title() == "&Settings");
  assert(menu->actions().at(1)->isChecked());
  auto sound = test.window.findChild<QSoundEffect *>();
  assert(sound && QFile::exists(":" + sound->source().path()));
  auto restore = menu->actions().last();
  assert(restore->text() == "&Restore defaults...");
  for (bool confirm : {false, true}) {
    QTimer::singleShot(0, [confirm] {
      auto prompt =
          qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
      assert(prompt &&
             prompt->defaultButton() == prompt->button(QMessageBox::Cancel));
      checkConfirmationDescription(prompt);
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
    assert(menu->actions().at(1)->isChecked() == !confirm);
    assert(bool(test.window.findChild<QSoundEffect *>()) == !confirm);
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
