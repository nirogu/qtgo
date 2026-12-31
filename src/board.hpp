#pragma once
#include "settings.hpp"
#include <QAccessible>
#include <QFontMetricsF>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QWidget>
#include <QtMath>
#include <functional>
#include <utility>

class Board : public QWidget {
  struct Colors {
    QColor surface, grid, star;
  };
  inline static const QMap<BoardTheme, Colors> themes{
      {BoardTheme::Honey, {"#e7bc80", "#674222", "#422919"}},
      {BoardTheme::Maple, {"#f5dfb9", "#795131", "#50321e"}},
      {BoardTheme::Walnut, {"#805139", "#f5d8ae", "#fff0d5"}},
      {BoardTheme::Slate, {"#adbfce", "#31465a", "#162a3c"}}};
  Colors colors;
  StoneStyle stoneStyle;
  bool showCoordinates = false;
  int boardSize = 19;
  Position current;
  ScoreMarks marks;
  QPoint cursorPoint{9, 9};
  bool showCursor = false;
  QPointF pointer = noPoint;
  Stone previewColor = Stone::Empty;

public:
  // Leave unset for a read-only board, such as the one in History.
  std::function<void(QPoint)> play;

  explicit Board(BoardAppearance appearance = {}) {
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setAccessibleName("Board");
    updateCursor();
    setAppearance(appearance);
  }

  void setAppearance(BoardAppearance appearance) {
    colors = themes.value(appearance.theme);
    stoneStyle = appearance.stones;
    update();
  }

  void setPreviewColor(Stone color) {
    previewColor = color;
    updateCursor();
  }

  void setCoordinatesVisible(bool visible) {
    showCoordinates = visible;
    updateCursor();
  }

  // Screen readers can read each description change, even within one move.
  void setPosition(Position position, Stone preview = Stone::Empty) {
    current = std::move(position);
    marks = {};
    setPreviewColor(preview);
  }

  void setScoreMarks(ScoreMarks scoreMarks) {
    marks = std::move(scoreMarks);
    updateCursor();
  }

  void announce(const QString &text) {
    QAccessibleAnnouncementEvent event(this, text);
    QAccessible::updateAccessibility(&event);
  }

  void announceCursor() {
    if (hasFocus())
      announce(intersectionText());
  }

  void reset(int size) {
    pointer = noPoint;
    boardSize = size;
    cursorPoint = {boardSize / 2, boardSize / 2};
    showCursor = false;
    setPosition({});
  }

private:
  double margin() const { return showCoordinates ? 1.55 : 0.8; }

  double step() const {
    return qMin(width(), height()) / (boardSize - 1 + 2 * margin());
  }
  QPointF origin() const {
    double r = step() * (boardSize - 1) / 2;
    return {width() / 2.0 - r, height() / 2.0 - r};
  }
  QPoint intersection(QPointF pos) const {
    auto point = ((pos - origin()) / step()).toPoint();
    return onBoard(point, boardSize) ? point : noPoint;
  }
  // Preview and keyboard activation must use the same intersection, including
  // when the mouse is outside the grid or over a coordinate label.
  QPoint activePoint() const {
    const auto hovered = intersection(pointer);
    return !showCursor && hovered != noPoint ? hovered : cursorPoint;
  }

  bool onWinningLine(QPoint point) const {
    const auto line = current.winningLine;
    if (line.isNull())
      return false;
    const int steps = qMax(qAbs(line.dx()), qAbs(line.dy()));
    const auto direction = (line.p2() - line.p1()) / steps;
    for (int i = 0; i <= steps; ++i)
      if (line.p1() + i * direction == point)
        return true;
    return false;
  }

  QString intersectionText() const {
    const auto point = activePoint();
    QString text = boardCoordinate(boardSize, point);
    if (current.black.contains(point))
      text += ", black stone";
    else if (current.white.contains(point))
      text += ", white stone";
    else
      text += ", empty";
    if (point == current.lastMove.point)
      text += ", last move";
    if (marks.dead.contains(point))
      text += ", dead";
    if (marks.blackTerritory.contains(point))
      text += ", black territory";
    if (marks.whiteTerritory.contains(point))
      text += ", white territory";
    if (onWinningLine(point))
      text += ", winning line";
    return text;
  }

