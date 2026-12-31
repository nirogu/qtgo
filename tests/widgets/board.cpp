#include "board.hpp"
#include "checks.hpp"
#include <QApplication>
#include <cassert>

void checkBoardCoordinates() {
  Board board;
  board.resize(320, 320);
  auto plain = board.grab().toImage();
  board.setCoordinatesVisible(true);
  assert(board.grab().toImage() != plain);

  QPoint move = noPoint;
  board.play = [&](QPoint point) { move = point; };
  auto click = [&](QPointF point, Qt::MouseButton button = Qt::LeftButton) {
    QMouseEvent event(QEvent::MouseButtonPress, point, point, button, button,
                      Qt::NoModifier);
    QApplication::sendEvent(&board, &event);
  };
  click({8, 24}); // Row label
  assert(move == noPoint);
  click({24, 24}, Qt::RightButton);
  assert(move == noPoint);
  click({24, 24}); // Top left intersection
  assert(move == QPoint(0, 0));
  board.reset(15);
  board.setCoordinatesVisible(false);
  board.reset(19);
  assert(board.grab().toImage() == plain);
}

void checkCoordinateFont() {
  Board board;
  board.setCoordinatesVisible(true);
  auto render = [&](int pixels) {
    auto font = board.font();
    font.setPixelSize(pixels);
    board.setFont(font);
    return board.grab().toImage();
  };

  board.resize(640, 640);
  const auto small = render(12);
  const auto large = render(18);
  assert(small != large);
  // A larger font changes only the labels, never the playing area.
  auto grid = small.rect().adjusted(small.width() / 10, small.height() / 10,
                                    -small.width() / 10, -small.height() / 10);
  assert(small.copy(grid) == large.copy(grid));

  // On a 9x9 board the proportional size alone is already above 20 px.
  board.reset(9);
  assert(render(12) == render(24));
  assert(render(24) != render(30));

  // Oversized fonts converge on the largest size that fits the labels.
  board.reset(19);
  board.resize(320, 320);
  assert(render(24) == render(48));
}

void checkBoardPreview() {
  Board board;
  board.resize(320, 320);
  board.setFocusPolicy(Qt::StrongFocus);
  board.show();
  board.setFocus();
  QApplication::processEvents();
  assert(board.hasFocus());
  board.setCoordinatesVisible(true);
  assert(board.hasMouseTracking());
  auto hover = [&](QPointF point) {
    QMouseEvent event(QEvent::MouseMove, point, point, Qt::NoButton,
                      Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(&board, &event);
  };
  auto render = [&] { return board.grab().toImage(); };
  auto press = [&](Qt::Key key, bool repeat = false) {
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier, {}, repeat);
    QApplication::sendEvent(&board, &event);
    return event.isAccepted();
  };
  hover({24, 24});
  const auto plain = render();
  board.setPreviewColor(Stone::Black);
  const auto black = render();
  assert(black != plain);
  press(Qt::Key_Right);
  assert(render() != black);
  press(Qt::Key_Left);
  assert(render() == black);
  press(Qt::Key_Up);
  assert(render() == black);
  press(Qt::Key_Down);
  assert(render() != black);
  press(Qt::Key_Up);
  assert(render() == black);
  board.setPreviewColor(Stone::White);
  const auto white = render();
  assert(white != plain && white != black);
  // A mouse preview without focus and a keyboard preview look the same.
  board.clearFocus();
  assert(render() == white);
  board.setPreviewColor(Stone::Black);
  assert(render() == black);
  board.setPreviewColor(Stone::Empty);
  const auto empty = render();
  assert(empty != white && empty != black);
  // The square extends beyond the round preview at the top-left corner.
  const auto corner = QPoint(17, 17) * plain.devicePixelRatio();
  assert(plain.pixel(corner) != empty.pixel(corner));
  assert(black.pixel(corner) == plain.pixel(corner));
  assert(white.pixel(corner) == plain.pixel(corner));
  board.setFocus();
  hover({24, 24});
  assert(render() == plain);

  Position position;
  position.black.append({0, 0});
  board.setPosition(position);
  const auto occupied = render();
  assert(occupied != black);
  board.setPreviewColor(Stone::White);
  assert(render() == occupied);
  board.clearFocus();
  assert(render() == occupied);
  board.setPreviewColor(Stone::Empty);
  assert(render() != occupied);
  board.setPreviewColor(Stone::White);
  board.setFocus();
  position.white.append({1, 0});
  board.setPosition(position, Stone::White);
  hover({39, 24});
  const auto whiteOutlined = render();
  board.setPreviewColor(Stone::Empty);
  assert(render() == whiteOutlined);
  position.white.clear();
  board.setPosition(position);
  board.setPreviewColor(Stone::White);
  hover({24, 24});
  assert(render() == occupied);
  hover({8, 24});
  assert(render() == occupied);
  hover({160, 160});
  assert(render() != occupied);
  hover({161, 161});
  QPoint move = noPoint;
  board.play = [&](QPoint point) { move = point; };
  assert(!press(Qt::Key_A));
  press(Qt::Key_Return, true);
  assert(move == noPoint);
  press(Qt::Key_Space);
  assert(move == QPoint(9, 9));
  press(Qt::Key_Left);
  press(Qt::Key_Enter);
  assert(move == QPoint(8, 9));
  press(Qt::Key_Home);
  press(Qt::Key_Return);
  assert(move == QPoint(9, 9));
  press(Qt::Key_Right);
  const auto keyboard = render();
  hover({160, 160});
  assert(render() != keyboard);
  assert(board.accessibleDescription() == "K10, empty. White to play");
  QEvent leave(QEvent::Leave);
  QApplication::sendEvent(&board, &leave);
  assert(render() == keyboard);
  assert(board.accessibleDescription() == "L10, empty. White to play");
  press(Qt::Key_Space);
  assert(move == QPoint(10, 9));
}

