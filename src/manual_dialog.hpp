#pragma once
#include <QAccessible>
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QScrollBar>
#include <QShortcut>
#include <QTextBlock>
#include <QTextBoundaryFinder>
#include <QTextBrowser>
#include <QVBoxLayout>

class ManualDialog : public QDialog {
  static QString matchContext(const QTextCursor &match) {
    const auto block = match.block();
    const auto text = block.text();
    const auto first = match.selectionStart() - block.position();
    const auto last = match.selectionEnd() - block.position();
    // Start inside the selection so a match at a sentence boundary stays in it.
    QTextBoundaryFinder sentences(QTextBoundaryFinder::Sentence, text);
    sentences.setPosition(first + 1);
    const auto start = sentences.toPreviousBoundary();
    sentences.setPosition(last - 1);
    const auto end = sentences.toNextBoundary();
    if (end - start <= 180)
      return text.mid(start, end - start).simplified();

    // Keep the matching words and nearby context in long passages.
    return (text.mid(start, first - start).section(' ', -12) +
            match.selectedText() +
            text.mid(last, end - last).section(' ', 0, 11))
        .simplified();
  }

public:
  explicit ManualDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("QtGo User Manual");
    resize(720, 640);
    auto layout = new QVBoxLayout(this);
    auto tools = new QHBoxLayout;
    layout->addLayout(tools);
    auto topics = new QComboBox;
    topics->setAccessibleName("Topic");
    tools->addWidget(topics);
    auto search = new QLineEdit;
    search->setAccessibleName("Find in manual");
    search->setPlaceholderText(
        "Find (" +
        QKeySequence(QKeySequence::Find).toString(QKeySequence::NativeText) +
        ")");
    search->setClearButtonEnabled(true);
    tools->addWidget(search, 1);
    auto status = new QLabel;
    tools->addWidget(status);

    auto reader = new QTextBrowser;
    layout->addWidget(reader);
    reader->setAccessibleName("User Manual");
    reader->setOpenExternalLinks(true);
    reader->document()->setDocumentMargin(16);
    QFile file(":/docs/MANUAL.md");
    if (file.open(QIODevice::ReadOnly))
      reader->setMarkdown(QString::fromUtf8(file.readAll()));

    QDir screenshots(":/docs/screenshots");
    for (const auto &name : screenshots.entryList(QDir::Files)) {
      QImage image(screenshots.filePath(name));
      if (image.width() > 560)
        image = image.scaledToWidth(560, Qt::SmoothTransformation);
      reader->document()->addResource(QTextDocument::ImageResource,
                                      QUrl("screenshots/" + name), image);
    }

    for (auto block = reader->document()->begin(); block.isValid();
         block = block.next())
      if (block.blockFormat().headingLevel())
        topics->addItem(block.text(), block.position());
    connect(topics, &QComboBox::activated, this, [reader, topics](int index) {
      QTextCursor cursor(reader->document());
      cursor.setPosition(topics->itemData(index).toInt());
      reader->setTextCursor(cursor);
      auto scroll = reader->verticalScrollBar();
      scroll->setValue(scroll->value() + reader->cursorRect().top() - 16);
    });

    new QShortcut(QKeySequence::Find, this, [search] {
      search->setFocus();
      search->selectAll();
    });
    connect(search, &QLineEdit::textChanged, status, &QLabel::clear);
    connect(search, &QLineEdit::returnPressed, this, [reader, search, status] {
      auto text = search->text();
      if (text.isEmpty())
        return;
      auto document = reader->document();
      auto match = document->find(text, reader->textCursor());
      const bool wrapped = match.isNull();
      if (wrapped)
        match = document->find(text);
      QString message;
      if (match.isNull()) {
        message = "No matches";
        status->setText(message);
      } else {
        status->clear();
        reader->setTextCursor(match);
        message = matchContext(match);
        if (wrapped)
          message.prepend("Back to the beginning. ");
      }
      QAccessibleAnnouncementEvent event(search, message);
      QAccessible::updateAccessibility(&event);
    });
    reader->setFocus();
  }
};
