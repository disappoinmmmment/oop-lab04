#include "shapes.h"

#include <QPainter>
#include <algorithm>

namespace {
// Поля хватает для контура фигуры и внешней пунктирной рамки.
constexpr qreal outerMargin = 5.0;
constexpr qreal minimumSide = 12.0;

class Ellipse : public Shape
{
public:
    explicit Ellipse(QPointF center) : Ellipse(center, {112, 68}, QColor("#93c5fd")) {}

protected:
    Ellipse(QPointF center, QSizeF size, QColor color) : Shape(center, size, color) {}

    QPainterPath outline(const QRectF &rect) const override
    {
        QPainterPath path;
        path.addEllipse(rect);
        return path;
    }
};

class Circle final : public Ellipse
{
public:
    explicit Circle(QPointF center) : Ellipse(center, {90, 90}, QColor("#74c7b1")) {}
};

class Rectangle : public Shape
{
public:
    explicit Rectangle(QPointF center) : Rectangle(center, {116, 66}, QColor("#f0b481")) {}

protected:
    Rectangle(QPointF center, QSizeF size, QColor color) : Shape(center, size, color) {}

    QPainterPath outline(const QRectF &rect) const override
    {
        QPainterPath path;
        path.addRect(rect);
        return path;
    }
};

class Square final : public Rectangle
{
public:
    explicit Square(QPointF center) : Rectangle(center, {82, 82}, QColor("#c1abdf")) {}
};

class Triangle final : public Shape
{
public:
    explicit Triangle(QPointF center) : Shape(center, {104, 84}, QColor("#edc75f")) {}

private:
    QPainterPath outline(const QRectF &rect) const override
    {
        QPainterPath path;
        path.moveTo(rect.center().x(), rect.top());
        path.lineTo(rect.bottomRight());
        path.lineTo(rect.bottomLeft());
        path.closeSubpath();
        return path;
    }
};

class Segment final : public Shape
{
public:
    explicit Segment(QPointF center) : Shape(center, {105, 62}, QColor("#356399"), false) {}

private:
    QPainterPath outline(const QRectF &rect) const override
    {
        QPainterPath path(rect.bottomLeft());
        path.lineTo(rect.topRight());
        return path;
    }
};
}

Shape::Shape(QPointF center, QSizeF size, QColor color, bool filled)
    : m_rect(QPointF(), size), m_color(color), m_filled(filled)
{
    m_rect.moveCenter(center);
}

void Shape::draw(QPainter &painter) const
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(m_filled ? m_color.darker(165) : m_color,
                        m_filled ? 2 : 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(m_filled ? QBrush(m_color) : QBrush(Qt::NoBrush));
    painter.drawPath(outline(m_rect));

    if (m_selected) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor("#174997"), 1.5, Qt::DashLine));
        painter.drawRect(m_rect.adjusted(-3, -3, 3, 3));
    }
    painter.restore();
}

bool Shape::contains(QPointF point) const
{
    const QPainterPath path = outline(m_rect);
    if (m_filled && path.contains(point))
        return true;

    // У отрезка нет площади. Небольшая полоса вокруг контура облегчает выбор мышью.
    QPainterPathStroker hitStroke;
    hitStroke.setWidth(m_filled ? 4 : 10);
    hitStroke.setCapStyle(Qt::RoundCap);
    hitStroke.setJoinStyle(Qt::RoundJoin);
    return hitStroke.createStroke(path).contains(point);
}

QRectF Shape::bounds() const
{
    return m_rect.adjusted(-outerMargin, -outerMargin, outerMargin, outerMargin);
}

QPointF Shape::constrainedMove(const QRectF &bounds, QPointF delta, const QRectF &area)
{
    // Подгонка размера вызывается до сдвига. При погрешности округления
    // правая граница допустимого шага может оказаться чуть меньше левой.
    const qreal left = area.left() - bounds.left();
    const qreal top = area.top() - bounds.top();
    return {std::clamp(delta.x(), left, std::max(left, area.right() - bounds.right())),
            std::clamp(delta.y(), top, std::max(top, area.bottom() - bounds.bottom()))};
}

void Shape::moveBy(QPointF delta)
{
    m_rect.translate(delta);
}

void Shape::resizeBy(qreal factor, const QRectF &area)
{
    if (factor <= 0)
        return;
    const QPointF center = m_rect.center();
    const qreal minimumScale = minimumSide / std::min(m_rect.width(), m_rect.height());
    m_rect.setSize(m_rect.size() * std::max(factor, minimumScale));
    m_rect.moveCenter(center);
    fitInside(area);
}

void Shape::fitInside(const QRectF &area)
{
    const QSizeF room = area.adjusted(outerMargin, outerMargin, -outerMargin, -outerMargin).size();
    if (room.isEmpty())
        return;

    // Одинаковый коэффициент по двум осям сохраняет пропорции круга и квадрата.
    const qreal factor = std::min({1.0, room.width() / m_rect.width(), room.height() / m_rect.height()});
    const QPointF center = m_rect.center();
    m_rect.setSize(m_rect.size() * factor);
    m_rect.moveCenter(center);
    moveBy(constrainedMove(bounds(), {}, area));
}

std::unique_ptr<Shape> makeShape(ShapeKind kind, QPointF center)
{
    switch (kind) {
    case ShapeKind::Circle:    return std::make_unique<Circle>(center);
    case ShapeKind::Square:    return std::make_unique<Square>(center);
    case ShapeKind::Ellipse:   return std::make_unique<Ellipse>(center);
    case ShapeKind::Rectangle: return std::make_unique<Rectangle>(center);
    case ShapeKind::Triangle:  return std::make_unique<Triangle>(center);
    case ShapeKind::Segment:   return std::make_unique<Segment>(center);
    }
    return nullptr;
}
