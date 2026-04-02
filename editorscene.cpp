#include "editorscene.h"
#include <QPainter>
#include "textitem.h"
#include <QGraphicsSceneMouseEvent>
#include <QKeyEvent>

static const int CANVAS_W = 900;
static const int CANVAS_H = 650;
static const int MARGIN    = 60;  // grey surround visible at 100% zoom

EditorScene::EditorScene(QObject *parent)
    : QGraphicsScene(parent)
{
    // The sceneRect includes a margin so the view always has grey space to scroll.
    // The white canvas is drawn at (MARGIN, MARGIN) inside drawBackground.
    setSceneRect(-MARGIN, -MARGIN, CANVAS_W + MARGIN * 2, CANVAS_H + MARGIN * 2);
}

QRectF EditorScene::canvasRect() const
{
    const QRectF sr = sceneRect();
    return QRectF(0, 0, sr.width() - MARGIN * 2, sr.height() - MARGIN * 2);
}

void EditorScene::setSceneSize(int w, int h)
{
    int cw = qMax(100, w);
    int ch = qMax(100, h);
    setSceneRect(-MARGIN, -MARGIN, cw + MARGIN * 2, ch + MARGIN * 2);
}

void EditorScene::drawBackground(QPainter *painter, const QRectF &rect)
{
    // Grey surround — fill the full exposed viewport rect
    painter->fillRect(rect, QColor(160, 160, 165));

    // White canvas sits at (0, 0) inside the scene; size = sceneRect minus margins
    const QRectF sr = sceneRect();
    const QRectF canvas(0, 0,
                        sr.width()  - MARGIN * 2,
                        sr.height() - MARGIN * 2);

    // Soft drop shadow behind the canvas
    const QColor shadowColor(0, 0, 0, 55);
    painter->fillRect(canvas.translated(5, 5), shadowColor);
    painter->fillRect(canvas.translated(3, 3), shadowColor);

    // White canvas
    painter->fillRect(canvas, Qt::white);

    // Thin border so the edge is crisp
    painter->setPen(QPen(QColor(150, 150, 150), 1));
    painter->setBrush(Qt::NoBrush);
    painter->drawRect(canvas);
}

TextItem* EditorScene::addTextItem(const QPointF &pos)
{
    TextItem *item = new TextItem();
    item->setPos(pos);
    addItem(item);
    return item;
}

void EditorScene::deleteSelectedItems()
{
    for (QGraphicsItem *item : selectedItems()) {
        TextItem *ti = dynamic_cast<TextItem*>(item);
        if (ti) {
            if (ti == m_editingItem) {
                m_editingItem = nullptr;
            }
            removeItem(ti);
            delete ti;
        }
    }
}

TextItem* EditorScene::textItemAt(const QPointF &pos)
{
    for (QGraphicsItem *item : items(pos)) {
        TextItem *ti = dynamic_cast<TextItem*>(item);
        if (ti) return ti;
    }
    return nullptr;
}

void EditorScene::stopEditing()
{
    if (m_editingItem) {
        m_editingItem->setEditing(false);
        m_editingItem = nullptr;
        emit textItemDeselected();
    }
}

void EditorScene::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    QPointF scenePos = event->scenePos();

    if (event->button() == Qt::LeftButton) {
        // Check if we're clicking on a resize handle of an already-selected item
        for (QGraphicsItem *gi : selectedItems()) {
            TextItem *ti = dynamic_cast<TextItem*>(gi);
            if (!ti) continue;
            QPointF localPos = ti->mapFromScene(scenePos);
            int handle = ti->isLocked() ? TextItem::HandleCount : ti->handleAtPos(localPos);
            if (handle < TextItem::HandleCount) {
                m_resizingItem = ti;
                m_resizeHandle = handle;
                m_resizeStart  = scenePos;
                m_resizeOrigW  = ti->textWidth();
                m_resizeOrigH  = ti->itemHeight();
                m_resizeItemOriginPos = ti->pos();
                event->accept();
                return;
            }
        }

        // Check for item hit
        TextItem *hit = textItemAt(scenePos);

        if (hit) {
            // If editing a different item, stop
            if (m_editingItem && m_editingItem != hit) {
                stopEditing();
            }

            if (m_editingItem == hit) {
                // forward click to editing item for cursor placement
                QPointF localPos = hit->mapFromScene(scenePos);
                hit->handleMousePress(localPos);
                event->accept();
                return;
            }

            // Select item
            clearSelection();
            hit->setSelected(true);
            emit textItemSelected(hit);
        } else {
            // Click on empty space - stop editing
            if (m_editingItem) stopEditing();
            clearSelection();
            emit textItemDeselected();
        }
    }

    QGraphicsScene::mousePressEvent(event);
}

