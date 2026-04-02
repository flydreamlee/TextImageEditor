#include "textitem.h"
#include "editorscene.h"
#include <QPainter>
#include <QImage>
#include <QTimer>
#include <QFontMetricsF>
#include <QStyleOptionGraphicsItem>
#include <QTextLayout>
#include <QTextOption>
#include <QtMath>

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------

TextItem::TextItem(QGraphicsItem *parent)
    : QGraphicsItem(parent)
    , m_text("")
    , m_textWidth(200.0)
    , m_itemHeight(40.0)
    , m_alignment(Qt::AlignLeft)
    , m_scaleX(1.0)
    , m_locked(false)
    , m_textRotation(0)
    , m_wordWrap(false)
    , m_borderSides(0)
    , m_borderWidth(2.0)
    , m_editing(false)
    , m_cursorPos(0)
    , m_cursorVisible(false)
{
    m_font.setFamily("Arial");
    m_font.setPointSize(14);

    // Initialise height to one line
    QFontMetricsF fm(m_font);
    m_itemHeight = qMax(MIN_HEIGHT, fm.height() + 8.0);

    setFlags(QGraphicsItem::ItemIsMovable |
             QGraphicsItem::ItemIsSelectable |
             QGraphicsItem::ItemSendsGeometryChanges);

    m_cursorTimer = new QTimer();
    QObject::connect(m_cursorTimer, &QTimer::timeout, [this]() {
        m_cursorVisible = !m_cursorVisible;
        update();
    });
}

// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------

QRectF TextItem::boundingRect() const
{
    const qreal extra = HANDLE_SIZE;
    return QRectF(-extra, -extra,
                  m_textWidth + extra * 2,
                  m_itemHeight + extra * 2);
}

QRectF TextItem::handleRect(HandlePosition pos) const
{
    const qreal hs = HANDLE_SIZE;
    const qreal w  = m_textWidth;
    const qreal h  = m_itemHeight;
    // Edge handles are slightly thinner to distinguish from corners
    const qreal es = hs * 0.75;
    switch (pos) {
    // Corners
    case TopLeft:     return QRectF(-hs/2,      -hs/2,      hs, hs);
    case TopRight:    return QRectF(w-hs/2,     -hs/2,      hs, hs);
    case BottomLeft:  return QRectF(-hs/2,      h-hs/2,     hs, hs);
    case BottomRight: return QRectF(w-hs/2,     h-hs/2,     hs, hs);
    // Edge midpoints
    case TopMid:      return QRectF(w/2-es/2,   -es/2,      es, es);
    case BottomMid:   return QRectF(w/2-es/2,   h-es/2,     es, es);
    case LeftMid:     return QRectF(-es/2,       h/2-es/2,  es, es);
    case RightMid:    return QRectF(w-es/2,      h/2-es/2,  es, es);
    default:          return QRectF();
    }
}

TextItem::HandlePosition TextItem::handleAtPos(const QPointF &pos) const
{
    if (m_locked) return HandleCount;
    for (int i = 0; i < HandleCount; ++i) {
        HandlePosition hp = static_cast<HandlePosition>(i);
        if (handleRect(hp).contains(pos))
            return hp;
    }
    return HandleCount;
}

// ---------------------------------------------------------------------------
// buildLines — split text on '\n', compute y offsets, no word-wrap
// ---------------------------------------------------------------------------

