#pragma once
#include <QGraphicsItem>
#include <QFont>
#include <QColor>
#include <QString>
#include <QKeyEvent>
#include <QImage>
#include <QVector>

#define MIN_WIDTH   20.0
#define MIN_HEIGHT  20.0
#define HANDLE_SIZE 10.0

class TextItem : public QGraphicsItem
{
public:
    enum HandlePosition {
        // Corner handles (resize width + height)
        TopLeft, TopRight, BottomLeft, BottomRight,
        // Edge handles (resize width or height only)
        TopMid, BottomMid, LeftMid, RightMid,
        HandleCount
    };

    explicit TextItem(QGraphicsItem *parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    void setText(const QString &text);
    QString text() const { return m_text; }

    void setTextWidth(qreal width);
    qreal textWidth() const { return m_textWidth; }

    void setItemHeight(qreal height);
    qreal itemHeight() const { return m_itemHeight; }

    void setAlignment(Qt::Alignment alignment);
    Qt::Alignment alignment() const { return m_alignment; }

    void setFont(const QFont &font);
    QFont font() const { return m_font; }

    // Horizontal scale factor applied via painter transform (1.0 = natural width).
    void setScaleX(qreal sx);
    qreal scaleX() const { return m_scaleX; }

    // Fit font size + stretch so text fills the bounding rectangle.
    void autoFitFont();

    // Lock: prevent moving and resizing.
    void setLocked(bool locked);
    bool isLocked() const { return m_locked; }

    // Text rotation: 0 / 90 / 180 / 270 degrees.
    void setTextRotation(int degrees);   // only 0, 90, 180, 270 accepted
    int  textRotation() const { return m_textRotation; }

    // Per-side border lines drawn on top of the bounding rectangle.
    enum BorderSide { BorderTop = 1, BorderRight = 2, BorderBottom = 4, BorderLeft = 8 };
    void setBorderSides(int sides);   // bitfield of BorderSide flags
    int  borderSides() const { return m_borderSides; }
    void setBorderWidth(qreal w);
    qreal borderWidth() const { return m_borderWidth; }

    // Word wrap
    void setWordWrap(bool wrap);
    bool wordWrap() const { return m_wordWrap; }
    // Returns the text as it is visually laid out, with line breaks inserted
    // at every wrap point. When word wrap is off this equals m_text.
    QString getWrappedText() const;
    // Render the item (text + border lines) to a QImage at native resolution.
    QImage image() const;

    void setEditing(bool editing);
    bool isEditing() const { return m_editing; }

    void handleKeyPress(QKeyEvent *event);
    void handleMousePress(const QPointF &pos);

    QRectF handleRect(HandlePosition pos) const;
    HandlePosition handleAtPos(const QPointF &pos) const;
/*
    // Minimum size
    static constexpr qreal MIN_WIDTH  = 60.0;
    static constexpr qreal MIN_HEIGHT = 20.0;
    static constexpr qreal HANDLE_SIZE = 10.0;
*/
protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;

private:
    QString  m_text;
    QFont    m_font;
    qreal    m_textWidth;
    qreal    m_itemHeight;
    Qt::Alignment m_alignment;
    qreal         m_scaleX;     // horizontal text scale (painter transform)
    bool          m_locked;
    int           m_textRotation; // 0, 90, 180, or 270
    bool          m_wordWrap;
    int           m_borderSides;  // bitfield of BorderSide
    qreal         m_borderWidth;

    // Editing state
    bool     m_editing;
    int      m_cursorPos;
    bool     m_cursorVisible;
    QTimer  *m_cursorTimer;

    // One entry per logical line (split on '\n').
    struct LineInfo {
        QString text;      // text of this line (no '\n')
        int     textStart; // char offset in m_text where this line begins
        qreal   y;         // top-y inside the item rect
    };
    QVector<LineInfo> buildLines() const;

    bool isTextOverflowing() const;
};
