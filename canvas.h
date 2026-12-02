#pragma once

#include "scene.h"
#include <QWidget>
#include <optional>

class Canvas : public QWidget
{
    Q_OBJECT

public:
    explicit Canvas(QWidget *parent = nullptr);

    void setTool(std::optional<ShapeKind> tool);
    std::optional<ShapeKind> tool() const { return m_tool; }
    int shapeCount() const { return m_scene.count(); }
    int selectedCount() const { return m_scene.selectedCount(); }
    const Shape &shapeAt(int index) const { return m_scene.at(index); }
    QColor selectionColor() const { return m_scene.selectionColor(); }
    void recolor(QColor color);
    void selectAll();
    void deleteSelected();
    void resizeSelection(qreal factor);

signals:
    void stateChanged();

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool focusNextPrevChild(bool next) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void placeAt(QPointF point);
    void refresh();
    Scene m_scene;
    std::optional<ShapeKind> m_tool;
};