  void updateCursor(bool speak = false) {
    update();
    auto description = intersectionText();
    if (previewColor != Stone::Empty)
      description += ". " + playerName(previewColor) + " to play";
    if (description == accessibleDescription())
      return;
    setAccessibleDescription(description);
    if (speak)
      announceCursor();
  }

  void resizeEvent(QResizeEvent *event) override {
    QWidget::resizeEvent(event);
    if (!showCursor && pointer != noPoint)
      updateCursor();
  }
  void mouseMoveEvent(QMouseEvent *event) override {
    auto previous = intersection(pointer);
    pointer = event->position();
    if (showCursor || previous != intersection(pointer)) {
      showCursor = false;
      updateCursor();
    }
  }
  void leaveEvent(QEvent *) override {
    pointer = noPoint;
    updateCursor();
  }
  void mousePressEvent(QMouseEvent *event) override {
    if (event->button() != Qt::LeftButton)
      return;
    pointer = event->position();
    auto p = intersection(pointer);
    if (p == noPoint) {
      updateCursor();
      return;
    }
    showCursor = false;
    cursorPoint = p;
    updateCursor();
    if (play)
      play(p);
  }
  void focusInEvent(QFocusEvent *event) override {
    showCursor = event->reason() != Qt::MouseFocusReason;
    updateCursor();
  }
  void focusOutEvent(QFocusEvent *) override { update(); }

  void jumpToLastMove() {
    switch (current.lastMove.kind) {
    case Move::Place:
      cursorPoint = current.lastMove.point;
      showCursor = true;
      updateCursor();
      announceCursor(); // Also repeat the location if we're already there.
      break;
    case Move::Start:
      announce("No moves yet");
      break;
    case Move::Pass:
      announce("The last move was a pass");
      break;
    case Move::Resign:
      announce("The last move was a resignation");
      break;
    }
  }

  void keyPressEvent(QKeyEvent *event) override {
    auto point = activePoint();
    QPoint delta;
    switch (event->key()) {
    case Qt::Key_Home:
      point = {boardSize / 2, boardSize / 2};
      break;
    case Qt::Key_End:
      if (!event->isAutoRepeat())
        jumpToLastMove();
      return;
    case Qt::Key_Left:
      delta = {-1, 0};
      break;
    case Qt::Key_Right:
      delta = {1, 0};
      break;
    case Qt::Key_Up:
      delta = {0, -1};
      break;
    case Qt::Key_Down:
      delta = {0, 1};
      break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
    case Qt::Key_Space:
      if (play && !event->isAutoRepeat())
        play(point);
      break;
    default:
      QWidget::keyPressEvent(event);
      return;
    }
    cursorPoint = onBoard(point + delta, boardSize) ? point + delta : point;
    showCursor = true;
    updateCursor(true);
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(origin());
    const double spacing = step();
    drawGrid(p, spacing);
    if (showCoordinates)
      drawCoordinates(p, spacing);
    drawStarPoints(p, spacing);
    drawStones(p, spacing, current.black, Stone::Black);
    drawStones(p, spacing, current.white, Stone::White);
    if (!marks.empty())
      drawScoreMarks(p, spacing);
    drawIndicators(p, spacing);
  }

  void drawGrid(QPainter &p, double s) const {
    const double edge = (boardSize - 1) * s;
    const double padding = margin() * s;
    const double side = edge + 2 * padding;
    p.fillRect(QRectF(-padding, -padding, side, side), colors.surface);
    p.setPen(colors.grid);
    for (int i = 0; i < boardSize; ++i) {
      p.drawLine(QPointF(i * s, 0), QPointF(i * s, edge));
      p.drawLine(QPointF(0, i * s), QPointF(edge, i * s));
    }
  }

  QFont coordinateFont(double spacing) const {
    QFont label = font();
    const int preferred = qMax(fontInfo().pixelSize(), qRound(spacing * .47));
    // Leave space between labels, even with proportional digits.
    for (int pixels = qMin(preferred, qFloor(spacing)); pixels > 1; --pixels) {
      label.setPixelSize(pixels);
      const QFontMetricsF metrics(label, this);
      if (metrics.height() > spacing)
        continue;
      qreal widest = 0;
      for (int i = 0; i < boardSize; ++i) {
        widest = qMax(widest, metrics.horizontalAdvance(boardColumns.at(i)));
        widest =
            qMax(widest, metrics.horizontalAdvance(QString::number(i + 1)));
      }
      if (widest <= spacing * .9)
        return label;
    }
    label.setPixelSize(1);
    return label;
  }

