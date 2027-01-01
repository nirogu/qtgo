#pragma once
#include "gnugo.hpp"
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSysInfo>
#include <QTimer>
#include <QVBoxLayout>

class LicensesDialog : public QDialog {
  QComboBox documents;
  QPlainTextEdit text;

  static QString installedLicenses() {
#if defined(Q_OS_MACOS)
    return QCoreApplication::applicationDirPath() + "/../Resources/licenses";
#elif defined(Q_OS_WIN)
    return QCoreApplication::applicationDirPath() + "/../licenses";
#else
    return {};
#endif
  }

  void showDocument() {
    QFile file(documents.currentData().toString());
    text.setPlainText(file.open(QIODevice::ReadOnly)
                          ? QString::fromUtf8(file.readAll())
                          : QStringLiteral("Could not open this document."));
  }

public:
  explicit LicensesDialog(QWidget *parent,
                          const QString &directory = installedLicenses())
      : QDialog(parent) {
    setWindowTitle("Third-party licenses");
    auto layout = new QVBoxLayout(this);
    documents.setAccessibleName("License or notice");
    documents.setSizeAdjustPolicy(
        QComboBox::AdjustToMinimumContentsLengthWithIcon);
    documents.setMinimumContentsLength(14);
    documents.addItem("Qt - GNU LGPL version 3",
                      ":/packaging/licenses/LGPL-3.0-only.txt");
    documents.addItem("GNU GPL version 3",
                      ":/packaging/licenses/GPL-3.0-only.txt");
#ifdef Q_OS_WIN
    documents.addItem("QtEntryPoint - BSD 3-Clause",
                      ":/packaging/windows/QtEntryPoint.txt");
#endif
    QDir licenses(directory);
    if (!directory.isEmpty() && licenses.exists("ThirdParty.txt")) {
      documents.addItem("Bundled software",
                        licenses.filePath("ThirdParty.txt"));
      if (licenses.cd("qt")) {
        for (const auto &name : licenses.entryList({"*.txt"}, QDir::Files)) {
          if (name != "LGPL-3.0-only.txt" && name != "GPL-3.0-only.txt")
            documents.addItem(name.chopped(4), licenses.filePath(name));
        }
      }
    }
    layout->addWidget(&documents);
    text.setAccessibleName("Document text");
    text.setReadOnly(true);
    text.setTabChangesFocus(true);
    layout->addWidget(&text);
    connect(&documents, &QComboBox::currentIndexChanged, this,
            &LicensesDialog::showDocument);
    showDocument();
    auto buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
    resize(640, 440);
  }
};

class AboutDialog : public QDialog {
  QString customPath;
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
    const auto executable = gnugo::resolve(customPath);
    if (executable.isEmpty())
      return copyReport("Not found");
    gnugo::probe(&copyButton, executable, [this](const QString &version) {
      copyReport(version.isEmpty() ? "Unavailable" : version);
    });
  }

public:
  explicit AboutDialog(QWidget *parent, const QString &custom = {})
      : QDialog(parent), customPath(custom) {
    setWindowTitle("About QtGo");
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 16, 24, 16);
    layout->setSpacing(10);
    auto icon = new QLabel;
    icon->setPixmap(
        QIcon(":/desktop/qtgo.png").pixmap(QSize(64, 64), devicePixelRatioF()));
    layout->addWidget(icon, 0, Qt::AlignHCenter);

    auto info = new QLabel("<h2 style='margin:0'>QtGo " QTGO_VERSION
                           "</h2>ISC License");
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
    addLink("© 2026 <a href='mailto:%1'>Nicolas Rojas</a>",
            "code@nicolasrojas.me", "Copy email address");

    auto attribution = new QLabel("Qt - GNU LGPL version 3\n"
                                  "© The Qt Company Ltd.\n"
                                  "and other contributors");
    attribution->setAlignment(Qt::AlignCenter);
    layout->addWidget(attribution);
    auto licenses = new QPushButton("Third-party licenses");
    connect(licenses, &QPushButton::clicked, this, [this] {
      LicensesDialog dialog(this);
      dialog.exec();
    });
    layout->addWidget(licenses, 0, Qt::AlignHCenter);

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
