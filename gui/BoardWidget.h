#pragma once
// Draws a board as ink on squared paper, and turns clicks and keys into cell picks.

#include "GameSession.h"

#include <QColor>
#include <QVariantAnimation>
#include <QWidget>
#include <set>

namespace ink {
    inline const QColor Paper{ "#FBFBF6" }, Rule{ "#D5E0EA" }, Pencil{ "#59616E" }, Highlighter{ "#FFE14D" };
    inline const QColor Pens[2] = { QColor("#1D4FC4"), QColor("#CB2F3D") };   // player 1, player 2
}

struct BoardScene {
    int rows = 0, cols = 0;
    std::vector<Cell> cells;
    std::vector<Line> lines;
    bool drop = false;                                  // counters fall: a whole column acts as one square
    bool counters = false;                              // draw marks as movable counters
    std::set<std::pair<int, int>> targets;              // squares that can be picked
    std::optional<std::pair<int, int>> selected, cursor, hover, last, last_from;
    Cell ghost;                                         // what a click would place
    qreal progress = 1;                                 // how much of the last move is drawn

    const Cell& at(int r, int c) const { return cells[r * cols + c]; }
};

// Returns the rectangle of cell (r, c) when the board is drawn inside area.
QRectF cell_rect(const BoardScene& scene, const QRectF& area, int r, int c);
void paint_board(QPainter& p, const QRectF& area, const BoardScene& scene);
void paint_mark(QPainter& p, const QRectF& box, const Cell& cell, bool counter, qreal progress = 1, int seed = 0);

class BoardWidget : public QWidget {
    Q_OBJECT
public:
    explicit BoardWidget(QWidget* parent = nullptr);

    void set_scene(BoardScene scene, bool animate);
    QPoint cell_center(int r, int c) const;
    QSize sizeHint() const override { return { 560, 560 }; }

signals:
    void picked(int row, int col);
    void typed(QChar key);

protected:
    void paintEvent(QPaintEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void leaveEvent(QEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    void focusOutEvent(QFocusEvent*) override;

private:
    std::optional<std::pair<int, int>> cell_at(QPointF pos) const;
    void set_hover(std::optional<std::pair<int, int>> cell);

    BoardScene scene;
    QVariantAnimation animation;
};
