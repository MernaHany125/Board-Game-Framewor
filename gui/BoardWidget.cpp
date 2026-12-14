#include "BoardWidget.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>

namespace {

    // Small repeatable offsets so every mark looks hand-drawn but does not jitter on repaint
    qreal wobble(int seed, int i) {
        const qreal v = std::sin(seed * 127.1 + i * 311.7) * 43758.5453;
        return (v - std::floor(v)) * 2 - 1;
    }

    void stroke(QPainter& p, const QPainterPath& path, qreal from, qreal to, qreal progress) {
        const qreal amount = std::clamp((progress - from) / (to - from), 0.0, 1.0);
        if (amount <= 0) return;
        if (amount >= 1) { p.drawPath(path); return; }
        QPolygonF points;
        for (int i = 0; i <= 24; i++) points << path.pointAtPercent(amount * i / 24);
        p.drawPolyline(points);
    }

    qreal cell_size(const BoardScene& s, const QRectF& area) {
        // Half a cell of paper is left around the board
        return std::min(area.width() / (s.cols + 1), area.height() / (s.rows + 1));
    }

} // namespace

QRectF cell_rect(const BoardScene& s, const QRectF& area, int r, int c) {
    const qreal size = cell_size(s, area);
    const QPointF origin(area.center().x() - size * s.cols / 2, area.center().y() - size * s.rows / 2);
    return { origin.x() + c * size, origin.y() + r * size, size, size };
}

