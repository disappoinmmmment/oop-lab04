#include "mainwindow.h"
#include "canvas.h"

#include <QAction>
#include <QActionGroup>
#include <QColorDialog>
#include <QLabel>
#include <QMenuBar>
#include <QPainter>
#include <QResizeEvent>
#include <QStatusBar>
#include <QToolBar>
#include <algorithm>

namespace {
struct ToolInfo
{
    ShapeKind kind;
    const char *caption;
    const char *objectName;
};

constexpr std::array<ToolInfo, 6> tools{{
    {ShapeKind::Circle,    "Круг",          "toolCircle"},
    {ShapeKind::Square,    "Квадрат",       "toolSquare"},
    {ShapeKind::Ellipse,   "Эллипс",        "toolEllipse"},
    {ShapeKind::Rectangle, "Прямоугольник", "toolRectangle"},
    {ShapeKind::Triangle,  "Треугольник",   "toolTriangle"},
    {ShapeKind::Segment,   "Отрезок",       "toolSegment"}
}};

QIcon toolIcon(std::optional<ShapeKind> kind)
{
    QPixmap pixmap(64, 64);
    pixmap.setDevicePixelRatio(2);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    if (kind) {
        // Значок использует тот же контур, что и фигура на холсте.
        auto shape = makeShape(*kind, {});
        const qreal scale = 30.0 / std::max(shape->bounds().width(), shape->bounds().height());
        painter.translate(16, 16);
        painter.scale(scale, scale);
        shape->draw(painter);
    } else {
        QPainterPath cursor;
        cursor.moveTo(6, 3);
        cursor.lineTo(26, 17);
        cursor.lineTo(17, 18);
        cursor.lineTo(21, 27);
        cursor.lineTo(17, 29);
        cursor.lineTo(13, 20);
        cursor.lineTo(7, 26);
        cursor.closeSubpath();
        painter.setBrush(QColor("#385879"));
        painter.setPen(QPen(Qt::white, 1));
        painter.drawPath(cursor);
    }
    return QIcon(pixmap);
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_canvas(new Canvas(this)),
      m_hint(new QLabel(this)), m_count(new QLabel(this))
{
    setWindowTitle("Визуальный редактор — ЛР 4");
    setCentralWidget(m_canvas);
    menuBar()->setNativeMenuBar(false);
    auto *shapesMenu = menuBar()->addMenu("Фигуры");
    auto *editMenu = menuBar()->addMenu("Правка");
    auto *bar = addToolBar("Инструменты");
    bar->setMovable(false);
    bar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    bar->setIconSize({28, 28});

    auto *modes = new QActionGroup(this);
    auto addTool = [&](const char *name, const char *caption,
                       std::optional<ShapeKind> kind, QKeySequence key) {
        auto *action = new QAction(toolIcon(kind), caption, this);
        action->setObjectName(name);
        action->setCheckable(true);
        action->setShortcut(key);
        action->setToolTip(QString("%1 (%2)").arg(caption, key.toString(QKeySequence::NativeText)));
        modes->addAction(action);
        shapesMenu->addAction(action);
        bar->addAction(action);
        connect(action, &QAction::triggered, this, [this, kind] {
            m_canvas->setTool(kind);
            m_canvas->setFocus();
        });
        return action;
    };
    m_selectTool = addTool("toolSelect", "Выбор", std::nullopt, Qt::Key_V);
    shapesMenu->addSeparator();
    bar->addSeparator();
    for (std::size_t i = 0; i < tools.size(); ++i) {
        const auto &tool = tools[i];
        m_shapeTools[i] = addTool(tool.objectName, tool.caption, tool.kind,
                                  QKeySequence(QString::number(i + 1)));
    }

    auto addEdit = [&](const char *name, const char *caption, QList<QKeySequence> shortcuts, auto slot) {
        auto *action = editMenu->addAction(caption);
        action->setObjectName(name);
        action->setMenuRole(QAction::NoRole);
        action->setShortcuts(shortcuts);
        connect(action, &QAction::triggered, this, slot);
        return action;
    };
    m_selectAll = addEdit("selectAll", "Выделить всё", {QKeySequence::SelectAll},
                          [this] { m_canvas->selectAll(); });
    editMenu->addSeparator();
    m_color = addEdit("chooseColor", "Цвет выделенных фигур…", {QKeySequence("Ctrl+K")},
                      [this] { chooseColor(); });
    m_enlarge = addEdit("enlarge", "Увеличить", {Qt::Key_Plus, Qt::Key_Equal},
                        [this] { m_canvas->resizeSelection(1.15); });
    m_shrink = addEdit("shrink", "Уменьшить", {Qt::Key_Minus},
                       [this] { m_canvas->resizeSelection(1.0 / 1.15); });
    editMenu->addSeparator();
    m_delete = addEdit("deleteSelected", "Удалить выделенные", {Qt::Key_Delete, Qt::Key_Backspace},
                       [this] { m_canvas->deleteSelected(); });

    m_hint->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    statusBar()->addWidget(m_hint, 1);
    statusBar()->addPermanentWidget(m_count);
    connect(m_canvas, &Canvas::stateChanged, this, &MainWindow::updateControls);
    setMinimumSize(480, 300);
    resize(920, 600);
    updateControls();
    m_canvas->setFocus();
}

void MainWindow::updateControls()
{
    const auto kind = m_canvas->tool();
    m_selectTool->setChecked(!kind);
    for (std::size_t i = 0; i < tools.size(); ++i)
        m_shapeTools[i]->setChecked(kind == tools[i].kind);

    const int selected = m_canvas->selectedCount();
    for (auto *action : {m_color, m_enlarge, m_shrink, m_delete})
        action->setEnabled(selected > 0);
    m_selectAll->setEnabled(m_canvas->shapeCount() > 0);
    m_count->setText(QString("Фигур: %1   Выделено: %2").arg(m_canvas->shapeCount()).arg(selected));

    QString hint;
    if (kind) {
        hint = "Щелчок — поставить фигуру   ·   Enter — в центр   ·   Esc — выбор";
    } else if (selected) {
        hint = "Стрелки — сдвиг   ·   + / − — размер   ·   Delete — удалить";
    } else {
        hint = "1–6 — выбрать фигуру   ·   Щелчок или Tab — выделить";
    }
    m_hint->setToolTip(hint);
    // При сужении окна подсказка уступает место счётчику фигур.
    const int room = width() - m_count->sizeHint().width() - 55;
    m_hint->setText(m_hint->fontMetrics().elidedText(hint, Qt::ElideRight, room));
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    updateControls();
}

void MainWindow::chooseColor()
{
    const QColor chosen = QColorDialog::getColor(m_canvas->selectionColor(), this,
        "Цвет выделенных фигур", QColorDialog::DontUseNativeDialog);
    if (chosen.isValid())
        m_canvas->recolor(chosen);
}
