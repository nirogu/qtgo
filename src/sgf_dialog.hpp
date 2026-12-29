#pragma once
#include "game_record.hpp"
#include "saved_game.hpp"
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QSaveFile>
#ifdef Q_OS_UNIX
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

inline const QString sgfFilter = "Smart Game Format (*.sgf)";

#ifdef Q_OS_UNIX
inline bool isRegularFile(int fd) {
  struct stat info{};
  return fstat(fd, &info) == 0 && S_ISREG(info.st_mode);
}
#endif

inline bool openSgf(QFile &file) {
#ifdef Q_OS_UNIX
  // A FIFO can block on open, even before we can check the file type.
  const int fd = ::open(QFile::encodeName(file.fileName()),
                        O_RDONLY | O_NONBLOCK | O_CLOEXEC | O_NOCTTY);
  if (fd < 0)
    return false;
  if (isRegularFile(fd) &&
      file.open(fd, QIODevice::ReadOnly, QFileDevice::AutoCloseHandle))
    return true;
  ::close(fd);
  return false;
#else
  return QFileInfo(file).isFile() && file.open(QIODevice::ReadOnly);
#endif
}

inline bool writeSgf(QSaveFile &file, const QByteArray &data) {
  return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() &&
         file.commit();
}

inline bool saveSgf(QWidget *parent, const GameRecord &record) {
  const QString title = "Save game";
  if (record.moveCount() > SavedGame::maxMoves) {
    QMessageBox::warning(parent, title, SavedGame::moveLimitError());
    return false;
  }
  // Capture before opening the dialog. A computer reply can arrive meanwhile.
  const auto data = record.sgf().toUtf8();
  if (data.size() > SavedGame::maxBytes) {
    QMessageBox::warning(parent, title, "The SGF file would exceed 1 MiB.");
    return false;
  }
  QFileDialog dialog(parent, title, {}, sgfFilter);
  dialog.setOption(QFileDialog::DontResolveSymlinks);
  dialog.setAcceptMode(QFileDialog::AcceptSave);
  dialog.setDefaultSuffix("sgf");
  dialog.selectFile("game.sgf");
  if (dialog.exec() != QDialog::Accepted)
    return false;
  const auto path = dialog.selectedFiles().first();
  if (QFileInfo(path).isSymbolicLink()) {
    QMessageBox::warning(parent, title,
                         "Choose a file that is not a symbolic link.");
    return false;
  }
  QSaveFile file(path);
  if (!writeSgf(file, data)) {
    QMessageBox::warning(parent, title,
                         "Could not save the game.\n" + file.errorString());
    return false;
  }
  return true;
}
