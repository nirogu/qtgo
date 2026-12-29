#pragma once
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
#include <QTextBrowser>
#include <QVBoxLayout>

class ManualDialog : public QDialog {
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
    search->setPlaceholderText("Find in manual (Ctrl+F)");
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
      if (match.isNull())
        match = document->find(text);
      if (match.isNull()) {
        status->setText("No matches");
        return;
      }
      status->clear();
      reader->setTextCursor(match);
    });
    reader->setFocus();
  }
};
