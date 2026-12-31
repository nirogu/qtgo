#pragma once
#include <QCoreApplication>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>
#include <QTimer>
#include <functional>

namespace gnugo {
inline constexpr auto preference = "gnuGoExecutable";

inline QString customExecutable(const QString &custom) {
  const QFileInfo file(custom);
  return file.isAbsolute() && file.isFile() && file.isExecutable() ? custom
                                                                   : QString{};
}

#ifdef Q_OS_LINUX
inline QStringList fallbackDirectories{"/usr/games", "/usr/local/games"};
#else
inline QStringList fallbackDirectories;
#endif

inline QString resolve(const QString &custom = {}) {
  if (!custom.isEmpty())
    return customExecutable(custom);

  const auto program = QStandardPaths::findExecutable("gnugo");
  if (!program.isEmpty() || fallbackDirectories.isEmpty())
    return program;
  return QStandardPaths::findExecutable("gnugo", fallbackDirectories);
}

inline QString executable(const QSettings &store) {
  return resolve(store.value(preference).toString());
}

inline void probe(QObject *owner, const QString &path,
                  const std::function<void(QString)> &done) {
  auto process = new QProcess(QCoreApplication::instance());
  QObject::connect(owner, &QObject::destroyed, process, [process] {
    process->kill();
    process->deleteLater();
  });
  QObject::connect(process, &QProcess::errorOccurred, owner,
                   [process, done](QProcess::ProcessError error) {
                     if (error == QProcess::FailedToStart) {
                       process->deleteLater();
                       done({});
                     }
                   });
  QObject::connect(
      process, &QProcess::finished, owner,
      [process, done](int code, QProcess::ExitStatus status) {
        process->deleteLater();
        const QRegularExpression pattern(R"(^GNU Go ([0-9]+(?:\.[0-9]+)+)$)");
        const auto match = pattern.match(
            QString::fromLatin1(process->readLine(128)).trimmed());
        done(status == QProcess::NormalExit && code == 0 ? match.captured(1)
                                                         : QString{});
      });
  QTimer::singleShot(2000, process, &QProcess::kill);
  process->start(path, {"--version"});
}
} // namespace gnugo
