#pragma once

#include <QColor>
#include <QPainterPath>
#include <QRectF>
#include <memory>

class QPainter;

enum class ShapeKind { Circle, Square, Ellipse, Rectangle, Triangle, Segment };

class Shape
{
public:
    virtual ~Shape() = default;

    void draw(QPainter &painter) const;
    bool contains(QPointF point) const;
    QRectF bounds() const;

    bool isSelected() const { return m_selected; }
    void setSelected(bool selected) { m_selected = selected; }
    QColor color() const { return m_color; }
    void setColor(QColor color) { m_color = color; }

    // Для нескольких фигур проверяем общие границы и сдвигаем всех на один шаг.
    static QPointF constrainedMove(const QRectF &bounds, QPointF delta, const QRectF &area);
    void moveBy(QPointF delta);
    void resizeBy(qreal factor, const QRectF &area);
    void fitInside(const QRectF &area);

protected:
    Shape(QPointF center, QSizeF size, QColor color, bool filled = true);
    virtual QPainterPath outline(const QRectF &rect) const = 0;

private:
    QRectF m_rect;
    QColor m_color;
    bool m_filled;
    bool m_selected = false;
};

std::unique_ptr<Shape> makeShape(ShapeKind kind, QPointF center);
