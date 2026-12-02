#pragma once

#include "mystorage.h"
#include "shapes.h"

// Сцена управляет объектами и выделением без зависимости от окна и его событий.
class Scene
{
public:
    enum class Selection { Replace, ToggleTop, ToggleOverlap };

    int count() const { return static_cast<int>(m_shapes.getCount()); }
    const Shape &at(int index) const { return *m_shapes.getObject(index); }
    int selectedCount() const;
    QColor selectionColor() const;

    void add(ShapeKind kind, QPointF center, const QRectF &area);
    void selectAt(QPointF point, Selection mode);
    void selectNext(bool forward, bool extend);
    void selectAll(bool selected);
    void deleteSelected();
    void recolorSelected(QColor color);
    void moveSelected(QPointF delta, const QRectF &area);
    void resizeSelected(qreal factor, const QRectF &area);
    void fitInside(const QRectF &area);

private:
    MyStorage<std::unique_ptr<Shape>> m_shapes;
    int m_current = -1;
};
