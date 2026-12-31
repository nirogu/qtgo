#pragma once
#include "go_score.hpp"
#include <QGridLayout>
#include <QLabel>

class ScoreDetails : public QFrame {
  struct Row {
    QLabel name, black, white;

    void set(const QString &title, const QString &left, const QString &right) {
      name.setText(title);
      black.setText(left);
      white.setText(right);
      black.setAccessibleName("Black " + title + " " + left);
      white.setAccessibleName("White " + title + " " + right);
    }

    void setVisible(bool visible) {
      for (auto label : {&name, &black, &white})
        label->setVisible(visible);
    }

    QString spokenValues() const {
      return "Black " + black.text() + ", White " + white.text() + ".";
    }
  };

  Row header, territory, stones, dead, compensation, komi, total;
  QLabel note;

public:
  ScoreDetails() {
    setFrameShape(QFrame::StyledPanel);
    auto grid = new QGridLayout(this);
    grid->setVerticalSpacing(2);
    grid->setColumnStretch(0, 2);
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(2, 1);
    int index = 0;
    for (auto row :
         {&header, &territory, &stones, &dead, &compensation, &komi, &total}) {
      grid->addWidget(&row->name, index, 0);
      grid->addWidget(&row->black, index, 1, Qt::AlignRight);
      grid->addWidget(&row->white, index, 2, Qt::AlignRight);
      if (row == &header || row == &total) {
        auto bold = font();
        bold.setBold(true);
        for (auto label : {&row->name, &row->black, &row->white})
          label->setFont(bold);
      }
      ++index;
    }
    header.black.setText("Black");
    header.white.setText("White");
    note.setWordWrap(true);
    grid->addWidget(&note, index, 0, 1, 3);
  }

  QString spokenBreakdown() const {
    // The game settings already include komi.
    QString text = total.name.isHidden()
                       ? note.text()
                       : header.name.text() + ". " + total.spokenValues();
    for (const auto row : {&territory, &stones, &dead, &compensation})
      if (!row->name.isHidden())
        text += " " + row->name.text() + ". " + row->spokenValues();
    return text;
  }

  void setScore(const GoScore &score) {
    const auto &black = score.black;
    const auto &white = score.white;
    header.name.setText(score.estimated ? "Estimated points" : "Points");
    territory.set("Territory", QString::number(black.territory),
                  QString::number(white.territory));
    const bool japanese = score.rules == Rules::Japanese;
    if (japanese) {
      stones.set("Captures", QString::number(black.captures),
                 QString::number(white.captures));
      dead.set("Dead opposing stones", QString::number(black.deadOpponents),
               QString::number(white.deadOpponents));
    } else {
      stones.set("Living stones", QString::number(black.living),
                 QString::number(white.living));
    }
    dead.setVisible(japanese);
    compensation.setVisible(white.compensation > 0);
    if (white.compensation)
      compensation.set("Handicap compensation", "0",
                       QString::number(white.compensation));
    komi.set("Komi", "-", QString::number(white.komi));
    total.set("Total", QString::number(black.total(score.rules)),
              QString::number(white.total(score.rules)));
    total.setVisible(score.matches);
    note.setVisible(!score.matches);
    note.setText(
        score.estimated
            ? "The marks differ from GNU Go's estimate, so totals are hidden."
            : "The marks differ from the recorded score, so totals are "
              "hidden.");
  }
};
