#include "checks.hpp"
#include "helpers.hpp"
#include "sgf_dialog.hpp"
#include "window.hpp"
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <sys/stat.h>

void checkSgfSaveLimit() {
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
  assert(saveSgf(nullptr, record) == path);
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
    assert(saveSgf(nullptr, record).isEmpty() && warned);
  };
  checkLimit("1000 moves");
  game = {};
  game.result = parseGoScore(QString(SavedGame::maxBytes / 2, u'é'));
  checkLimit("1 MiB");
}

void checkSgfFileFailures() {
  QTemporaryDir directory;
  assert(directory.isValid());
  const auto path = directory.filePath("game.sgf");
  QFile missing(path);
  assert(!openSgf(missing) && !missing.isOpen());
#ifdef Q_OS_WIN
  QFile device("NUL");
  assert(!openSgf(device) && !device.isOpen());
#else
  assert(!isRegularFile(-1));
#endif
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

void WindowTest::gameFile(QKeySequence shortcut, const QString &path,
                          QMessageBox::StandardButton replace,
                          const QString &error) {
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
             (shortcut != QKeySequence::Open));
      if (shortcut != QKeySequence::Open)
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
      if (shortcut != QKeySequence::Open && !error.isEmpty() &&
          !QFile::exists(path))
        assert(QDir().mkdir(path));
    } else if (auto box = qobject_cast<QMessageBox *>(modal)) {
      if (box->icon() == QMessageBox::Question) {
        assert(!confirmed && box->button(replace));
        assert(box->defaultButton() == box->button(QMessageBox::Cancel));
        checkConfirmationDescription(box);
        confirmed = true;
        box->button(replace)->click();
      } else {
        assert(!warned && !error.isEmpty() && box->text().contains(error));
        if (error == "skipped some information") {
          assert(box->detailedText().contains("side variations"));
          assert(box->detailedText().contains("player names"));
          assert(box->informativeText().contains("Save to a new file"));
        }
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

QString WindowTest::checkMatchingSave(const QString &path) {
  const auto historyPath = path + ".history.sgf";
  reviewGame([&](QDialog &dialog, QListWidget &list) {
    // Saving from an earlier move includes the whole game and keeps focus.
    list.setCurrentRow(0);
    gameFile(QKeySequence::SaveAs, historyPath);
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

void WindowTest::chooseSave(const QString &path,
                            const std::function<void()> &afterSelection) {
  QTimer::singleShot(0, [path, afterSelection] {
    auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
    assert(box && box->button(QMessageBox::Save));
    checkConfirmationDescription(box);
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

void WindowTest::checkSaveBeforeLeaving(QSettings &store) {
  QTemporaryDir directory;
  assert(directory.isValid());
  newGame({"Gomoku", "Two players", "15"});
  play();
  history->setFocus();
  QTimer::singleShot(0, [] {
    auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
    assert(box && box->defaultButton() == box->button(QMessageBox::Cancel));
    checkConfirmationDescription(box);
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

void WindowTest::checkSaveDuringReply() {
  QTemporaryDir directory;
  assert(directory.isValid());
  newGame({"Gomoku", "Play as Black"});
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
  answerPrompt(QMessageBox::Save);
  assert(window.close());
  QFile saved(path);
  assert(saved.open(QIODevice::ReadOnly));
  assert(SgfReader::read(saved.readAll()).replay.moves.size() == 2);
}

void WindowTest::checkSaveDuringWinningReply() {
  QTemporaryDir directory;
  const auto position = directory.filePath("position.sgf");
  writeFixture(position, "(;GM[4]QC[white];B[aa];W[ba];B[ac];W[bb];B[ae];W[bc];"
                         "B[ag];W[bd]C[note])");
  gameFile(QKeySequence::Open, position, QMessageBox::NoButton, "annotations");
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

void WindowTest::checkCloseAfterResignation() {
  newGame({"Gomoku", "Two players"});
  play();
  confirm(Qt::CTRL | Qt::Key_R, QMessageBox::Discard);
  assert(status->text() == "Black wins by resignation");
  assert(window.close());
}

void WindowTest::checkSaveOverLoad() {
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

void WindowTest::checkComputerOpeningPrompt() {
  newGame({"Gomoku", "Play as White"});
  waitForStatus("White to play");
  confirm(restart, QMessageBox::No);
  QTemporaryDir directory;
  gameFile(QKeySequence::Save, directory.filePath("opening.sgf"));
  assert(window.close());
}

void WindowTest::writeFixture(const QString &path, const QByteArray &data) {
  QFile file(path);
  assert(file.open(QIODevice::WriteOnly) && file.write(data) == data.size());
}

void WindowTest::checkInvalidSgfFiles() {
  QTemporaryDir directory;
  assert(directory.isValid());
  const auto broken = directory.filePath("broken.sgf");
  newGame({"Gomoku", "Two players"});
  play();
  boardKey(Qt::Key_Right);
  play();
#ifndef Q_OS_WIN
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
           "readable SGF file");
#endif
  writeFixture(broken, "invalid");
  gameFile(QKeySequence::Open, broken, QMessageBox::NoButton, "Invalid");
  writeFixture(broken, "(;FF[4]GM[4]SZ[15]RU[Standard];B[ao];W[ao])");
  gameFile(QKeySequence::Open, broken, QMessageBox::Discard, "Invalid Gomoku");
  writeFixture(broken, "(;GM[4]RU[Renju])");
  gameFile(QKeySequence::Open, broken, QMessageBox::NoButton,
           "Unsupported Gomoku rules");
  reviewGame([](QDialog &, QListWidget &list) { assert(list.count() == 3); });
  writeFixture(broken, "(;GM[4]SZ[15];B[hh]C[note](;W[ig])(;W[ff]))");
  gameFile(QKeySequence::Open, broken, QMessageBox::Discard, "side variations");
  writeFixture(
      broken,
      "(;GM[4]SZ[15]PB[A]GC[notes];B[hh]C[note](;W[ig])(;W[ff]))(;GM[4])");
  gameFile(QKeySequence::Open, broken, QMessageBox::NoButton,
           "skipped some information");
  gameFile(QKeySequence::Save, {});
  reviewGame([](QDialog &, QListWidget &list) {
    assert(list.count() == 3 && list.item(2)->text() == "2. White J9");
  });
}

void WindowTest::checkGomokuSaveAndLoad(QSettings &store) {
  QTemporaryDir directory;
  assert(directory.isValid());
  const auto path = directory.filePath("saved.sgf");
  const auto broken = directory.filePath("broken.sgf");
  newGame({"Gomoku", "Two players", "19", "Freestyle"});
  play();
  gameFile(QKeySequence::Save, {});
  gameFile(QKeySequence::Save, path);
  assert(window.windowTitle() == "QtGo - Gomoku - saved.sgf");
  const auto localHistorySave = checkMatchingSave(path);
  boardKey(Qt::Key_Right);
  play();
  reviewGame([&](QDialog &, QListWidget &list) {
    list.setCurrentRow(1);
    assert(window.windowTitle().endsWith(" *"));
    gameFile(QKeySequence::SaveAs, {});
    assert(list.currentRow() == 1);
    const auto retry = directory.filePath("retry.sgf");
    gameFile(QKeySequence::SaveAs, retry, QMessageBox::NoButton,
             "Could not save");
    assert(list.currentRow() == 1 && QDir().rmdir(retry));
    gameFile(QKeySequence::SaveAs, retry);
    assert(list.currentRow() == 1 && QFile::exists(retry));
  });
  assert(window.windowTitle() == "QtGo - Gomoku - retry.sgf");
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

  newGame({"Standard", "15", "Play as Black"});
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
  press(QKeySequence::Save);
  QFile updated(localHistorySave);
  assert(updated.open(QIODevice::ReadOnly));
  assert(updated.readAll().contains("RE[W+R]"));
  const auto resigned = directory.filePath("resigned.sgf");
  gameFile(QKeySequence::SaveAs, resigned);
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

  writeFixture(broken,
               "(;GM[4]RE[W+];B[aa];W[ab];B[ca];W[bb];B[ea];W[cb];B[ga];W[db];"
               "B[ia];W[eb])");
  gameFile(QKeySequence::Open, broken);
  assert(status->text() == "White wins");
  writeFixture(broken, "(;GM[4]RE[0];B[hh])");
  gameFile(QKeySequence::Open, broken, QMessageBox::NoButton,
           "disagrees with the board");
  assert(status->text() == "White to play");
}

void WindowTest::checkGoMoveLimit() {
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
  gameFile(QKeySequence::SaveAs, copy);
  QFile file(copy);
  assert(file.open(QIODevice::ReadOnly));
  const auto saved = SgfReader::read(file.readAll());
  assert(saved.error.isEmpty() &&
         saved.replay.moves.size() == SavedGame::maxMoves &&
         saved.replay.moves.last() == passMove);
}

void WindowTest::checkGoSaveAndLoad() {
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
    auto file = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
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
  assert(window.windowTitle() == "QtGo - Gomoku" &&
         status->text() == "Black to play");
  writeFixture(broken, "(;SZ[9]KM[6.5]RE[B+5];B[];W[]TB[aa]TW[aa]QD[cc])");
  gameFile(QKeySequence::Open, broken, QMessageBox::NoButton,
           "a result that disagrees with the board");
  assert(status->text() == "White wins by 6.5 points");
  assert(!menuCommand(window, Qt::Key_S)->isVisible());
  writeFixture(broken, "(;SZ[9]RE[W+1];B[aa];W[];B[]QD[bb])");
  gameFile(QKeySequence::Open, broken, QMessageBox::NoButton,
           "score marks that disagree with the board");
  assert(status->text() == "Saved score - White wins by 1 point");
  assert(!menuCommand(window, Qt::Key_S)->isVisible());
  auto details = mainButton(window, "Score details");
  assert(details->isVisible() && !details->isChecked());
  expectAnnouncements(
      {"Score details. Both players passed. 3 moves. Japanese rules. "
       "6.5 komi. Score breakdown unavailable."},
      [&] { details->click(); });
  assert(showsLabel("Japanese rules  -  6.5 komi") &&
         showsLabel("Both players passed") && !showsLabel("Territory"));
  writeFixture(broken, "(;FF[4]GM[1]SZ[9]RU[Japanese];B[ai];W[ai])");
  // The same E/F columns and dead B5 stone as the keyboard scoring test.
  const auto fixture = directory.filePath("score.sgf");
  writeFixture(fixture,
               "(;SZ[9]RE[B+3.5];B[ea];W[fa];B[eb];W[fb];B[ec];W[fc]"
               ";B[ed];W[fd];B[ee];W[fe];B[ef];W[ff];B[eg];W[fg]"
               ";B[eh];W[fh];B[ei];W[fi];B[];W[be];B[];W[]TB[aa]TW[ii]QD[be])");
  gameFile(QKeySequence::Open, fixture);
  assert(status->text() == "Saved score - Black wins by 3.5 points");
  assert(!details->isChecked() && !showsLabel("Japanese rules"));
  press(Qt::Key_D);
  assert(details->isChecked() &&
         showsLabel("The marks differ from the recorded score") &&
         !showsLabel("Total"));
  press(Qt::Key_D);
  QApplication::processEvents();
  const auto scored = board->grab().toImage();
  gameFile(QKeySequence::SaveAs, goPath);
  const auto goHistorySave = checkMatchingSave(goPath);
  gameFile(QKeySequence::Open, goPath);
  assert(board->grab().toImage() == scored);
  gameFile(QKeySequence::Open, path);
  assert(window.windowTitle() ==
         "QtGo - Gomoku - " + QFileInfo(path).fileName());
  assert(details->isHidden());
  gameFile(QKeySequence::Open, broken, QMessageBox::NoButton,
           "could not restore");
  assert(status->text() == "White to play");
  gameFile(QKeySequence::Open, goHistorySave);
  assert(window.windowTitle() ==
         "QtGo - Go - " + QFileInfo(goHistorySave).fileName());
  assert(status->text() == "Saved score - Black wins by 3.5 points");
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
  gameFile(QKeySequence::SaveAs, goResigned);
  gameFile(QKeySequence::Open, goResigned);
  assert(status->text() == "Black wins by resignation");
  assert(!showsLabel("Estimated score"));
  press(Qt::Key_D);
  assert(showsLabel("Estimated score at resignation  -  Black +"));
  assert(menuCommand(window, Qt::Key_S)->isChecked());
  reviewGame([](QDialog &, QListWidget &list) {
    assert(list.count() == 23 && list.item(21)->text() == "21. Black Pass");
    assert(list.currentItem()->text() == "22. White Resign");
  });
  press(QKeySequence::Undo);
  waitForStatus("White to play - Opponent passed");
  press(Qt::Key_P);
  waitForStatus("Black wins by 3.5 points");

  // The result ends play even with a computer turn pending and no passes.
  writeFixture(fixture, "(;SZ[9]QC[black]RE[W+5.5];B[cc];W[gg]TB[aa])");
  gameFile(QKeySequence::Open, fixture);
  assert(status->text() == "Saved score - White wins by 5.5 points");
  press(Qt::Key_D);
  assert(showsLabel("2 moves") && !showsLabel("Both players passed") &&
         !showsLabel("Estimated") && showsLabel("Total"));
  const auto copyPath = directory.filePath("copy.sgf");
  gameFile(QKeySequence::SaveAs, copyPath);
  gameFile(QKeySequence::Open, copyPath);
  assert(status->text() == "Saved score - White wins by 5.5 points");
  assert(menuCommand(window, Qt::Key_S)->isChecked());
  reviewGame([](QDialog &, QListWidget &list) {
    assert(list.count() == 3 && list.currentItem()->text() == "2. White G3");
  });
  press(QKeySequence::Undo);
  waitForStatus("White to play");
  assert(details->isHidden() && !menuCommand(window, Qt::Key_S)->isVisible());
  gameFile(QKeySequence::Open, copyPath, QMessageBox::Discard);
  resumeFrom(1);
  assert(status->text() == "White to play" && window.focusWidget() == board);

  writeFixture(broken, "(;SZ[9]RU[Chinese]RE[?];B[dd];W[gg];B[];W[]QS[GNU Go "
                       "score - unknown])");
  gameFile(QKeySequence::Open, broken, QMessageBox::Discard);
  assert(status->text() == "Saved score - GNU Go score - unknown");
  reviewGame([&](QDialog &, QListWidget &) {
    press(QKeySequence::Copy);
    assert(QApplication::clipboard()->text().endsWith(status->text() + "\n"));
  });
}

void checkStartupFile() {
  QTemporaryDir directory;
  assert(directory.isValid());
  QSettings store(directory.filePath("qtgo.ini"), QSettings::IniFormat);
  const auto path = directory.filePath(QStringLiteral("棋譜 game.sgf"));
  store.setValue("game", "go");
  WindowTest::writeFixture(path, "(;GM[4];B[hh])");
  {
    MainWindow window(store, path);
    assert(window.windowTitle() ==
           "QtGo - Gomoku - " + QFileInfo(path).fileName());
    assert(window.findChild<QLabel *>()->text() == "White to play");
    assert(window.close());
    assert(store.value("game") == "go");
  }
  {
    WindowTest test(store);
    test.newGame({"Gomoku", "Two players"});
    test.play();
    answerPrompt(QMessageBox::Cancel);
    test.window.openDocument(path);
    assert(test.window.windowTitle().endsWith(" *"));
    answerPrompt(QMessageBox::Discard);
    test.window.openDocument(path);
    assert(test.window.windowTitle().endsWith(QFileInfo(path).fileName()));
    assert(test.window.focusWidget() == test.board);
  }

  store.setValue("game", "gomoku");
  WindowTest::writeFixture(path, "(;GM[1]SZ[9];B[dd])");
  if (!QStandardPaths::findExecutable("gnugo").isEmpty()) {
    MainWindow window(store, path);
    assert(window.windowTitle() == "QtGo - Go - " + QFileInfo(path).fileName());
    assert(window.findChild<QLabel *>()->text() == "White to play");
    assert(window.close());
    assert(store.value("game") == "gomoku");
  }

  ScopedPath missing("/nonexistent");
  answerPrompt(QMessageBox::Ok);
  MainWindow fallback(store, path);
  assert(fallback.windowTitle() == "QtGo - Gomoku");
  assert(fallback.findChild<QLabel *>()->text() == "Black to play");
}