QVector<TextItem::LineInfo> TextItem::buildLines() const
{
    QFontMetricsF fm(m_font);
    const qreal lineH = fm.height();
    const qreal pad   = 4.0;

    const bool sideways = (m_textRotation == 90 || m_textRotation == 270);
    const qreal availH  = sideways ? m_textWidth : m_itemHeight;
    const qreal availW  = sideways ? m_itemHeight : m_textWidth;
    const qreal layoutW = availW / m_scaleX;

    const QStringList parts = m_text.split('\n');

    // When word wrap is off each paragraph = one visual line.
    // When word wrap is on we must run QTextLayout to find how many visual
    // lines each paragraph produces, so we can compute the correct startY.
    QVector<LineInfo> result;

    if (!m_wordWrap) {
        // --- No wrap: one LineInfo per paragraph (existing behaviour) ---
        const qreal totalTextH = parts.size() * lineH;
        qreal startY = pad;
        if (m_alignment & Qt::AlignVCenter)
            startY = (availH - totalTextH) / 2.0;
        else if (m_alignment & Qt::AlignBottom)
            startY = availH - totalTextH - pad;

        int offset = 0;
        qreal y = startY;
        for (const QString &part : parts) {
            LineInfo li;
            li.text      = part;
            li.textStart = offset;
            li.y         = y;
            result.append(li);
            offset += part.length() + 1;
            y      += lineH;
        }
    } else {
        // --- Word wrap: run layout per paragraph to count visual lines ---
        // First pass: count total visual lines for vertical alignment.
        int totalVisualLines = 0;
        for (const QString &part : parts) {
            if (part.isEmpty()) { ++totalVisualLines; continue; }
            QTextLayout lay;
            lay.setFont(m_font);
            lay.setText(part);
            QTextOption opt;
            opt.setAlignment(m_alignment & Qt::AlignHorizontal_Mask);
            opt.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
            lay.setTextOption(opt);
            lay.beginLayout();
            int cnt = 0;
            while (true) {
                QTextLine tl = lay.createLine();
                if (!tl.isValid()) break;
                tl.setLineWidth(layoutW);
                ++cnt;
            }
            lay.endLayout();
            totalVisualLines += qMax(1, cnt);
        }

        const qreal totalTextH = totalVisualLines * lineH;
        qreal startY = pad;
        if (m_alignment & Qt::AlignVCenter)
            startY = (availH - totalTextH) / 2.0;
        else if (m_alignment & Qt::AlignBottom)
            startY = availH - totalTextH - pad;

        // Second pass: emit one LineInfo per *visual* line.
        int offset = 0;
        qreal y = startY;
        for (const QString &part : parts) {
            if (part.isEmpty()) {
                // Empty paragraph (bare newline) — one blank line
                LineInfo li;
                li.text      = "";
                li.textStart = offset;
                li.y         = y;
                result.append(li);
                y += lineH;
                offset += 1;
                continue;
            }
            QTextLayout lay;
            lay.setFont(m_font);
            lay.setText(part);
            QTextOption opt;
            opt.setAlignment(m_alignment & Qt::AlignHorizontal_Mask);
            opt.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
            lay.setTextOption(opt);
            lay.beginLayout();
            int firstLine = result.size();
            while (true) {
                QTextLine tl = lay.createLine();
                if (!tl.isValid()) break;
                tl.setLineWidth(layoutW);
                tl.setPosition(QPointF(0, y));
                // Extract the substring for this visual line
                int start = tl.textStart();
                int len   = tl.textLength();
                LineInfo li;
                li.text      = part.mid(start, len);
                li.textStart = offset + start;
                li.y         = y;
                result.append(li);
                y += lineH;
            }
            lay.endLayout();
            if (result.size() == firstLine) {
                // Layout produced nothing — add one blank line
                LineInfo li; li.text = ""; li.textStart = offset; li.y = y;
                result.append(li); y += lineH;
            }
            offset += part.length() + 1;
        }
    }
    return result;
}

// ---------------------------------------------------------------------------
// Overflow: any line wider than m_textWidth, or total height > m_itemHeight
// ---------------------------------------------------------------------------

