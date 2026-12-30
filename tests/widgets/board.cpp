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
  const auto plain = render();
  hover({24, 24});
  assert(render() == plain);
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
  board.setPreviewColor(Stone::Empty);
  assert(render() == plain);

  Position position;
  position.black.append({0, 0});
  board.setPosition(position);
  const auto occupied = render();
  assert(occupied != black);
  board.setPreviewColor(Stone::White);
  const auto outlined = render();
  assert(outlined != occupied);
  position.white.append({1, 0});
  board.setPosition(position);
  hover({39, 24});
  const auto whiteOutlined = render();
  board.setPreviewColor(Stone::Empty);
  assert(render() != whiteOutlined);
  position.white.clear();
  board.setPosition(position);
  board.setPreviewColor(Stone::White);
  hover({24, 24});
  assert(render() == outlined);
  hover({8, 24});
  assert(render() == outlined);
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
  QEvent leave(QEvent::Leave);
  QApplication::sendEvent(&board, &leave);
  assert(render() == keyboard);
  press(Qt::Key_Space);
  assert(move == QPoint(10, 9));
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
