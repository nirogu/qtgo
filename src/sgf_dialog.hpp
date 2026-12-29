#pragma once
#include "game_record.hpp"
#include "saved_game.hpp"
#include <QFileDialog>
#include <QMessageBox>
#include <QSaveFile>

inline const QString sgfFilter = "Smart Game Format (*.sgf)";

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
  QFileDialog dialog(parent, title, {}, sgfFilter);
  dialog.setAcceptMode(QFileDialog::AcceptSave);
  dialog.setDefaultSuffix("sgf");
  dialog.selectFile("game.sgf");
  if (dialog.exec() != QDialog::Accepted)
    return false;
  QSaveFile file(dialog.selectedFiles().first());
  if (!writeSgf(file, data)) {
    QMessageBox::warning(parent, title,
                         "Could not save the game.\n" + file.errorString());
    return false;
  }
  return true;
}