bool TextItem::isTextOverflowing() const
{
    QFontMetricsF fm(m_font);
    const QVector<LineInfo> lines = buildLines();

    const bool sideways = (m_textRotation == 90 || m_textRotation == 270);
    const qreal checkH  = sideways ? m_textWidth  : m_itemHeight;
    const qreal checkW  = sideways ? m_itemHeight : m_textWidth;

    // Height overflow
    if (!lines.isEmpty()) {
        const LineInfo &last = lines.last();
        if (last.y + fm.height() > checkH)
            return true;
    }

    // Width overflow only applies when word wrap is off.
    // When wrap is on, lines are already broken to fit the width.
    if (!m_wordWrap) {
        for (const LineInfo &li : lines) {
            if (fm.width(li.text) * m_scaleX > checkW)
                return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------------------
// Paint
// ---------------------------------------------------------------------------

void TextItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *)
{
    Q_UNUSED(option)
    painter->save();

    const bool overflow = isTextOverflowing();
    const bool selected = isSelected();

    // Check if item bounding rect is fully inside the canvas area
    bool outOfBounds = false;
    EditorScene *es = qobject_cast<EditorScene *>(scene());
    if (es) {
        const QRectF canvas    = es->canvasRect();
        const QRectF itemScene = mapToScene(QRectF(0, 0, m_textWidth, m_itemHeight))
                                     .boundingRect();
        outOfBounds = !canvas.contains(itemScene);
    }

    // --- Background & border ---
    painter->setBrush(outOfBounds ? QColor(220, 50, 50, 80) : QColor(255, 255, 255, 220));
    QPen borderPen;
    if (m_editing)
        borderPen = QPen(QColor(30, 120, 255), 2, Qt::SolidLine);
    else if (selected)
        borderPen = QPen(QColor(80, 80, 200), 1.5, Qt::DashLine);
    else
        borderPen = QPen(QColor(160, 160, 160), 1, Qt::SolidLine);
    painter->setPen(borderPen);
    painter->drawRect(QRectF(0, 0, m_textWidth, m_itemHeight));

    // --- Placeholder ---
    if (m_text.isEmpty() && !m_editing) {
        QFont pf = m_font;
        pf.setItalic(true);
        painter->setFont(pf);
        painter->setPen(QColor(180, 180, 180));
        painter->drawText(QRectF(4, 4, m_textWidth - 8, m_itemHeight - 8),
                          Qt::AlignLeft | Qt::AlignTop,
                          "Double-click to edit");
        if (selected) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(QColor(80, 80, 200));
            for (int i = 0; i < HandleCount; ++i)
                painter->drawRect(handleRect(static_cast<HandlePosition>(i)));
        }
        painter->restore();
        return;
    }

    // --- Draw each logical line with painter X-scale + rotation transform ---
    //
    // For 0°/180° the layout width is m_textWidth (screen X maps to text X).
    // For 90°/270° the text is rotated so it flows along the item's height:
    //   the layout width becomes m_itemHeight, and the painter is set up so
    //   the text fills [0, m_itemHeight] horizontally before the rotation
    //   maps that axis onto the screen's Y axis.
    //
    // In all cases we clip to the unrotated bounding rect first so nothing
    // bleeds outside the box.

    const bool sideways = (m_textRotation == 90 || m_textRotation == 270);

    // Layout is in "natural" (pre-scaleX) space.
    // For sideways rotation the available width for text is m_itemHeight.
    const qreal layoutW = sideways ? m_itemHeight / m_scaleX
                                   : m_textWidth  / m_scaleX;

    const QColor textColor = overflow ? QColor(220, 30, 30) : QColor(20, 20, 20);
    const QVector<LineInfo> lines = buildLines();
    QFontMetricsF fm(m_font);

    // Clip to bounding rect in screen space (before any transform)
    painter->setClipRect(QRectF(0, 0, m_textWidth, m_itemHeight));
    painter->save();

    // Build the combined transform: rotate around box centre, then scaleX.
    //
    // For 0°  : origin stays at (0,0); scale X.
    // For 180°: rotate 180 around centre → origin at (w, h); scale X.
    // For 90° : after rotating 90° CW around centre the old top-left maps to
    //           (w, 0). We then translate so text starts at (0,0) in the
    //           rotated frame and has layoutW = h available.
    // For 270°: symmetric to 90°.
    //
    // Sequence: translate-to-pivot → rotate → translate-back-to-new-origin
    switch (m_textRotation) {
    case 90:
        // After 90° CW rotation the X axis points downward and the Y axis
        // points left.  We position the origin so text drawn at (0,0..layoutW)
        // fills the full height of the box.
        painter->translate(m_textWidth, 0);
        painter->rotate(90);
        break;
    case 180:
        painter->translate(m_textWidth, m_itemHeight);
        painter->rotate(180);
        break;
    case 270:
        painter->translate(0, m_itemHeight);
        painter->rotate(270);
        break;
    default:
        break;
    }
    painter->scale(m_scaleX, 1.0);

    // When word wrap is on, buildLines() already pre-split paragraphs into
    // visual lines. Each LineInfo holds exactly one visual line's text and y.
    // We still create a single-line QTextLayout per entry so alignment and
    // cursor drawing remain correct.
    for (const LineInfo &li : lines) {
        QTextLayout layout;
        layout.setFont(m_font);
        layout.setText(li.text.isEmpty() ? QString(" ") : li.text);

        QTextOption opt;
        opt.setAlignment(m_alignment & Qt::AlignHorizontal_Mask);
        opt.setWrapMode(QTextOption::NoWrap);   // already split by buildLines
        layout.setTextOption(opt);

        layout.beginLayout();
        QTextLine tl = layout.createLine();
        if (tl.isValid()) {
            tl.setLineWidth(layoutW);
            tl.setPosition(QPointF(0, li.y));
        }
        layout.endLayout();

        painter->setPen(textColor);
        if (!li.text.isEmpty()) {
            QVector<QTextLayout::FormatRange> noSel;
            layout.draw(painter, QPointF(0, 0), noSel);
        }

        // Cursor on this line?
        if (m_editing && m_cursorVisible) {
            const int lineEnd = li.textStart + li.text.length();
            if (m_cursorPos >= li.textStart && m_cursorPos <= lineEnd) {
                const int posInLine = m_cursorPos - li.textStart;
                if (li.text.isEmpty()) {
                    qreal cx;
                    if (m_alignment & Qt::AlignRight)
                        cx = layoutW - 2;
                    else if (m_alignment & Qt::AlignHCenter)
                        cx = layoutW / 2.0;
                    else
                        cx = 2;
                    painter->setPen(QPen(QColor(30, 120, 255), 2));
                    painter->drawLine(QPointF(cx, li.y),
                                      QPointF(cx, li.y + fm.height()));
                } else {
                    layout.drawCursor(painter, QPointF(0, 0), posInLine, 2);
                }
            }
        }
    }

    painter->restore();   // undo scale(m_scaleX, 1.0)
    painter->setClipping(false);

    // --- Per-side border lines (drawn on top of content) ---
    if (m_borderSides != 0) {
        QPen bp(QColor(20, 20, 20), m_borderWidth, Qt::SolidLine);
        bp.setCapStyle(Qt::FlatCap);
        painter->setPen(bp);
        const qreal w = m_textWidth;
        const qreal h = m_itemHeight;
        const qreal half = m_borderWidth / 2.0;
        if (m_borderSides & BorderTop)
            painter->drawLine(QPointF(0, half), QPointF(w, half));
        if (m_borderSides & BorderBottom)
            painter->drawLine(QPointF(0, h - half), QPointF(w, h - half));
        if (m_borderSides & BorderLeft)
            painter->drawLine(QPointF(half, 0), QPointF(half, h));
        if (m_borderSides & BorderRight)
            painter->drawLine(QPointF(w - half, 0), QPointF(w - half, h));
    }

    // --- Resize handles (hidden when locked) ---
    if ((selected || m_editing) && !m_locked) {
        painter->setPen(Qt::NoPen);
        const QColor cornerColor = m_editing ? QColor(30, 120, 255) : QColor(80, 80, 200);
        const QColor edgeColor   = m_editing ? QColor(80, 160, 255) : QColor(130, 140, 220);
        // Corner handles
        painter->setBrush(cornerColor);
        for (int i = TopLeft; i <= BottomRight; ++i)
            painter->drawRect(handleRect(static_cast<HandlePosition>(i)));
        // Edge handles
        painter->setBrush(edgeColor);
        for (int i = TopMid; i <= RightMid; ++i)
            painter->drawRect(handleRect(static_cast<HandlePosition>(i)));
    }

    // --- Lock indicator ---
    if (m_locked && selected) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(255, 160, 0, 220));
        QRectF badge(m_textWidth - 16, 2, 14, 14);
        painter->drawRoundedRect(badge, 2, 2);
        QFont bf;
        bf.setPixelSize(10);
        bf.setBold(true);
        painter->setFont(bf);
        painter->setPen(Qt::white);
        painter->drawText(badge, Qt::AlignCenter, "L");
    }

    // --- Overflow badge ---
    if (overflow) {
        painter->setClipping(false);
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(220, 30, 30, 200));
        QRectF badge(m_textWidth - 16, m_itemHeight - 16, 14, 14);
        painter->drawRoundedRect(badge, 2, 2);
        QFont bf;
        bf.setPixelSize(10);
        bf.setBold(true);
        painter->setFont(bf);
        painter->setPen(Qt::white);
        painter->drawText(badge, Qt::AlignCenter, "!");
    }

    painter->restore();
}

