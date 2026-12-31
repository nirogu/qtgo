#pragma once
#include <QMessageBox>

inline int execConfirmation(QMessageBox &prompt,
                            QMessageBox::StandardButton defaultButton) {
  auto description = prompt.text();
  if (!prompt.informativeText().isEmpty())
    description += " " + prompt.informativeText();
  prompt.setAccessibleDescription(description);
  prompt.setDefaultButton(defaultButton);
  return prompt.exec();
}

inline bool confirmAction(QWidget *parent, const QString &title,
                          const QString &question) {
  QMessageBox prompt(QMessageBox::Question, title, question,
                     QMessageBox::Yes | QMessageBox::No, parent);
  return execConfirmation(prompt, QMessageBox::No) == QMessageBox::Yes;
}
