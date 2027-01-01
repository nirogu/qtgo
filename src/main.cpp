#include "mainwindow.hpp"
#include <QApplication>
#include <QCommandLineParser>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <shellapi.h>
#endif
#ifdef Q_OS_MACOS
#include <QFileOpenEvent>

// Finder delivers document requests to the application, including at startup.
class Documents : public QObject {
  MainWindow &game;
  QStringList pending;
  QTimer timer;

  bool eventFilter(QObject *, QEvent *event) override {
    if (event->type() != QEvent::FileOpen)
      return false;
    const auto path = static_cast<QFileOpenEvent *>(event)->file();
    if (!path.isEmpty()) {
      pending.append(path);
      if (pending.size() == 1)
        timer.start(0);
    }
    return true;
  }

public:
  explicit Documents(MainWindow &window) : game(window) {
    timer.setSingleShot(true);
    connect(&timer, &QTimer::timeout, this, [this] {
      if (!QApplication::activeModalWidget()) {
        const auto path = pending.first();
        game.openDocument(path);
        pending.removeFirst();
      }
      if (!pending.isEmpty())
        timer.start(100);
    });
    qApp->installEventFilter(this);
  }
};
#endif

int main(int argc, char **argv) {
  QCommandLineParser parser;
  parser.setApplicationDescription(
      "Play Go or Gomoku against the computer or a friend.");
  parser.addOption({{"h", "help"}, "Show this help and exit."});
  parser.addOption({{"v", "version"}, "Show version information and exit."});
  parser.addPositionalArgument("file", "Open a saved SGF game.", "[file]");
  QStringList arguments;
#ifdef Q_OS_WIN
  // Parse the original Unicode command line before initializing the GUI.
  int count = 0;
  auto wide = CommandLineToArgvW(GetCommandLineW(), &count);
  if (!wide)
    return 1;
  for (int i = 0; i < count; ++i)
    arguments.append(QString::fromWCharArray(wide[i]));
  LocalFree(wide);
#else
  for (int i = 0; i < argc; ++i)
    arguments.append(QString::fromLocal8Bit(argv[i]));
#endif
  if (!parser.parse(arguments) || parser.positionalArguments().size() > 1) {
    QTextStream(stderr) << "qtgo: "
                        << (parser.errorText().isEmpty()
                                ? "Specify at most one SGF file."
                                : parser.errorText())
                        << "\nTry 'qtgo --help' for usage.\n";
    return 1;
  }
  if (parser.isSet("help")) {
    QCoreApplication app(argc, argv);
    QTextStream(stdout) << parser.helpText();
    return 0;
  }
  if (parser.isSet("version")) {
    QTextStream(stdout) << "QtGo " QTGO_VERSION "\n";
    return 0;
  }

#ifdef Q_OS_LINUX
  const auto desktopId = qEnvironmentVariable("FLATPAK_ID", "qtgo");
  const auto desktopFile = QStandardPaths::locate(
      QStandardPaths::ApplicationsLocation, desktopId + ".desktop");
  if (!desktopFile.isEmpty())
    QApplication::setDesktopFileName(desktopId);
#endif

  int guiArgc = 1;
  QApplication app(guiArgc, argv);
  QApplication::setOrganizationName("QtGo");
  QApplication::setApplicationName("QtGo");
  const QIcon icon(":/desktop/qtgo.png");
#ifdef Q_OS_LINUX
  app.setWindowIcon(QIcon::fromTheme(desktopId, icon));
#else
  app.setWindowIcon(icon);
#endif
  QSettings store;
  MainWindow game(store, parser.positionalArguments().value(0));
#ifdef Q_OS_MACOS
  Documents documents(game);
#endif
  game.show();
  return app.exec();
}