// ---------------------------------------------------------------------------
// Setters
// ---------------------------------------------------------------------------

void TextItem::setText(const QString &text)
{
    prepareGeometryChange();
    m_text = text;
    m_cursorPos = qMin(m_cursorPos, text.length());
    update();
}

void TextItem::setTextWidth(qreal width)
{
    prepareGeometryChange();
    m_textWidth = qMax(MIN_WIDTH, width);
    update();
}

void TextItem::setItemHeight(qreal height)
{
    prepareGeometryChange();
    m_itemHeight = qMax(MIN_HEIGHT, height);
    update();
}

void TextItem::setAlignment(Qt::Alignment alignment)
{
    m_alignment = alignment;
    update();
}

void TextItem::setFont(const QFont &font)
{
    prepareGeometryChange();
    m_font = font;
    update();
}

void TextItem::setScaleX(qreal sx)
{
    m_scaleX = qMax(0.01, sx);
    update();
}

void TextItem::setLocked(bool locked)
{
    m_locked = locked;
    setFlag(QGraphicsItem::ItemIsMovable, !locked && !m_editing);
    update();
}

void TextItem::setBorderSides(int sides)
{
    m_borderSides = sides;
    update();
}

void TextItem::setBorderWidth(qreal w)
{
    m_borderWidth = qMax(0.5, w);
    update();
}

