#include "mainwindow.hpp"
#include <QApplication>
#include <QStandardPaths>

int main(int argc, char **argv) {
  const auto desktopFile = QStandardPaths::locate(
      QStandardPaths::ApplicationsLocation, "qtgo.desktop");
  if (!desktopFile.isEmpty())
    QApplication::setDesktopFileName("qtgo");

  QApplication app(argc, argv);
  app.setWindowIcon(QIcon::fromTheme("qtgo"));
  MainWindow game;
  game.show();
  return app.exec();
}