void EditorScene::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    if (m_resizingItem) {
        emit textItemSelected(m_resizingItem); // sync position/size after resize
        m_resizingItem = nullptr;
        m_resizeHandle = -1;
        event->accept();
        return;
    }
    QGraphicsScene::mouseReleaseEvent(event);
    // Sync position after a free drag
    for (QGraphicsItem *gi : selectedItems()) {
        TextItem *ti = dynamic_cast<TextItem *>(gi);
        if (ti) { emit textItemSelected(ti); break; }
    }
}

void EditorScene::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
    if (m_resizingItem && m_resizeHandle >= 0) {
        QPointF delta = event->scenePos() - m_resizeStart;

        qreal newWidth  = m_resizeOrigW;
        qreal newHeight = m_resizeOrigH;
        QPointF newPos  = m_resizeItemOriginPos;

        switch (m_resizeHandle) {
        // --- Corner handles: resize both width and height ---
        case TextItem::BottomRight:
            newWidth  = qMax(MIN_WIDTH,  m_resizeOrigW + delta.x());
            newHeight = qMax(MIN_HEIGHT, m_resizeOrigH + delta.y());
            break;
        case TextItem::BottomLeft:
            newWidth  = qMax(MIN_WIDTH,  m_resizeOrigW - delta.x());
            newHeight = qMax(MIN_HEIGHT, m_resizeOrigH + delta.y());
            newPos.setX(m_resizeItemOriginPos.x() + (m_resizeOrigW - newWidth));
            break;
        case TextItem::TopRight:
            newWidth  = qMax(MIN_WIDTH,  m_resizeOrigW + delta.x());
            newHeight = qMax(MIN_HEIGHT, m_resizeOrigH - delta.y());
            newPos.setY(m_resizeItemOriginPos.y() + (m_resizeOrigH - newHeight));
            break;
        case TextItem::TopLeft:
            newWidth  = qMax(MIN_WIDTH,  m_resizeOrigW - delta.x());
            newHeight = qMax(MIN_HEIGHT, m_resizeOrigH - delta.y());
            newPos.setX(m_resizeItemOriginPos.x() + (m_resizeOrigW - newWidth));
            newPos.setY(m_resizeItemOriginPos.y() + (m_resizeOrigH - newHeight));
            break;
        // --- Edge handles: resize one dimension only ---
        case TextItem::RightMid:
            newWidth  = qMax(MIN_WIDTH,  m_resizeOrigW + delta.x());
            break;
        case TextItem::LeftMid:
            newWidth  = qMax(MIN_WIDTH,  m_resizeOrigW - delta.x());
            newPos.setX(m_resizeItemOriginPos.x() + (m_resizeOrigW - newWidth));
            break;
        case TextItem::BottomMid:
            newHeight = qMax(MIN_HEIGHT, m_resizeOrigH + delta.y());
            break;
        case TextItem::TopMid:
            newHeight = qMax(MIN_HEIGHT, m_resizeOrigH - delta.y());
            newPos.setY(m_resizeItemOriginPos.y() + (m_resizeOrigH - newHeight));
            break;
        default: break;
        }

        m_resizingItem->setTextWidth(newWidth);
        m_resizingItem->setItemHeight(newHeight);
        m_resizingItem->setPos(newPos);
        // Real-time ribbon sync while resizing
        emit textItemSelected(m_resizingItem);
        event->accept();
        return;
    }

    // Real-time position sync while freely dragging selected items
    QGraphicsScene::mouseMoveEvent(event);
    for (QGraphicsItem *gi : selectedItems()) {
        TextItem *ti = dynamic_cast<TextItem *>(gi);
        if (ti && !ti->isLocked()) { emit textItemSelected(ti); break; }
    }
}

void EditorScene::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event)
{
    TextItem *hit = textItemAt(event->scenePos());
    if (hit) {
        if (m_editingItem && m_editingItem != hit) {
            stopEditing();
        }
        clearSelection();
        hit->setSelected(true);
        hit->setEditing(true);
        m_editingItem = hit;
        emit textItemSelected(hit);
        event->accept();
        return;
    }
    QGraphicsScene::mouseDoubleClickEvent(event);
}

void EditorScene::keyPressEvent(QKeyEvent *event)
{
    if (m_editingItem) {
        m_editingItem->handleKeyPress(event);
        emit textItemSelected(m_editingItem); // refresh sidebar
        event->accept();
        return;
    }

    if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace) {
        deleteSelectedItems();
        event->accept();
        return;
    }

    QGraphicsScene::keyPressEvent(event);
}