void TextItem::setWordWrap(bool wrap)
{
    m_wordWrap = wrap;
    update();
}

QString TextItem::getWrappedText() const
{
    const QVector<LineInfo> lines = buildLines();
    QStringList result;
    result.reserve(lines.size());
    for (const LineInfo &li : lines)
        result.append(li.text);
    return result.join('\n');
}

QImage TextItem::image() const
{
    // The image is sized to the bounding rectangle of the item.
    // For 90/270° rotations the rendered content is rotated inside the box,
    // so we still use m_textWidth × m_itemHeight as the image dimensions.
    const int imgW = qMax(1, qRound(m_textWidth));
    const int imgH = qMax(1, qRound(m_itemHeight));

    QImage img(imgW, imgH, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter painter(&img);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);

    // -----------------------------------------------------------------------
    // White background (same as paint())
    // -----------------------------------------------------------------------
    painter.setBrush(Qt::white);
    painter.setPen(Qt::NoPen);
    painter.drawRect(QRectF(0, 0, m_textWidth, m_itemHeight));

    // -----------------------------------------------------------------------
    // Text content  — mirrors the drawing block in paint() exactly,
    // minus handles / badges / out-of-bounds overlay / cursor
    // -----------------------------------------------------------------------
    const bool sideways = (m_textRotation == 90 || m_textRotation == 270);
    const qreal layoutW = sideways ? m_itemHeight / m_scaleX
                                   : m_textWidth  / m_scaleX;

    const QColor textColor = isTextOverflowing() ? QColor(220, 30, 30)
                                                  : QColor(20, 20, 20);
    const QVector<LineInfo> lines = buildLines();

    painter.setClipRect(QRectF(0, 0, m_textWidth, m_itemHeight));
    painter.save();

    switch (m_textRotation) {
    case 90:
        painter.translate(m_textWidth, 0);
        painter.rotate(90);
        break;
    case 180:
        painter.translate(m_textWidth, m_itemHeight);
        painter.rotate(180);
        break;
    case 270:
        painter.translate(0, m_itemHeight);
        painter.rotate(270);
        break;
    default:
        break;
    }
    painter.scale(m_scaleX, 1.0);

    for (const LineInfo &li : lines) {
        QTextLayout layout;
        layout.setFont(m_font);
        layout.setText(li.text.isEmpty() ? QString(" ") : li.text);

        QTextOption opt;
        opt.setAlignment(m_alignment & Qt::AlignHorizontal_Mask);
        opt.setWrapMode(QTextOption::NoWrap);
        layout.setTextOption(opt);

        layout.beginLayout();
        QTextLine tl = layout.createLine();
        if (tl.isValid()) {
            tl.setLineWidth(layoutW);
            tl.setPosition(QPointF(0, li.y));
        }
        layout.endLayout();

        painter.setPen(textColor);
        if (!li.text.isEmpty()) {
            QVector<QTextLayout::FormatRange> noSel;
            layout.draw(&painter, QPointF(0, 0), noSel);
        }
    }

    painter.restore();
    painter.setClipping(false);

    // -----------------------------------------------------------------------
    // Per-side border lines (same logic as paint())
    // -----------------------------------------------------------------------
    if (m_borderSides != 0) {
        QPen bp(QColor(20, 20, 20), m_borderWidth, Qt::SolidLine);
        bp.setCapStyle(Qt::FlatCap);
        painter.setPen(bp);
        const qreal w    = m_textWidth;
        const qreal h    = m_itemHeight;
        const qreal half = m_borderWidth / 2.0;
        if (m_borderSides & BorderTop)
            painter.drawLine(QPointF(0, half), QPointF(w, half));
        if (m_borderSides & BorderBottom)
            painter.drawLine(QPointF(0, h - half), QPointF(w, h - half));
        if (m_borderSides & BorderLeft)
            painter.drawLine(QPointF(half, 0), QPointF(half, h));
        if (m_borderSides & BorderRight)
            painter.drawLine(QPointF(w - half, 0), QPointF(w - half, h));
    }

    painter.end();
    return img;
}

