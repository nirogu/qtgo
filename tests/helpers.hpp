#pragma once
#include <QByteArray>
#include <QEventLoop>
#include <QList>
#include <QPoint>
#include <QTimer>
#include <cassert>

class ScopedPath {
  const QByteArray original = qgetenv("PATH");

public:
  explicit ScopedPath(const QByteArray &path) {
    if (!qputenv("PATH", path))
      qFatal("Cannot set test PATH");
  }
  ScopedPath(const ScopedPath &) = delete;

  ~ScopedPath() { restore(); }

  void restore() const {
    if (!(original.isNull() ? qunsetenv("PATH") : qputenv("PATH", original)))
      qFatal("Cannot restore PATH");
  }
};

inline void waitForReply(QEventLoop &loop) {
  QTimer timeout;
  QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
  timeout.setSingleShot(true);
  timeout.start(15000);
  loop.exec();
  assert(timeout.isActive());
}

inline void waitPastReplyDelay() {
  QEventLoop loop;
  QTimer::singleShot(500, &loop, &QEventLoop::quit);
  loop.exec();
}

// With ko disabled, repeat a corner capture to reach 1,000 legal moves.
inline QByteArray longGoMoves() {
  return ";B[bb];W[ab];B[ca];W[ba]" + QByteArray(";B[aa];W[ba]").repeated(498);
}

inline QList<QPoint> drawMoves(int size) {
  // Alternate pairs of stones, reversing the colors every row.
  QList<QPoint> groups[2];
  for (int y = 0; y < size; ++y)
    for (int x = 0; x < size; ++x)
      groups[(x / 2 + y) % 2].append({x, y});
  QList<QPoint> moves;
  for (int i = 0; i < size * size; ++i)
    moves.append(groups[i % 2].at(i / 2));
  return moves;
}
