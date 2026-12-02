#pragma once

#include "shapes.h"
#include <QMainWindow>
#include <array>

class QAction;
class Canvas;
class QLabel;
class QResizeEvent;

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void updateControls();
    void chooseColor();

    Canvas *m_canvas;
    QLabel *m_hint;
    QLabel *m_count;
    QAction *m_selectTool;
    std::array<QAction *, 6> m_shapeTools{};
    QAction *m_color;
    QAction *m_enlarge;
    QAction *m_shrink;
    QAction *m_delete;
    QAction *m_selectAll;
};
