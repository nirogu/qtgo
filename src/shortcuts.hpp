#pragma once
#include <QAbstractButton>
#include <QShortcut>

inline void bindShortcut(QAbstractButton &button, QKeySequence key,
                         const QString &description) {
  auto shortcut = new QShortcut(key, &button, &button, &QAbstractButton::click);
  shortcut->setAutoRepeat(false);
  button.setToolTip(description + " (" +
                    key.toString(QKeySequence::NativeText) + ")");
}
