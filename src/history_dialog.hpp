#pragma once
#include "board.hpp"
#include "game_record.hpp"
#include "shortcuts.hpp"
#include <QApplication>
#include <QClipboard>
#include <QDialog>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

class HistoryDialog : public QDialog {
  GameRecord record;
  Board board;
  QListWidget moves;
  QLabel progress, result, notice;
  QPushButton first{"First"}, previous{"Previous"}, next{"Next"}, last{"Last"};
  QPushButton copy{"Copy moves"}, resume{"Resume from here"},
      closeButton{"Close"};

  void selectMove(int row) {
    resume.setEnabled(row >= 0 && row < moves.count() - 1);
    if (row < 0)
      return;
    board.setPosition(record.history.positions.at(row));
    progress.setText(QString("Move %1 of %2").arg(row).arg(moves.count() - 1));
    first.setEnabled(row > 0);
    previous.setEnabled(row > 0);
    next.setEnabled(row < moves.count() - 1);
    last.setEnabled(next.isEnabled());
  }

  void confirmResume() {
    const auto question =
        selectedMove() == 0
            ? QString("Resume from the starting position?")
            : QString("Resume from move %1?").arg(selectedMove());
    if (QMessageBox::question(
            this, "Resume from here",
            question + " All later moves and any result will be discarded.",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) == QMessageBox::Yes)
      accept();
  }

  void copyMoves() {
    QApplication::clipboard()->setText(record.text());
    notice.setText("Moves copied");
  }

public:
  HistoryDialog(QWidget *parent, const GameHistory &game,
                const Settings &settings, BoardAppearance appearance = {})
      : QDialog(parent), record(game, settings), board(appearance) {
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
    auto review = new QVBoxLayout;
    review->addWidget(&board, 1);
    content->addLayout(review, 1);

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
        moves.fontMetrics().horizontalAdvance("1000. White Resign") + 48);
    sidebar->addWidget(&progress);
    sidebar->addWidget(&moves);
    content->addLayout(sidebar);
    layout->addLayout(content, 1);

    auto navigation = new QHBoxLayout;
    navigation->addStretch();
    for (auto button : {&first, &previous, &next, &last}) {
      button->setFixedWidth(previous.sizeHint().width());
      navigation->addWidget(button);
    }
    navigation->addStretch();
    review->addLayout(navigation);

    auto actions = new QHBoxLayout;
    actions->addWidget(&notice, 1);
    resume.setAccessibleDescription(
        "Resume play at the selected position and discard all later moves.");
    for (auto button : {&copy, &resume, &closeButton})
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
    connect(&resume, &QPushButton::clicked, this,
            &HistoryDialog::confirmResume);
    connect(&closeButton, &QPushButton::clicked, this, &QDialog::reject);
    bindShortcut(copy, QKeySequence::Copy, "Copy the full game and settings");
    refresh();
    moves.setFocus();
  }

  int selectedMove() const { return moves.currentRow(); }

  void gameSaved(bool current) {
    notice.setText(current ? "Game saved" : "Saved before the latest change");
  }

  // A pending computer reply can arrive while the dialog is open.
  void refresh() {
    const bool follow = moves.currentRow() == moves.count() - 1;
    while (moves.count() < record.history.positions.size())
      moves.addItem(record.moveLabel(moves.count()));
    result.setText(record.history.result.displayText());
    notice.clear();
    if (follow && moves.currentRow() != moves.count() - 1)
      moves.setCurrentRow(moves.count() - 1);
    else
      selectMove(moves.currentRow());
  }
};