void paint_mark(QPainter& p, const QRectF& box, const Cell& cell, bool counter, qreal progress, int seed) {
    const qreal size = box.width();
    QColor color = cell.owner >= 0 ? ink::Pens[cell.owner] : ink::Pencil;
    p.save();
    p.setBrush(Qt::NoBrush);

    if (cell.kind == Cell::Mark) {
        qreal pad = size * 0.24, width = size * 0.075;
        if (counter) {
            p.setPen(Qt::NoPen);
            p.setBrush(color);
            p.drawEllipse(box.adjusted(size * .12, size * .12, -size * .12, -size * .12));
            p.setBrush(Qt::NoBrush);
            color = ink::Paper;
            pad = size * 0.34;
            width = size * 0.065;
            progress = 1;
        }
        const QRectF b = box.adjusted(pad, pad, -pad, -pad);
        const qreal w = counter ? 0 : size * 0.03;
        p.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        auto near = [&](QPointF pt, int i) { return pt + QPointF(wobble(seed, i) * w, wobble(seed, i + 1) * w); };
        if (cell.text == "X") {
            QPainterPath a(near(b.topLeft(), 1)), c(near(b.topRight(), 5));
            a.quadTo(near(b.center(), 3), near(b.bottomRight(), 4));
            c.quadTo(near(b.center(), 7), near(b.bottomLeft(), 8));
            stroke(p, a, 0, .5, progress);
            stroke(p, c, .5, 1, progress);
        } else {
            QPainterPath o;
            const qreal start = 80 + wobble(seed, 1) * 25;
            o.arcMoveTo(b, start);
            o.arcTo(b, start, 360);
            if (!counter) o.lineTo(near(o.currentPosition() - QPointF(size * .05, 0), 2));
            stroke(p, o, 0, 1, progress);
        }
    } else if (cell.kind == Cell::Blocked) {
        // Scribbled out
        QPainterPath path;
        const QRectF b = box.adjusted(size * .16, size * .16, -size * .16, -size * .16);
        const int turns = 9;
        for (int i = 0; i <= turns; i++) {
            const qreal t = qreal(i) / turns;
            const QPointF pt(b.left() + b.width() * std::clamp(t + wobble(seed, i) * .04, 0.0, 1.0),
                             (i % 2 ? b.top() : b.bottom()) + wobble(seed, i + 20) * size * .05);
            i ? path.lineTo(pt) : path.moveTo(pt);
        }
        p.setPen(QPen(color, size * 0.04, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(path);
    } else if (cell.kind == Cell::Text || cell.kind == Cell::Hidden) {
        QFont font = p.font();
        font.setPixelSize(std::max(1, int(size * 0.58)));
        font.setWeight(cell.kind == Cell::Text ? QFont::DemiBold : QFont::Normal);
        p.setFont(font);
        p.setOpacity(p.opacity() * progress);
        p.setPen(color);
        p.drawText(box, Qt::AlignCenter, cell.text);
    }
    p.restore();
}

void paint_board(QPainter& p, const QRectF& area, const BoardScene& s) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath sheet;
    sheet.addRoundedRect(area, 4, 4);
    p.fillPath(sheet, ink::Paper);
    p.setClipPath(sheet);

    // Squared paper, lined up with the board
    const QRectF first = cell_rect(s, area, 0, 0);
    const qreal size = first.width(), pitch = size / 4;
    p.setPen(QPen(ink::Rule, 1));
    for (qreal x = first.x() - std::ceil((first.x() - area.x()) / pitch) * pitch; x < area.right(); x += pitch)
        p.drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()));
    for (qreal y = first.y() - std::ceil((first.y() - area.y()) / pitch) * pitch; y < area.bottom(); y += pitch)
        p.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));

    auto box = [&](const std::pair<int, int>& c) { return cell_rect(s, area, c.first, c.second); };
    QColor wash = ink::Highlighter;

    // Highlights go under the ink
    if (s.selected) p.fillRect(box(*s.selected), wash);
    wash.setAlpha(110);
    if (s.selected)
        for (auto& t : s.targets)
            if (s.at(t.first, t.second).kind == Cell::Empty) p.fillRect(box(t), wash);
    if (s.hover && s.targets.count(*s.hover)) p.fillRect(box(*s.hover), wash);
    // All lines are filled as one shape, so they do not get darker where they overlap
    QPainterPathStroker marker;
    marker.setWidth(size * 0.34);
    marker.setCapStyle(Qt::RoundCap);
    QPainterPath lines;
    lines.setFillRule(Qt::WindingFill);
    for (auto& l : s.lines) {
        QPainterPath line(cell_rect(s, area, l.r1, l.c1).center());
        line.lineTo(cell_rect(s, area, l.r2, l.c2).center());
        lines.addPath(marker.createStroke(line));
    }
    wash.setAlpha(200);
    p.fillPath(lines, wash);

    // Grid
    p.setPen(QPen(ink::Pencil, std::max(1.0, size * 0.022), Qt::SolidLine, Qt::RoundCap));
    p.setBrush(Qt::NoBrush);
    for (int r = 0; r < s.rows; r++)
        for (int c = 0; c < s.cols; c++)
            if (s.at(r, c).kind != Cell::Outside) p.drawRect(cell_rect(s, area, r, c));

    // Marks
    for (int r = 0; r < s.rows; r++)
        for (int c = 0; c < s.cols; c++) {
            const std::pair<int, int> here(r, c);
            const bool is_last = s.last == here;
            QRectF b = box(here);
            if (is_last && s.last_from)
                b.translate((box(*s.last_from).topLeft() - b.topLeft()) * (1 - s.progress));
            paint_mark(p, b, s.at(r, c), s.counters, is_last ? s.progress : 1, r * 7 + c + 1);
            if (is_last && s.progress >= 1) {           // small dot: most recent move
                p.setPen(Qt::NoPen);
                p.setBrush(ink::Pencil);
                p.drawEllipse(QPointF(b.right() - size * .11, b.top() + size * .11), size * .035, size * .035);
                p.setBrush(Qt::NoBrush);
            }
        }

    if (s.hover && s.targets.count(*s.hover) && s.at(s.hover->first, s.hover->second).kind == Cell::Empty) {
        p.setOpacity(.3);
        paint_mark(p, box(*s.hover), s.ghost, s.counters);
        p.setOpacity(1);
    }
    if (s.cursor) {
        p.setPen(QPen(ink::Pencil, std::max(2.0, size * .035)));
        const qreal in = size * .07;
        p.drawRoundedRect(box(*s.cursor).adjusted(in, in, -in, -in), 4, 4);
    }
    p.restore();
}

