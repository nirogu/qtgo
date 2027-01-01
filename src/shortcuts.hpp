#pragma once
#include <QAbstractButton>
#include <QShortcut>

#ifdef Q_OS_MACOS
// Command-H belongs to Hide QtGo.
inline constexpr auto historyShortcut = Qt::CTRL | Qt::SHIFT | Qt::Key_H;
#else
inline constexpr auto historyShortcut = Qt::CTRL | Qt::Key_H;
#endif

inline void bindShortcut(QAbstractButton &button, QKeySequence key,
                         const QString &description) {
  auto shortcut = new QShortcut(key, &button, &button, &QAbstractButton::click);
  shortcut->setAutoRepeat(false);
  button.setToolTip(description + " (" +
                    key.toString(QKeySequence::NativeText) + ")");
}
