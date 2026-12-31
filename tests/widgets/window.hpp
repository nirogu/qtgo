#pragma once
#include "mainwindow.hpp"
#include <QAccessible>
#include <QApplication>
#include <QClipboard>
#include <QMessageBox>
#include <QTimer>
#include <algorithm>
#include <cassert>
#include <functional>

inline void selectOption(QWidget &dialog, const QString &text) {
  for (auto box : dialog.findChildren<QComboBox *>()) {
    if (!box->isHidden() && box->findText(text) >= 0) {
      box->setCurrentText(text);
      box->activated(box->currentIndex());
      return;
    }
  }
  assert(false && "Missing dialog option");
}

inline QAction *menuCommand(QWidget &window, QKeySequence key) {
  for (auto action : window.findChildren<QAction *>())
    if (action->shortcut() == key)
      return action;
  qFatal("Missing menu command: %s", qPrintable(key.toString()));
}

inline QPushButton *mainButton(QWidget &window, const QString &name) {
  for (auto button : window.findChildren<QPushButton *>())
    if (button->text() == name)
      return button;
  qFatal("Missing button: %s", qPrintable(name));
}

inline QString copySystemReport(QPushButton *copy) {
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

inline void checkConfirmationDescription(QMessageBox *box) {
  const auto accessible = QAccessible::queryAccessibleInterface(box);
  assert(accessible && !box->text().isEmpty());
  const auto description = accessible->text(QAccessible::Description);
  if (box->informativeText().isEmpty())
    assert(description == box->text());
  else
    assert(description == box->text() + " " + box->informativeText());
}

inline void answerPrompt(QMessageBox::StandardButton answer) {
  if (answer == QMessageBox::NoButton)
    return;
  QTimer::singleShot(0, [answer] {
    auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
    if (!box || !box->button(answer))
      qFatal("Expected button %d, got %s", int(answer),
             box ? qPrintable(box->text()) : "no prompt");
    if (box->icon() == QMessageBox::Question)
      checkConfirmationDescription(box);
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

  void scoreGoGame();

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
                  QMessageBox::StandardButton answer = QMessageBox::Yes);

  void checkUserManual();
  void checkMenus();

  void checkResumeFromHistory();
  void checkHistory();

  void checkScoreMarks();
  void checkGoActions();
  void checkGomokuActions();

  void gameFile(QKeySequence shortcut, const QString &path,
                QMessageBox::StandardButton replace = QMessageBox::NoButton,
                const QString &error = {});
  QString checkMatchingSave(const QString &path);
  static void chooseSave(const QString &path,
                         const std::function<void()> &afterSelection = {});
  void checkSaveBeforeLeaving(QSettings &store);
  void checkSaveDuringReply();
  void checkSaveDuringWinningReply();
  void checkCloseAfterResignation();
  void checkSaveOverLoad();
  void checkComputerOpeningPrompt();
  static void writeFixture(const QString &path, const QByteArray &data);
  void checkInvalidSgfFiles();
  void checkGomokuSaveAndLoad(QSettings &store);
  void checkGoMoveLimit();
  void checkGoSaveAndLoad();
};
