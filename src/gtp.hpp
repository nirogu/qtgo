#pragma once
#include "game_types.hpp"
#include <QDebug>
#include <QPoint>
#include <QProcess>
#include <QTimer>
#include <functional>
#include <utility>

namespace gtp {

inline QString color(Stone stone) {
  Q_ASSERT(stone != Stone::Empty);
  return stone == Stone::Black ? "black" : "white";
}

inline QString vertex(int n, QPoint p) {
  if (!onBoard(p, n))
    return {};
  return boardColumns.mid(p.x(), 1) + QString::number(n - p.y());
}

inline QPoint point(int n, const QString &v) {
  if (v.size() < 2 || v.size() > 3)
    return noPoint;
  int x = boardColumns.indexOf(v.front());
  int row = v.mid(1).toInt();
  if (x < 0 || x >= n || row < 1 || row > n || v.mid(1) != QString::number(row))
    return noPoint;
  return {x, n - row};
}

struct Response {
  enum Status { Incomplete, Success, Illegal, Error } status;
  QString value;
};

inline Response takeResponse(QByteArray &buffer) {
  auto end = buffer.indexOf("\n\n");
  if (end < 0)
    return {Response::Incomplete, {}};
  QByteArray line = buffer.left(end);
  buffer.remove(0, end + 2);
  if (line.startsWith("? illegal move"))
    return {Response::Illegal, {}};
  if (!line.startsWith('='))
    return {Response::Error, QString::fromLatin1(line)};
  return {Response::Success, QString::fromLatin1(line.mid(1)).trimmed()};
}

} // namespace gtp

class Gtp : public QObject {
  static constexpr auto startError =
      "Cannot run GNU Go - Check Settings -> GNU Go executable";
  static constexpr int defaultResponseTimeoutMs = 120000;
  static constexpr int optionalResponseTimeoutMs = 3000;
  static constexpr int shutdownTimeoutMs = 250;
  QProcess engine;
  QTimer timeout;
  const int responseTimeout;
  QByteArray buffer;
  using Reply = std::function<void(QString)>;
  Reply pending;
  std::function<void()> rejected;
  bool active = false;
  quint64 session = 0;

  void fail(const QString &message) {
    stop();
    error(message);
  }

  void receive() {
    buffer += engine.readAllStandardOutput();
    if (!active || !pending)
      return;
    auto response = gtp::takeResponse(buffer);
    if (response.status == gtp::Response::Incomplete)
      return;
    timeout.stop();
    auto reply = std::exchange(pending, {});
    auto onRejected = std::exchange(rejected, {});
    if (response.status != gtp::Response::Success && onRejected)
      return onRejected();
    if (response.status == gtp::Response::Illegal) {
      illegalMove();
    } else if (response.status == gtp::Response::Error) {
      qWarning() << "GNU Go response:" << response.value;
      fail("GNU Go error - Start a new game");
    } else {
      reply(response.value);
    }
  }

public:
  std::function<void()> started, illegalMove;
  std::function<void(QString)> error;

  explicit Gtp(int responseTimeoutMs = defaultResponseTimeoutMs)
      : responseTimeout(responseTimeoutMs) {
    timeout.setSingleShot(true);
    connect(&timeout, &QTimer::timeout, this,
            [this] { fail("GNU Go response timed out - Start a new game"); });
    connect(&engine, &QProcess::started, this, [this] {
      if (active)
        started();
    });
    connect(&engine, &QProcess::readyReadStandardOutput, this, &Gtp::receive);
    connect(&engine, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError reason) {
              if (!active)
                return;
              if (reason == QProcess::FailedToStart)
                fail(startError);
              else
                fail("GNU Go error - " + engine.errorString());
            });
    connect(&engine, &QProcess::finished, this, [this] {
      if (active)
        fail("GNU Go stopped - Start a new game");
    });
  }

  ~Gtp() override { stop(); }

  quint64 generation() const { return session; }
  bool isActive() const { return active; }

  void start(const QStringList &arguments, const QString &program = "gnugo") {
    stop();
    if (engine.state() != QProcess::NotRunning)
      return fail("GNU Go still stopping - Start a new game");
    if (program.isEmpty())
      return fail(startError);
    active = true;
    engine.start(program, arguments);
  }

  void send(const QString &command, Reply reply,
            std::function<void()> onRejected = {}) {
    if (!active)
      return;
    Q_ASSERT(!pending && reply);
    const auto request = command.toUtf8() + '\n';
    if (engine.write(request) != request.size())
      return fail("Cannot send command to GNU Go - Start a new game");
    timeout.start(onRejected ? qMin(responseTimeout, optionalResponseTimeoutMs)
                             : responseTimeout);
    pending = std::move(reply);
    rejected = std::move(onRejected);
  }

  void stop() {
    // start() also stops the previous session, invalidating its callbacks.
    ++session;
    active = false;
    timeout.stop();
    if (engine.state() != QProcess::NotRunning) {
      engine.kill();
      if (!engine.waitForFinished(shutdownTimeoutMs))
        qWarning() << "GNU Go did not stop promptly";
    }
    if (engine.isOpen())
      engine.readAllStandardOutput();
    buffer.clear();
    pending = {};
    rejected = {};
  }
};
