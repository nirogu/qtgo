#pragma once
#include "game_record.hpp"
#include "sgf_reader.hpp"
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QSaveFile>
#include <optional>
#ifdef Q_OS_WIN
#include <io.h>
#include <qt_windows.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

inline const QString sgfFilter = "Smart Game Format (*.sgf)";

#ifdef Q_OS_WIN
inline bool openSgf(QFile &file) {
  if (!QFileInfo(file).isFile() || !file.open(QIODevice::ReadOnly))
    return false;
  // A disk file can be empty. Reject pipes and character devices by handle.
  const int fd = file.handle();
  if (fd >= 0 && GetFileType(reinterpret_cast<HANDLE>(_get_osfhandle(fd))) ==
                     FILE_TYPE_DISK)
    return true;
  file.close();
  return false;
}
#else
inline bool isRegularFile(int fd) {
  struct stat info{};
  return fstat(fd, &info) == 0 && S_ISREG(info.st_mode);
}

inline bool openSgf(QFile &file) {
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
}
#endif

inline std::optional<SavedGame> loadSgf(QWidget *parent, const QString &path) {
  const QString title = "Load game";
  if (path.isEmpty())
    return std::nullopt;
  QFile file(path);
  if (!openSgf(file)) {
    QMessageBox::warning(parent, title, "Choose a readable SGF file.");
    return std::nullopt;
  }
  auto saved = SgfReader::read(file.read(SavedGame::maxBytes + 1));
  if (!saved.error.isEmpty() || file.error() != QFile::NoError) {
    QMessageBox::warning(parent, title,
                         saved.error.isEmpty() ? file.errorString()
                                               : saved.error);
    return std::nullopt;
  }
  return saved;
}

inline bool writeSgf(QSaveFile &file, const QByteArray &data) {
  return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() &&
         file.commit();
}

inline QString saveSgf(QWidget *parent, const GameRecord &record,
                       QString path = {}, const QString &loadingPath = {}) {
  const QString title = "Save game";
  if (record.history.moveCount() > SavedGame::maxMoves) {
    QMessageBox::warning(parent, title, SavedGame::moveLimitError());
    return {};
  }
  // Capture before opening the dialog. A computer reply can arrive meanwhile.
  const auto data = record.sgf().toUtf8();
  if (data.size() > SavedGame::maxBytes) {
    QMessageBox::warning(parent, title, "The SGF file would exceed 1 MiB.");
    return {};
  }
  if (path.isEmpty() ||
      (!loadingPath.isEmpty() && QFileInfo(path) == QFileInfo(loadingPath))) {
    QFileDialog dialog(parent, title, {}, sgfFilter);
    dialog.setOption(QFileDialog::DontResolveSymlinks);
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix("sgf");
    dialog.selectFile("game.sgf");
    if (dialog.exec() != QDialog::Accepted)
      return {};
    path = dialog.selectedFiles().first();
  }
  if (QFileInfo(path).isSymbolicLink()) {
    QMessageBox::warning(parent, title,
                         "Choose a file that is not a symbolic link.");
    return {};
  }
  if (!loadingPath.isEmpty() && QFileInfo(path) == QFileInfo(loadingPath)) {
    QMessageBox::warning(parent, title,
                         "This file is being loaded. Save the current game "
                         "under a different name before loading it.");
    return {};
  }
  QSaveFile file(path);
  if (!writeSgf(file, data)) {
    QMessageBox::warning(parent, title,
                         "Could not save the game.\n" + file.errorString());
    return {};
  }
  return path;
}
