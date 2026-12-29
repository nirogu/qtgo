#pragma once
#include <QApplication>
#include <QClipboard>
#include <QDialog>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTimer>
#include <QVBoxLayout>

class AboutDialog : public QDialog {
  QPushButton copyButton{"Copy system info"};

  void copyReport(const QString &version) {
    QApplication::clipboard()->setText(
        QString("QtGo version: " QTGO_VERSION "\n"
                "Qt version: %1\nOperating system: %2\nArchitecture: %3\n"
                "Display platform: %4\nGNU Go version: %5")
            .arg(qVersion(), QSysInfo::prettyProductName(),
                 QSysInfo::currentCpuArchitecture(),
                 QApplication::platformName(), version));
    copyButton.setText("Copied!");
    QTimer::singleShot(1500, &copyButton, [this] {
      copyButton.setText("Copy system info");
      copyButton.setEnabled(true);
    });
  }

  void copySystemInformation() {
    copyButton.setEnabled(false);
    const auto executable = QStandardPaths::findExecutable("gnugo");
    if (executable.isEmpty())
      return copyReport("Not found");

    auto probe = new QProcess(&copyButton);
    connect(probe, &QProcess::errorOccurred, &copyButton,
            [this, probe](QProcess::ProcessError error) {
              if (error == QProcess::FailedToStart) {
                probe->deleteLater();
                copyReport("Unavailable");
              }
            });
    connect(probe, &QProcess::finished, &copyButton,
            [this, probe](int code, QProcess::ExitStatus status) {
              probe->deleteLater();
              // Keep arbitrary process output out of the report.
              const QRegularExpression pattern(
                  R"(^GNU Go ([0-9]+(?:\.[0-9]+)+)$)");
              const auto match = pattern.match(
                  QString::fromLatin1(probe->readLine(128)).trimmed());
              copyReport(status == QProcess::NormalExit && code == 0 &&
                                 match.hasMatch()
                             ? match.captured(1)
                             : QString("Unavailable"));
            });
    QTimer::singleShot(2000, probe, &QProcess::kill);
    probe->start(executable, {"--version"});
  }

public:
  explicit AboutDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("About QtGo");
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 20, 28, 16);
    layout->setSpacing(14);
    auto icon = new QLabel;
    icon->setPixmap(
        QIcon(":/desktop/qtgo.png").pixmap(QSize(64, 64), devicePixelRatioF()));
    layout->addWidget(icon, 0, Qt::AlignHCenter);

    auto info = new QLabel(QString("<h2>QtGo</h2>"
                                   "<p>Play Go and Gomoku.</p>"
                                   "<p>QtGo version: " QTGO_VERSION
                                   "<br>Qt version: %1<br>License: ISC</p>")
                               .arg(qVersion()));
    info->setAlignment(Qt::AlignCenter);
    layout->addWidget(info);

    auto addLink = [layout](const QString &html, const QString &address,
                            const QString &copyLabel) {
      auto link = new QLabel(html.arg(address));
      link->setTextInteractionFlags(Qt::LinksAccessibleByMouse |
                                    Qt::LinksAccessibleByKeyboard);
      link->setOpenExternalLinks(true);
      link->setContextMenuPolicy(Qt::ActionsContextMenu);
      link->addAction(copyLabel, [address] {
        QApplication::clipboard()->setText(address);
      });
      layout->addWidget(link, 0, Qt::AlignHCenter);
    };
    addLink("<a href='%1'>QtGo on GitHub</a>", "https://github.com/nirogu/qtgo",
            "Copy repository URL");
    addLink("Copyright (c) 2026 <a href='mailto:%1'>Nicolas Rojas</a>",
            "code@nicolasrojas.me", "Copy email address");

    auto buttons = new QHBoxLayout;
    buttons->addStretch();
    copyButton.setAccessibleDescription(
        "Copy system information for a bug report");
    copyButton.setFixedWidth(copyButton.sizeHint().width());
    buttons->addWidget(&copyButton);
    connect(&copyButton, &QPushButton::clicked, this,
            &AboutDialog::copySystemInformation);

    auto ok = new QPushButton("OK");
    ok->setDefault(true);
    buttons->addWidget(ok);
    buttons->addStretch();
    layout->addLayout(buttons);
    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
  }
};
