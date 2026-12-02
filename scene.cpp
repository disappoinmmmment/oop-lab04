#include "scene.h"

int Scene::selectedCount() const
{
    int total = 0;
    for (int i = 0; i < count(); ++i)
        total += at(i).isSelected();
    return total;
}

QColor Scene::selectionColor() const
{
    for (int i = count() - 1; i >= 0; --i) {
        if (at(i).isSelected())
            return at(i).color();
    }
    return {};
}

void Scene::add(ShapeKind kind, QPointF center, const QRectF &area)
{
    auto shape = makeShape(kind, center);
    shape->fitInside(area);
    selectAll(false);
    shape->setSelected(true);
    m_shapes.add(std::move(shape));
    m_current = count() - 1;
}

void Scene::selectAt(QPointF point, Selection mode)
{
    if (mode == Selection::Replace)
        selectAll(false);

    // Последняя нарисованная фигура видна сверху. При выборе пересечения
    // включаем все найденные фигуры, а повторным щелчком снимаем их выделение.
    std::vector<Shape *> hits;
    bool select = false;
    for (int i = count() - 1; i >= 0; --i) {
        Shape *shape = m_shapes.getObject(i).get();
        if (!shape->contains(point))
            continue;
        if (hits.empty())
            m_current = i;
        hits.push_back(shape);
        select = select || !shape->isSelected();
        if (mode != Selection::ToggleOverlap)
            break;
    }
    for (Shape *shape : hits)
        shape->setSelected(select);
}

void Scene::selectNext(bool forward, bool extend)
{
    if (count() == 0)
        return;
    int next = m_current < 0 ? (forward ? 0 : count() - 1)
                             : (m_current + (forward ? 1 : -1) + count()) % count();
    if (!extend)
        selectAll(false);
    m_shapes.getObject(next)->setSelected(true);
    m_current = next;
}

void Scene::selectAll(bool selected)
{
    for (int i = 0; i < count(); ++i)
        m_shapes.getObject(i)->setSelected(selected);
    m_current = selected ? count() - 1 : -1;
}

void Scene::deleteSelected()
{
    // Обратный обход сохраняет индексы объектов, до которых ещё не дошли.
    for (int i = count() - 1; i >= 0; --i) {
        if (at(i).isSelected())
            m_shapes.remove(i);
    }
    m_current = -1;
}

void Scene::recolorSelected(QColor color)
{
    for (int i = 0; i < count(); ++i) {
        if (at(i).isSelected())
            m_shapes.getObject(i)->setColor(color);
    }
}

void Scene::moveSelected(QPointF delta, const QRectF &area)
{
    QRectF groupBounds;
    for (int i = 0; i < count(); ++i) {
        if (at(i).isSelected())
            groupBounds = groupBounds.united(at(i).bounds());
    }
    if (groupBounds.isEmpty())
        return;
    // Общий допустимый шаг сохраняет расстояния между выбранными фигурами.
    delta = Shape::constrainedMove(groupBounds, delta, area);
    for (int i = 0; i < count(); ++i) {
        if (at(i).isSelected())
            m_shapes.getObject(i)->moveBy(delta);
    }
}

void Scene::resizeSelected(qreal factor, const QRectF &area)
{
    for (int i = 0; i < count(); ++i) {
        if (at(i).isSelected())
            m_shapes.getObject(i)->resizeBy(factor, area);
    }
}

void Scene::fitInside(const QRectF &area)
{
    for (int i = 0; i < count(); ++i)
        m_shapes.getObject(i)->fitInside(area);
}
