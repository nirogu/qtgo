#pragma once
#include "gnugo.hpp"
#include "helpers.hpp"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

class FakeGnuGo {
  QTemporaryDir directory;
  ScopedPath path;

  QByteArray prepare(const QByteArray &command, const QByteArray &response) {
    if (!directory.isValid() || !QFile::copy(QStringLiteral(QTGO_FAKE_ENGINE),
                                             directory.filePath(gnugo::binary)))
      qFatal("Cannot copy test engine");
    QFile config(directory.filePath("override"));
    const auto data = command + '\n' + response + '\n';
    if (!config.open(QIODevice::WriteOnly) || config.write(data) != data.size())
      qFatal("Cannot configure test engine");
    return QFile::encodeName(directory.path()) +
           QDir::listSeparator().toLatin1() + qgetenv("PATH");
  }

public:
  FakeGnuGo(const QByteArray &command, const QByteArray &response)
      : path(prepare(command, response)) {}

  QList<QByteArray> arguments() const {
    QFile file(directory.filePath("args"));
    if (!file.open(QIODevice::ReadOnly))
      qFatal("Cannot read engine arguments");
    return file.readAll().trimmed().split('\n');
  }
};
