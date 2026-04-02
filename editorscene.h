#pragma once
#include <QGraphicsScene>
#include <QPointF>

class TextItem;

class EditorScene : public QGraphicsScene
{
    Q_OBJECT
public:
    explicit EditorScene(QObject *parent = nullptr);

    TextItem* addTextItem(const QPointF &pos);
    void setSceneSize(int w, int h);
    QRectF canvasRect() const;  // the white canvas area in scene coordinates
    void deleteSelectedItems();

signals:
    void textItemSelected(TextItem *item);
    void textItemDeselected();

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void drawBackground(QPainter *painter, const QRectF &rect) override;

private:
    TextItem *m_editingItem   = nullptr;
    TextItem *m_resizingItem  = nullptr;
    int       m_resizeHandle  = -1;   // TextItem::HandlePosition
    QPointF   m_resizeStart;
    qreal     m_resizeOrigW;
    qreal     m_resizeOrigH;
    QPointF   m_resizeItemOriginPos;

    TextItem* textItemAt(const QPointF &pos);
    void      stopEditing();
};