void TextItem::setTextRotation(int degrees)
{
    int angle = degrees % 360;
    if (angle < 0) angle += 360;
    angle = (angle / 90) * 90;
    m_textRotation = angle;
    // No item-level rotation — the transform is applied inside paint() only.
    update();
}

void TextItem::setEditing(bool editing)
{
    m_editing = editing;
    if (editing) {
        m_cursorPos     = m_text.length();
        m_cursorVisible = true;
        m_cursorTimer->start(500);
        setFlag(QGraphicsItem::ItemIsMovable, false);
    } else {
        m_cursorTimer->stop();
        m_cursorVisible = false;
        setFlag(QGraphicsItem::ItemIsMovable, !m_locked);
    }
    update();
}

// ---------------------------------------------------------------------------
// Key input
// ---------------------------------------------------------------------------

void TextItem::handleKeyPress(QKeyEvent *event)
{
    if (!m_editing) return;

    switch (event->key()) {
    case Qt::Key_Backspace:
        if (m_cursorPos > 0) {
            m_text.remove(m_cursorPos - 1, 1);
            m_cursorPos--;
        }
        break;
    case Qt::Key_Delete:
        if (m_cursorPos < m_text.length())
            m_text.remove(m_cursorPos, 1);
        break;
    case Qt::Key_Left:
        if (m_cursorPos > 0) m_cursorPos--;
        break;
    case Qt::Key_Right:
        if (m_cursorPos < m_text.length()) m_cursorPos++;
        break;
    case Qt::Key_Up: {
        const QVector<LineInfo> lines = buildLines();
        for (int i = 1; i < lines.size(); ++i) {
            if (m_cursorPos >= lines[i].textStart &&
                m_cursorPos <= lines[i].textStart + lines[i].text.length()) {
                int col = m_cursorPos - lines[i].textStart;
                m_cursorPos = lines[i-1].textStart +
                              qMin(col, lines[i-1].text.length());
                break;
            }
        }
        break;
    }
    case Qt::Key_Down: {
        const QVector<LineInfo> lines = buildLines();
        for (int i = 0; i < lines.size() - 1; ++i) {
            if (m_cursorPos >= lines[i].textStart &&
                m_cursorPos <= lines[i].textStart + lines[i].text.length()) {
                int col = m_cursorPos - lines[i].textStart;
                m_cursorPos = lines[i+1].textStart +
                              qMin(col, lines[i+1].text.length());
                break;
            }
        }
        break;
    }
    case Qt::Key_Home: {
        for (const LineInfo &li : buildLines()) {
            if (m_cursorPos >= li.textStart &&
                m_cursorPos <= li.textStart + li.text.length()) {
                m_cursorPos = li.textStart;
                break;
            }
        }
        break;
    }
    case Qt::Key_End: {
        for (const LineInfo &li : buildLines()) {
            if (m_cursorPos >= li.textStart &&
                m_cursorPos <= li.textStart + li.text.length()) {
                m_cursorPos = li.textStart + li.text.length();
                break;
            }
        }
        break;
    }
    case Qt::Key_Return:
    case Qt::Key_Enter:
        m_text.insert(m_cursorPos, '\n');
        m_cursorPos++;
        break;
    case Qt::Key_Escape:
        setEditing(false);
        return;
    default:
        if (!event->text().isEmpty() && event->text()[0].isPrint()) {
            m_text.insert(m_cursorPos, event->text());
            m_cursorPos += event->text().length();
        }
        break;
    }

    m_cursorVisible = true;
    m_cursorTimer->start(500);
    update();
}

