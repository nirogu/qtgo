#pragma once
#include "gnugo.hpp"
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

class GnuGoDialog : public QDialog {
  QRadioButton automatic{"Detect &automatically"};
  QRadioButton custom{"&Choose a file"};
  QLineEdit path;
  QPushButton browse{"&Browse..."};
  QLabel status;
  QDialogButtonBox buttons{QDialogButtonBox::Ok | QDialogButtonBox::Cancel};
  QString selected;
  int revision = 0;

  void check() {
    const int current = ++revision;
    const auto program = automatic.isChecked()
                             ? gnugo::resolve()
                             : gnugo::customExecutable(selected);
    path.setText(automatic.isChecked() ? program : selected);
    auto ok = buttons.button(QDialogButtonBox::Ok);
    ok->setEnabled(automatic.isChecked());
    if (program.isEmpty()) {
      status.setText(
          automatic.isChecked() ? "GNU Go was not found."
          : selected.isEmpty()
              ? "Select the GNU Go program."
              : "File missing or not executable. Choose another file.");
      return;
    }
    status.setText("Checking GNU Go...");
    gnugo::probe(this, program, [this, current, ok](const QString &version) {
      if (current != revision)
        return;
      status.setText(version.isEmpty()
                         ? "Could not verify GNU Go. Check the executable."
                         : "GNU Go " + version + " detected.");
      ok->setEnabled(automatic.isChecked() || !version.isEmpty());
    });
  }

public:
  GnuGoDialog(QWidget *parent, QSettings &store)
      : QDialog(parent), selected(store.value(gnugo::preference).toString()) {
    setWindowTitle("GNU Go executable");
    auto layout = new QVBoxLayout(this);
    layout->addWidget(&automatic);
    layout->addWidget(&custom);
    auto row = new QHBoxLayout;
    path.setReadOnly(true);
    path.setAccessibleName("GNU Go executable path");
    row->addWidget(&path);
    row->addWidget(&browse);
    layout->addLayout(row);
    auto warning = new QLabel(
        "QtGo will run the selected file. Choose only a file you trust.");
    warning->setWordWrap(true);
    layout->addWidget(warning);
    layout->addWidget(&status);
    layout->addWidget(&buttons);
    (selected.isEmpty() ? automatic : custom).setChecked(true);
    connect(&custom, &QRadioButton::toggled, this, &GnuGoDialog::check);
    connect(&browse, &QPushButton::clicked, this, [this] {
      auto file = QFileDialog::getOpenFileName(this, "Locate GNU Go", selected);
      if (!file.isEmpty())
        selectFile(file);
    });
    connect(&buttons, &QDialogButtonBox::accepted, this, [this, &store] {
      if (automatic.isChecked())
        store.remove(gnugo::preference);
      else
        store.setValue(gnugo::preference, selected);
      accept();
    });
    connect(&buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    check();
  }

  void selectFile(const QString &file) {
    selected = file;
    if (custom.isChecked())
      check();
    else
      custom.setChecked(true);
  }
};