  void drawCoordinates(QPainter &p, double s) const {
    p.setFont(coordinateFont(s));
    for (int i = 0; i < boardSize; ++i) {
      const double start = (i - .5) * s;
      for (double side : {-1.5 * s, (boardSize - .5) * s}) {
        p.drawText(QRectF(start, side, s, s), Qt::AlignCenter,
                   boardColumns.mid(i, 1));
        p.drawText(QRectF(side, start, s, s), Qt::AlignCenter,
                   QString::number(boardSize - i));
      }
    }
  }

  void drawStarPoints(QPainter &p, double s) const {
    p.setBrush(colors.star);
    int inset = boardSize == 9 ? 2 : 3;
    for (int x : {inset, boardSize / 2, boardSize - 1 - inset})
      for (int y : {inset, boardSize / 2, boardSize - 1 - inset})
        if (boardSize == 19 || (x == boardSize / 2) == (y == boardSize / 2))
          p.drawEllipse(QPointF(x * s, y * s), s * .08, s * .08);
  }

  void drawStones(QPainter &p, double s, const QList<QPoint> &stones,
                  Stone color) const {
    const bool white = color == Stone::White;
    for (QPoint v : stones) {
      auto center = QPointF(v) * s;
      if (stoneStyle == StoneStyle::Flat) {
        p.setBrush(white ? Qt::white : Qt::black);
      } else {
        QRadialGradient gradient(center, s * .62,
                                 center - QPointF(.16 * s, .2 * s));
        gradient.setColorAt(0, QColor(white ? "#ffffff" : "#525358"));
        gradient.setColorAt(1, QColor(white ? "#d6d4ce" : "#101114"));
        p.setBrush(gradient);
      }
      p.drawEllipse(center, s * .47, s * .47);
      if (v == current.lastMove.point) {
        p.setBrush(white ? Qt::black : Qt::white);
        p.drawEllipse(center, s * .11, s * .11);
      }
    }
  }

  void drawScoreMarks(QPainter &p, double s) const {
    const double side = qMax(5.0, s * .28);
    auto territory = [&](const QList<QPoint> &points, QColor fill) {
      p.setBrush(fill);
      p.setPen(QPen(colors.star, 1));
      for (QPoint point : points) {
        QRectF square(0, 0, side, side);
        square.moveCenter(QPointF(point) * s);
        p.drawRect(square);
      }
    };
    territory(marks.blackTerritory, QColor("#191817"));
    territory(marks.whiteTerritory, Qt::white);

    // A white outline keeps the cross visible on both stone colors.
    const double width = qMax(1.8, .085 * s);
    for (QPoint point : marks.dead) {
      auto center = QPointF(point) * s;
      for (const auto &pen :
           {QPen(Qt::white, width + 2, Qt::SolidLine, Qt::RoundCap),
            QPen(QColor("#a42a24"), width, Qt::SolidLine, Qt::RoundCap)}) {
        p.setPen(pen);
        for (int sign : {-1, 1}) {
          QPointF arm(.21 * s, sign * .21 * s);
          p.drawLine(center - arm, center + arm);
        }
      }
    }
  }

  void drawIndicators(QPainter &p, double s) const {
    auto position = [s](QPoint v) { return QPointF(v) * s; };
    const auto &winningLine = current.winningLine;
    if (!winningLine.isNull()) {
      p.setPen(QPen(QColor("#dc4933"), s * .11, Qt::SolidLine, Qt::RoundCap));
      p.drawLine(position(winningLine.p1()), position(winningLine.p2()));
    }

    const auto point = hasFocus() ? activePoint() : intersection(pointer);
    const bool preview = winningLine.isNull() && previewColor != Stone::Empty;
    if (point == noPoint || (!hasFocus() && !preview))
      return;
    if (preview && !current.black.contains(point) &&
        !current.white.contains(point)) {
      p.setOpacity(.6);
      drawStones(p, s, {point}, previewColor);
      p.setOpacity(1);
    }

    const double width = qBound(1.0, s * .045, 3.0);
    QRectF cursor(0, 0, s * .94, s * .94);
    cursor.moveCenter(position(point));
    p.setBrush(Qt::NoBrush);
    for (const auto &pen :
         {QPen(Qt::black, width * 3), QPen(Qt::white, width)}) {
      p.setPen(pen);
      p.drawRoundedRect(cursor, s * .18, s * .18);
    }
  }
};
