#include "mainwindow.hpp"
#include <QApplication>
#include <QSettings>
#include <QStandardPaths>

int main(int argc, char **argv) {
  const auto desktopFile = QStandardPaths::locate(
      QStandardPaths::ApplicationsLocation, "qtgo.desktop");
  if (!desktopFile.isEmpty())
    QApplication::setDesktopFileName("qtgo");

  QApplication app(argc, argv);
  QApplication::setOrganizationName("QtGo");
  QApplication::setApplicationName("QtGo");
  app.setWindowIcon(QIcon::fromTheme("qtgo"));
  QSettings store;
  MainWindow game(store);
  game.show();
  return app.exec();
}