// ---------------- BoardWidget ----------------

BoardWidget::BoardWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(360, 360);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAccessibleName("Game board");
    animation.setDuration(220);
    animation.setStartValue(0.0);
    animation.setEndValue(1.0);
    animation.setEasingCurve(QEasingCurve::OutCubic);
    connect(&animation, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        scene.progress = v.toReal();
        update();
    });
}

void BoardWidget::set_scene(BoardScene next, bool animate) {
    const bool same_board = next.rows == scene.rows && next.cols == scene.cols;
    if (same_board) {
        next.hover = scene.hover;
        next.cursor = scene.cursor;
    }
    // A redraw that is not a new move must not cut a running animation short
    if (!animate && animation.state() == QAbstractAnimation::Running && next.last == scene.last)
        next.progress = scene.progress;
    else
        animation.stop();
    scene = std::move(next);
    if (animate) {
        scene.progress = 0;
        animation.start();
    }
    set_hover(scene.hover);
    update();
}

QPoint BoardWidget::cell_center(int r, int c) const {
    return cell_rect(scene, rect(), r, c).center().toPoint();
}

std::optional<std::pair<int, int>> BoardWidget::cell_at(QPointF pos) const {
    for (int r = 0; r < scene.rows; r++)
        for (int c = 0; c < scene.cols; c++)
            if (cell_rect(scene, rect(), r, c).contains(pos) && scene.at(r, c).kind != Cell::Outside)
                return std::make_pair(r, c);
    return std::nullopt;
}

void BoardWidget::set_hover(std::optional<std::pair<int, int>> cell) {
    if (cell && scene.drop)                             // show where the counter will land
        for (auto& t : scene.targets)
            if (t.second == cell->second) cell = t;
    if (cell != scene.hover) update();
    scene.hover = cell;
    setCursor(cell && scene.targets.count(*cell) ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

void BoardWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    if (scene.rows) paint_board(p, rect(), scene);
}

void BoardWidget::mouseMoveEvent(QMouseEvent* e) { set_hover(cell_at(e->position())); }
void BoardWidget::leaveEvent(QEvent*) { set_hover(std::nullopt); }

void BoardWidget::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton) return;
    scene.cursor.reset();
    update();
    if (auto cell = cell_at(e->position())) emit picked(cell->first, cell->second);
}

void BoardWidget::focusOutEvent(QFocusEvent* e) {
    scene.cursor.reset();
    update();
    QWidget::focusOutEvent(e);
}

void BoardWidget::keyPressEvent(QKeyEvent* e) {
    int dr = 0, dc = 0;
    switch (e->key()) {
    case Qt::Key_Up:    dr = -1; break;
    case Qt::Key_Down:  dr = 1;  break;
    case Qt::Key_Left:  dc = -1; break;
    case Qt::Key_Right: dc = 1;  break;
    case Qt::Key_Return: case Qt::Key_Enter: case Qt::Key_Space:
        if (scene.cursor) emit picked(scene.cursor->first, scene.cursor->second);
        return;
    default:
        if (e->text().size() == 1 && e->text()[0].isLetterOrNumber()
            && !(e->modifiers() & (Qt::ControlModifier | Qt::MetaModifier | Qt::AltModifier)))
            emit typed(e->text()[0].toUpper());
        else
            QWidget::keyPressEvent(e);
        return;
    }
    if (!scene.rows) return;
    if (!scene.cursor) {
        scene.cursor = std::make_pair(scene.rows / 2, scene.cols / 2);
    } else {
        const int r = scene.cursor->first + dr, c = scene.cursor->second + dc;
        if (r >= 0 && r < scene.rows && c >= 0 && c < scene.cols && scene.at(r, c).kind != Cell::Outside)
            scene.cursor = std::make_pair(r, c);
    }
    update();
}