// ---------------------------------------------------------------------------
// Mouse click → cursor placement
// ---------------------------------------------------------------------------

void TextItem::handleMousePress(const QPointF &pos)
{
    if (!m_editing) return;

    const QVector<LineInfo> lines = buildLines();
    QFontMetricsF fm(m_font);
    const qreal lineH = fm.height();

    // Find which line was clicked
    int targetLine = lines.size() - 1;
    for (int i = 0; i < lines.size(); ++i) {
        if (pos.y() < lines[i].y + lineH) {
            targetLine = i;
            break;
        }
    }

    if (targetLine < 0 || targetLine >= lines.size()) {
        m_cursorPos = m_text.length();
        update();
        return;
    }

    const LineInfo &li = lines[targetLine];

    const qreal naturalW = m_textWidth / m_scaleX;
    QTextLayout layout;
    layout.setFont(m_font);
    layout.setText(li.text.isEmpty() ? QString(" ") : li.text);
    QTextOption opt;
    opt.setAlignment(m_alignment & Qt::AlignHorizontal_Mask);
    opt.setWrapMode(QTextOption::NoWrap);
    layout.setTextOption(opt);
    layout.beginLayout();
    QTextLine tl = layout.createLine();
    if (tl.isValid()) {
        tl.setLineWidth(naturalW);
        tl.setPosition(QPointF(0, li.y));
    }
    layout.endLayout();

    // pos is in item (screen) space; layout is in unscaled space
    int posInLine = 0;
    if (tl.isValid())
        posInLine = tl.xToCursor(pos.x() / m_scaleX);
    posInLine   = qBound(0, posInLine, li.text.length());
    m_cursorPos = li.textStart + posInLine;
    m_cursorVisible = true;
    update();
}

// ---------------------------------------------------------------------------

QVariant TextItem::itemChange(GraphicsItemChange change, const QVariant &value)
{
    return QGraphicsItem::itemChange(change, value);
}

// ---------------------------------------------------------------------------
// autoFitFont — fit font size + painter scaleX to fill the bounding rectangle
// ---------------------------------------------------------------------------
// QFont::stretch is unreliable on many platforms (ignored by FreeType/Linux).
// Instead we use a painter transform: scale(m_scaleX, 1.0) applied at draw time.
//
// Strategy:
//  1. Binary-search the largest point size where lineCount * fm.height() <= availH.
//     Height is the primary constraint; font size is never reduced for width.
//  2. Compute m_scaleX = availW / widestNaturalLineWidth.
//     The painter transform then stretches glyphs horizontally to fill exactly.

void TextItem::autoFitFont()
{
    if (m_text.isEmpty()) return;

    const QStringList lines = m_text.split('\n');
    const int lineCount     = lines.size();
    const qreal pad         = 4.0;
    const bool  sideways    = (m_textRotation == 90 || m_textRotation == 270);
    const qreal availH      = (sideways ? m_textWidth  : m_itemHeight) - pad * 2;
    const qreal availW      =  sideways ? m_itemHeight : m_textWidth;

    if (availH <= 0 || availW <= 0 || lineCount <= 0) return;

    QFont f = m_font;
    f.setStretch(100);   // reset any previous QFont stretch to neutral

    // --- Step 1: binary-search largest point size fitting height ---
    int lo = 1, hi = 1000, bestSize = 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        f.setPointSize(mid);
        QFontMetricsF fm(f);
        if (fm.height() * lineCount <= availH) {
            bestSize = mid;
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    f.setPointSize(bestSize);

    // --- Step 2: compute scaleX so widest line fills availW exactly ---
    QFontMetricsF fm(f);
    qreal maxLineW = 0;
    for (const QString &line : lines) {
        qreal w = fm.width(line);
        if (w > maxLineW) maxLineW = w;
    }

    prepareGeometryChange();
    m_font   = f;
    // Subtract a small epsilon so that fm.width(widest) * m_scaleX < m_textWidth
    // strictly, preventing floating-point rounding from triggering overflow.
    m_scaleX = (maxLineW > 0) ? (availW / maxLineW) * (1.0 - 1e-6) : 1.0;
    update();
}