void checkPersistentBoardCursor() {
  Board board;
  board.resize(320, 320);
  board.setFocusPolicy(Qt::StrongFocus);
  board.show();
  QApplication::processEvents();
  auto render = [&] { return board.grab().toImage(); };
  auto press = [&](Qt::Key key) {
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
    QApplication::sendEvent(&board, &event);
  };
  auto checkCursor = [&] {
    board.clearFocus();
    const auto unfocused = render();
    board.setFocus();
    press(Qt::Key_Home);
    const auto centered = render();
    assert(centered != unfocused);
    // The cursor must leave the score mark or winning line visible.
    const auto center = centered.rect().center();
    assert(centered.pixel(center) == unfocused.pixel(center));
    press(Qt::Key_Right);
    const auto moved = render();
    assert(moved != centered && moved != unfocused);
    board.clearFocus();
    assert(render() == unfocused);
  };

  board.reset(19);
  board.setCoordinatesVisible(true);
  board.setScoreMarks({{{9, 9}}, {}, {}});
  checkCursor();

  board.reset(15);
  Position position;
  for (int x = 5; x <= 9; ++x)
    position.black.append({x, 7});
  position.winningLine = QLine(position.black.first(), position.black.last());
  board.setPosition(position);
  checkCursor();
}

void expectAnnouncements(const QStringList &expected,
                         const std::function<void()> &action, QWidget *board,
                         const QStringList &expectedDescriptions) {
  const bool active = QAccessible::isActive();
  QAccessible::setActive(true);
  static QWidget *target;
  static QStringList announcements, descriptions;
  target = board;
  announcements.clear();
  descriptions.clear();
  auto previous =
      QAccessible::installUpdateHandler([](QAccessibleEvent *event) {
        if (event->type() == QAccessible::Announcement)
          announcements.append(
              static_cast<QAccessibleAnnouncementEvent *>(event)->message());
        if (target && event->type() == QAccessible::DescriptionChanged &&
            event->object() == target)
          descriptions.append(target->accessibleDescription());
      });
  action();
  QAccessible::installUpdateHandler(previous);
  target = nullptr;
  // Some Qt platform plugins cannot activate accessibility offscreen.
  if (QAccessible::isActive() && announcements != expected)
    qFatal("Expected announcements '%s', got '%s'",
           qPrintable(expected.join(" | ")),
           qPrintable(announcements.join(" | ")));
  if (QAccessible::isActive() && descriptions != expectedDescriptions)
    qFatal("Expected board descriptions '%s', got '%s'",
           qPrintable(expectedDescriptions.join(" | ")),
           qPrintable(descriptions.join(" | ")));
  QAccessible::setActive(active);
}

