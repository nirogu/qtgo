#include "mainwindow.hpp"
#include <QApplication>
#include <QCommandLineParser>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>

int main(int argc, char **argv) {
  QCommandLineParser parser;
  parser.setApplicationDescription(
      "Play Go or Gomoku against the computer or a friend.");
  parser.addOption({{"h", "help"}, "Show this help and exit."});
  parser.addOption({{"v", "version"}, "Show version information and exit."});
  parser.addPositionalArgument("file", "Open a saved SGF game.", "[file]");
  QStringList arguments;
  for (int i = 0; i < argc; ++i)
    arguments.append(QString::fromLocal8Bit(argv[i]));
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

  const auto desktopId = qEnvironmentVariable("FLATPAK_ID", "qtgo");
  const auto desktopFile = QStandardPaths::locate(
      QStandardPaths::ApplicationsLocation, desktopId + ".desktop");
  if (!desktopFile.isEmpty())
    QApplication::setDesktopFileName(desktopId);

  int guiArgc = 1;
  QApplication app(guiArgc, argv);
  QApplication::setOrganizationName("QtGo");
  QApplication::setApplicationName("QtGo");
  app.setWindowIcon(QIcon::fromTheme(desktopId));
  QSettings store;
  MainWindow game(store, parser.positionalArguments().value(0));
  game.show();
  return app.exec();
}
