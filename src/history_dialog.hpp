#pragma once
#include "board.hpp"
#include "game_record.hpp"
#include "shortcuts.hpp"
#include <QApplication>
#include <QClipboard>
#include <QDialog>
#include <QFileDialog>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QVBoxLayout>

class HistoryDialog : public QDialog {
  const GameHistory &history;
  GameRecord record;
  Board board;
  QListWidget moves;
  QLabel progress, result, notice;
  QPushButton first{"First"}, previous{"Previous"}, next{"Next"}, last{"Last"};
  QPushButton copy{"Copy moves"}, save{"Export SGF…"}, closeButton{"Close"};

  void selectMove(int row) {
    if (row < 0)
      return;
    board.setPosition(history.positions.at(row));
    progress.setText(QString("Move %1 of %2").arg(row).arg(moves.count() - 1));
    first.setEnabled(row > 0);
    previous.setEnabled(row > 0);
    next.setEnabled(row < moves.count() - 1);
    last.setEnabled(next.isEnabled());
  }

  void copyMoves() {
    QApplication::clipboard()->setText(record.text());
    notice.setText("Moves copied");
  }

  void exportGame() {
    QFileDialog dialog(this, "Export game record", {},
                       "Smart Game Format (*.sgf)");
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix("sgf");
    dialog.selectFile("game.sgf");
    if (dialog.exec() != QDialog::Accepted)
      return;
    QSaveFile file(dialog.selectedFiles().first());
    const auto data = record.sgf().toUtf8();
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() ||
        !file.commit()) {
      QMessageBox::warning(this, "Export game record",
                           "Could not save the game.\n" + file.errorString());
      return;
    }
    notice.setText("Game exported");
  }

public:
  HistoryDialog(QWidget *parent, const GameHistory &game,
                const Settings &settings)
      : QDialog(parent), history(game), record(game, settings) {
    setWindowTitle("Move history");
    resize(760, 620);
    auto layout = new QVBoxLayout(this);
    auto header = new QHBoxLayout;
    header->addWidget(new QLabel(record.title()), 1);
    result.setTextFormat(Qt::PlainText);
    result.setWordWrap(true);
    header->addWidget(&result);
    layout->addLayout(header);

    auto content = new QHBoxLayout;
    board.reset(record.size);
    board.setMinimumSize(320, 320);
    board.setCoordinatesVisible(true);
    board.setEnabled(false);
    board.setObjectName("reviewBoard");
    board.setAccessibleName("Position under review");
    content->addWidget(&board, 1);
    auto sidebar = new QVBoxLayout;
    moves.setAccessibleName("Move history");
    moves.setToolTip("Up and Down step through moves. Home and End jump to the "
                     "start and end.");
    auto heading = progress.font();
    heading.setBold(true);
    progress.setFont(heading);
    moves.setAlternatingRowColors(true);
    moves.setUniformItemSizes(true);
    moves.setFixedWidth(
        moves.fontMetrics().horizontalAdvance("999. White Pass") + 48);
    sidebar->addWidget(&progress);
    sidebar->addWidget(&moves);
    content->addLayout(sidebar);
    layout->addLayout(content, 1);

    auto navigation = new QHBoxLayout;
    for (auto button : {&first, &previous, &next, &last})
      navigation->addWidget(button);
    layout->addLayout(navigation);
    auto actions = new QHBoxLayout;
    actions->addWidget(&notice, 1);
    for (auto button : {&copy, &save, &closeButton})
      actions->addWidget(button);
    layout->addLayout(actions);
    connect(&moves, &QListWidget::currentRowChanged, this,
            &HistoryDialog::selectMove);
    connect(&first, &QPushButton::clicked, this,
            [this] { moves.setCurrentRow(0); });
    connect(&previous, &QPushButton::clicked, this,
            [this] { moves.setCurrentRow(moves.currentRow() - 1); });
    connect(&next, &QPushButton::clicked, this,
            [this] { moves.setCurrentRow(moves.currentRow() + 1); });
    connect(&last, &QPushButton::clicked, this,
            [this] { moves.setCurrentRow(moves.count() - 1); });
    connect(&copy, &QPushButton::clicked, this, &HistoryDialog::copyMoves);
    connect(&save, &QPushButton::clicked, this, &HistoryDialog::exportGame);
    connect(&closeButton, &QPushButton::clicked, this, &QDialog::accept);
    bindShortcut(copy, QKeySequence::Copy, "Copy the full game and settings");
    bindShortcut(save, QKeySequence::Save, "Save the full game as SGF");
    refresh();
    moves.setFocus();
  }

  // A pending computer reply can arrive while the dialog is open.
  void refresh() {
    const bool follow = moves.currentRow() == moves.count() - 1;
    while (moves.count() < history.positions.size())
      moves.addItem(record.moveLabel(moves.count()));
    const auto &score = history.result.text;
    result.setText(score.isEmpty() ? QString{} : "Final score: " + score);
    notice.clear();
    if (follow && moves.currentRow() != moves.count() - 1)
      moves.setCurrentRow(moves.count() - 1);
    else
      selectMove(moves.currentRow());
  }
};