void checkAccessibleBoardCursor() {
  Board board;
  board.setFocusPolicy(Qt::StrongFocus);
  board.show();
  board.setFocus();
  QApplication::processEvents();
  auto accessible = QAccessible::queryAccessibleInterface(&board);
  assert(accessible && accessible->state().focused);
  auto description = [&] { return accessible->text(QAccessible::Description); };
  auto press = [&](Qt::Key key) {
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
    QApplication::sendEvent(&board, &event);
  };

  press(Qt::Key_Home);
  assert(description() == "K10, empty");
  board.setPreviewColor(Stone::Black);
  press(Qt::Key_Left);
  press(Qt::Key_Left);
  assert(description() == "H10, empty. Black to play");
  board.setCoordinatesVisible(true);
  press(Qt::Key_Right);
  press(Qt::Key_Up);
  assert(description() == "J11, empty. Black to play");
  board.reset(9);
  assert(description() == "E5, empty");
  for (int i = 0; i < 5; ++i) {
    press(Qt::Key_Left);
    press(Qt::Key_Down);
  }
  assert(description() == "A1, empty");
  expectAnnouncements({"No moves yet"}, [&] { press(Qt::Key_End); });
  assert(description() == "A1, empty");
  expectAnnouncements({"E5, empty"}, [&] {
    press(Qt::Key_Left); // Already on the edge.
    press(Qt::Key_Home);
  });
  assert(description() == "E5, empty");
  Position position;
  position.white.append({4, 4});
  position.black.append({5, 4});
  position.lastMove = Move::place({4, 4});
  board.setPosition(position);
  assert(description() == "E5, white stone, last move");
  position.lastMove = passMove;
  board.setPosition(position);
  assert(description() == "E5, white stone");
  board.setScoreMarks({{{4, 4}}, {{3, 4}}, {{4, 4}}});
  assert(description() == "E5, white stone, dead, black territory");
  press(Qt::Key_Left);
  assert(description() == "D5, empty, white territory");
  expectAnnouncements({"The last move was a pass"},
                      [&] { press(Qt::Key_End); });
  assert(description() == "D5, empty, white territory");
  board.setScoreMarks({});
  assert(description() == "D5, empty");
  position.lastMove = resignMove;
  board.setPosition(position);
  expectAnnouncements({"The last move was a resignation"},
                      [&] { press(Qt::Key_End); });
  assert(description() == "D5, empty");
  press(Qt::Key_Right);
  press(Qt::Key_Right);
  assert(description() == "F5, black stone");
  board.setPosition({});
  assert(description() == "F5, empty");

  board.reset(15);
  position = {};
  position.winningLine = QLine(7, 7, 11, 3);
  for (int i = 0; i < 5; ++i)
    position.black.append({7 + i, 7 - i});
  board.setPosition(position);
  assert(description() == "H8, black stone, winning line");
  press(Qt::Key_Right);
  assert(description() == "J8, empty");
  press(Qt::Key_Up);
  assert(description() == "J9, black stone, winning line");
}

void checkBoardIndicators() {
  Board board;
  board.resize(320, 320);
  board.reset(9);
  Position position;
  position.white.append({4, 4});
  board.setPosition(position);
  const auto plain = board.grab().toImage();
  const QPoint center(plain.width() / 2, plain.height() / 2);
  ScoreMarks marks;
  marks.dead.append({4, 4});
  board.setScoreMarks(marks);
  const auto cross = board.grab().toImage().pixelColor(center);
  assert(cross.red() > cross.green() && cross.red() > cross.blue());
  board.setScoreMarks({});
  assert(board.grab().toImage() == plain);
  position.lastMove = Move::place({4, 4});
  board.setPosition(position);
  const auto marked = board.grab().toImage();
  assert(qGray(marked.pixel(center)) < qGray(plain.pixel(center)));

  board.reset(15);
  position = {};
  for (int x = 5; x <= 9; ++x)
    position.black.append({x, 7});
  board.setPosition(position);
  const auto stones = board.grab().toImage();
  position.winningLine = QLine(position.black.first(), position.black.last());
  board.setPosition(position);
  const auto win = board.grab().toImage();
  assert(win.pixel(center) != stones.pixel(center));
}
