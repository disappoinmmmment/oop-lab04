#include "canvas.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>

Canvas::Canvas(QWidget *parent) : QWidget(parent)
{
    setObjectName("canvas");
    setAccessibleName(tr("Рабочая область редактора"));
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(250, 140);
}

void Canvas::refresh()
{
    update();
    emit stateChanged();
}

void Canvas::setTool(std::optional<ShapeKind> tool)
{
    m_tool = tool;
    setCursor(tool ? Qt::CrossCursor : Qt::ArrowCursor);
    setFocus();
    refresh();
}

void Canvas::placeAt(QPointF point)
{
    m_scene.add(*m_tool, point, rect());
    setTool(std::nullopt);
}

void Canvas::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), QColor("#ffffff"));
    if (shapeCount() == 0) {
        painter.setPen(QColor("#58677a"));
        const QString hint = m_tool ? tr("Щёлкните на холсте или нажмите Enter")
                                    : tr("Выберите фигуру на панели или нажмите 1–6");
        painter.drawText(rect().adjusted(12, 4, -12, -4), Qt::AlignCenter | Qt::TextWordWrap, hint);
    }
    for (int i = 0; i < shapeCount(); ++i)
        m_scene.at(i).draw(painter);
}

void Canvas::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    setFocus();
    if (m_tool) {
        placeAt(event->position());
        return;
    }
    Scene::Selection mode = Scene::Selection::Replace;
    // В Qt на Mac ControlModifier соответствует клавише Command.
    if (event->modifiers().testFlag(Qt::ControlModifier))
        mode = Scene::Selection::ToggleOverlap;
    else if (event->modifiers().testFlag(Qt::ShiftModifier))
        mode = Scene::Selection::ToggleTop;
    m_scene.selectAt(event->position(), mode);
    refresh();
}

bool Canvas::focusNextPrevChild(bool next)
{
    if (shapeCount() == 0 || !hasFocus())
        return QWidget::focusNextPrevChild(next);
    m_scene.selectNext(next, false);
    refresh();
    return true;
}

void Canvas::keyPressEvent(QKeyEvent *event)
{
    const int step = event->modifiers().testFlag(Qt::ShiftModifier) ? 20 : 5;
    QPointF delta;
    switch (event->key()) {
    case Qt::Key_Left:  delta = {-qreal(step), 0}; break;
    case Qt::Key_Right: delta = { qreal(step), 0}; break;
    case Qt::Key_Up:    delta = {0, -qreal(step)}; break;
    case Qt::Key_Down:  delta = {0,  qreal(step)}; break;
    case Qt::Key_Enter:
    case Qt::Key_Return:
        if (m_tool)
            placeAt(QRectF(rect()).center());
        return;
    case Qt::Key_Escape:
        m_scene.selectAll(false);
        setTool(std::nullopt);
        return;
    case Qt::Key_Space:
        if (event->modifiers().testFlag(Qt::ShiftModifier)) {
            m_scene.selectNext(true, true);
            refresh();
            return;
        }
        [[fallthrough]];
    default:
        QWidget::keyPressEvent(event);
        return;
    }
    m_scene.moveSelected(delta, rect());
    refresh();
}

void Canvas::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    m_scene.fitInside(rect());
    update();
}

void Canvas::recolor(QColor color)
{
    if (color.isValid()) {
        m_scene.recolorSelected(color);
        refresh();
    }
}

void Canvas::selectAll()
{
    m_scene.selectAll(true);
    refresh();
}

void Canvas::deleteSelected()
{
    m_scene.deleteSelected();
    refresh();
}

void Canvas::resizeSelection(qreal factor)
{
    m_scene.resizeSelected(factor, rect());
    refresh();
}
