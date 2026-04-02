#include "mainwindow.h"
#include "editorscene.h"
#include "textitem.h"
#include "ribbon.h"
#include <QGraphicsView>
#include <QAction>
#include <QLineEdit>
#include <QSpinBox>
#include <QToolButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFontComboBox>
#include <QFrame>
#include <QStatusBar>
#include <QDoubleValidator>
#include <QIntValidator>
#include <QPushButton>
#include <QDoubleSpinBox>
#include <QToolBar>
#include <QCoreApplication>
#include <QDir>
#include <QMessageBox>

// ---------------------------------------------------------------------------
// Ribbon stylesheet
// ---------------------------------------------------------------------------
static const char *RIBBON_SS =
    // Overall ribbon bar
    "QWidget#RibbonBar { background: #1e1e2e; }"
    "QWidget#RibbonPage { background: #1e1e2e; }"

    // Tab widget chrome
    "QTabWidget#RibbonTabs::pane { border: none; background: #1e1e2e; }"
    "QTabWidget#RibbonTabs { background: #1e1e2e; }"
    "QTabBar::tab {"
    "  background: #181825; color: #6c7086;"
    "  padding: 5px 18px; border: none;"
    "  font-size: 12px; font-weight: 600;"
    "  border-bottom: 2px solid transparent;"
    "}"
    "QTabBar::tab:selected {"
    "  background: #1e1e2e; color: #cdd6f4;"
    "  border-bottom: 2px solid #89b4fa;"
    "}"
    "QTabBar::tab:hover:!selected { background: #1e1e2e; color: #a6adc8; }"

    // Group frames
    "QFrame#RibbonGroup {"
    "  background: transparent;"
    "  border-right: 1px solid #313244;"
    "}"
    "QLabel#RibbonGroupLabel {"
    "  color: #6c7086; font-size: 10px; padding: 0 2px 2px 2px;"
    "}"
    "QFrame#RibbonSep { color: #313244; }"

    // Buttons
    "QToolButton {"
    "  background: #313244; color: #cdd6f4;"
    "  border: 1px solid #45475a; border-radius: 5px;"
    "  padding: 5px 8px; font-size: 12px; min-width: 36px;"
    "}"
    "QToolButton:hover  { background: #45475a; }"
    "QToolButton:checked { background: #89b4fa; color: #1e1e2e; border-color: #89b4fa; font-weight: bold; }"
    "QToolButton:disabled { background: #181825; color: #45475a; border-color: #313244; }"

    // Lock button checked state (red)
    "QToolButton#LockBtn:checked { background: #f38ba8; color: #1e1e2e; border-color: #f38ba8; }"

    // Line edits
    "QLineEdit {"
    "  background: #313244; color: #cdd6f4;"
    "  border: 1px solid #45475a; border-radius: 5px;"
    "  padding: 4px 7px; font-size: 12px; min-width: 56px; max-width: 72px;"
    "}"
    "QLineEdit:focus { border: 1px solid #89b4fa; }"
    "QLineEdit:disabled { background: #181825; color: #45475a; }"

    // SpinBoxes
    "QSpinBox, QDoubleSpinBox {"
    "  background: #313244; color: #cdd6f4;"
    "  border: 1px solid #45475a; border-radius: 5px;"
    "  padding: 4px 4px; font-size: 12px; min-width: 52px; max-width: 68px;"
    "}"
    "QSpinBox:focus, QDoubleSpinBox:focus { border: 1px solid #89b4fa; }"
    "QSpinBox:disabled, QDoubleSpinBox:disabled { background: #181825; color: #45475a; }"
    "QSpinBox::up-button, QDoubleSpinBox::up-button,"
    "QSpinBox::down-button, QDoubleSpinBox::down-button {"
    "  background: #45475a; border: none; width: 14px;"
    "}"

    // FontComboBox
    "QFontComboBox {"
    "  background: #313244; color: #cdd6f4;"
    "  border: 1px solid #45475a; border-radius: 5px;"
    "  padding: 4px 6px; font-size: 12px; min-width: 120px; max-width: 150px;"
    "}"
    "QFontComboBox:disabled { background: #181825; color: #45475a; }"

    // Push buttons (Apply / Auto Fit)
    "QPushButton {"
    "  background: #45475a; color: #cdd6f4;"
    "  border: 1px solid #585b70; border-radius: 5px;"
    "  padding: 5px 10px; font-size: 12px;"
    "}"
    "QPushButton:hover  { background: #585b70; }"
    "QPushButton:pressed { background: #89b4fa; color: #1e1e2e; }"
    "QPushButton:disabled { background: #181825; color: #45475a; border-color: #313244; }"

    // Labels inside ribbon pages
    "QLabel { color: #a6adc8; font-size: 11px; }"
;

// ---------------------------------------------------------------------------
// Helper: small label above a control
// ---------------------------------------------------------------------------
static QWidget* labeledWidget(const QString &lbl, QWidget *ctrl)
{
    QWidget *w = new QWidget;
    QVBoxLayout *vl = new QVBoxLayout(w);
    vl->setContentsMargins(0, 0, 0, 0);
    vl->setSpacing(2);
    QLabel *l = new QLabel(lbl);
    l->setAlignment(Qt::AlignHCenter);
    vl->addWidget(l);
    vl->addWidget(ctrl);
    return w;
}

// ---------------------------------------------------------------------------
// MainWindow
// ---------------------------------------------------------------------------

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Text Image Editor");
    resize(1100, 720);
    buildUI();
}

RibbonGroup* MainWindow::makeGroup(QWidget *page, const QString &title)
{
    RibbonGroup *g = new RibbonGroup(title);
    // Insert before the trailing stretch in the page's HBoxLayout
    QHBoxLayout *hl = qobject_cast<QHBoxLayout*>(page->layout());
    hl->insertWidget(hl->count() - 1, g);
    return g;
}

void MainWindow::buildUI()
{
    // Scene + View
    m_scene = new EditorScene(this);
    m_view  = new QGraphicsView(m_scene, this);
    m_view->setRenderHint(QPainter::Antialiasing);
    m_view->setRenderHint(QPainter::TextAntialiasing);
    // RubberBandDrag for item selection; scrollbars always visible for panning
    m_view->setDragMode(QGraphicsView::RubberBandDrag);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    // Keep scene origin stable when the window is resized or zoom changes
    m_view->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    m_view->setResizeAnchor(QGraphicsView::AnchorViewCenter);
    // Align scene to top-left so the white canvas starts at the corner
    m_view->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_view->setFrameShape(QFrame::NoFrame);
    // Let drawBackground() in EditorScene paint everything;
    // transparent viewport prevents the widget background from obscuring it.
    m_view->viewport()->setAutoFillBackground(false);
    m_view->setBackgroundRole(QPalette::NoRole);

    // Ribbon replaces the old sidebar + toolbar
    m_ribbon = new RibbonBar(this);
    m_ribbon->setStyleSheet(RIBBON_SS);
    buildRibbon();

    // Main layout: ribbon on top, view below
    QWidget *central = new QWidget(this);
    QVBoxLayout *vl = new QVBoxLayout(central);
    vl->setContentsMargins(0, 0, 0, 0);
    vl->setSpacing(0);
    vl->addWidget(m_ribbon);
    vl->addWidget(m_view, 1);
    setCentralWidget(central);

    // Status bar
    m_statusLabel = new QLabel("Ready — double-click canvas to add text");
    statusBar()->addWidget(m_statusLabel);
    statusBar()->setStyleSheet(
        "QStatusBar { background: #181825; color: #6c7086; font-size: 11px; }"
    );

    // Wire scene signals
    connect(m_scene, &EditorScene::textItemSelected,   this, &MainWindow::onTextItemSelected);
    connect(m_scene, &EditorScene::textItemDeselected, this, &MainWindow::onTextItemDeselected);

    setRibbonEnabled(false);

    // Default item
    TextItem *item = m_scene->addTextItem(QPointF(80, 80));
    item->setText("Hello World!");
}

void MainWindow::buildRibbon()
{
    // -----------------------------------------------------------------------
    // Tab 0: Home  (add/delete + size)
    // -----------------------------------------------------------------------
    QWidget *homeTab = m_ribbon->addTab("Home");
    {
        // --- Actions group ---
        RibbonGroup *actGrp = makeGroup(homeTab, "Actions");

        QToolButton *addBtn = new QToolButton;
        addBtn->setText("Add Text");
        addBtn->setToolTip("Add new text item (Ctrl+T)");
        addBtn->setShortcut(QKeySequence("Ctrl+T"));
        connect(addBtn, &QToolButton::clicked, this, &MainWindow::onAddTextItem);
        actGrp->addWidget(addBtn);

        QToolButton *delBtn = new QToolButton;
        delBtn->setText("Delete");
        delBtn->setToolTip("Delete selected item (Del)");
        delBtn->setShortcut(QKeySequence::Delete);
        connect(delBtn, &QToolButton::clicked, this, &MainWindow::onDeleteSelected);
        actGrp->addWidget(delBtn);

        m_lockBtn = new QToolButton;
        m_lockBtn->setObjectName("LockBtn");
        m_lockBtn->setText("Lock");
        m_lockBtn->setCheckable(true);
        m_lockBtn->setToolTip("Prevent moving and resizing");
        connect(m_lockBtn, &QToolButton::toggled, this, &MainWindow::onLockToggled);
        actGrp->addWidget(m_lockBtn);
        m_ribbonControls << m_lockBtn;

        m_wordWrapBtn = new QToolButton;
        m_wordWrapBtn->setText("Wrap");
        m_wordWrapBtn->setCheckable(true);
        m_wordWrapBtn->setToolTip("Enable word wrap");
        connect(m_wordWrapBtn, &QToolButton::toggled, this, &MainWindow::onWordWrapToggled);
        actGrp->addWidget(m_wordWrapBtn);
        m_ribbonControls << m_wordWrapBtn;

        QToolButton *saveBtn = new QToolButton;
        saveBtn->setText("Save PNGs");
        saveBtn->setToolTip("Save each text item as a PNG in the executable folder");
        connect(saveBtn, &QToolButton::clicked, this, &MainWindow::onSaveItemImages);
        actGrp->addWidget(saveBtn);

        // --- Size group ---
        RibbonGroup *sizeGrp = makeGroup(homeTab, "Size");

        m_widthEdit = new QLineEdit;
        m_widthEdit->setPlaceholderText("W");
        m_widthEdit->setValidator(new QDoubleValidator(60, 4000, 1, m_widthEdit));
        connect(m_widthEdit, &QLineEdit::editingFinished, this, &MainWindow::onTextWidthChanged);
        sizeGrp->addWidget(labeledWidget("Width", m_widthEdit));
        m_ribbonControls << m_widthEdit;

        m_heightEdit = new QLineEdit;
        m_heightEdit->setPlaceholderText("H");
        m_heightEdit->setValidator(new QDoubleValidator(20, 4000, 1, m_heightEdit));
        connect(m_heightEdit, &QLineEdit::editingFinished, this, &MainWindow::onTextHeightChanged);
        sizeGrp->addWidget(labeledWidget("Height", m_heightEdit));
        m_ribbonControls << m_heightEdit;

        // --- Scale group ---
        RibbonGroup *scaleGrp = makeGroup(homeTab, "Scale");

        m_scaleEdit = new QLineEdit;
        m_scaleEdit->setPlaceholderText("1.0");
        m_scaleEdit->setValidator(new QDoubleValidator(0.01, 100.0, 3, m_scaleEdit));
        scaleGrp->addWidget(labeledWidget("H-Scale", m_scaleEdit));
        m_ribbonControls << m_scaleEdit;

        QPushButton *applyBtn = new QPushButton("Apply");
        applyBtn->setToolTip("Apply horizontal text scale");
        connect(applyBtn, &QPushButton::clicked, this, &MainWindow::onScaleWidthApplied);
        scaleGrp->addWidget(applyBtn);
        m_ribbonControls << applyBtn;

        // --- Position group ---
        RibbonGroup *posGrp = makeGroup(homeTab, "Position");

        m_posXEdit = new QLineEdit;
        m_posXEdit->setPlaceholderText("X");
        m_posXEdit->setValidator(new QDoubleValidator(-9999, 9999, 1, m_posXEdit));
        connect(m_posXEdit, &QLineEdit::editingFinished, this, &MainWindow::onPosXChanged);
        posGrp->addWidget(labeledWidget("X", m_posXEdit));
        m_ribbonControls << m_posXEdit;

        m_posYEdit = new QLineEdit;
        m_posYEdit->setPlaceholderText("Y");
        m_posYEdit->setValidator(new QDoubleValidator(-9999, 9999, 1, m_posYEdit));
        connect(m_posYEdit, &QLineEdit::editingFinished, this, &MainWindow::onPosYChanged);
        posGrp->addWidget(labeledWidget("Y", m_posYEdit));
        m_ribbonControls << m_posYEdit;
    }

    // -----------------------------------------------------------------------
    // Tab 1: Font
    // -----------------------------------------------------------------------
    QWidget *fontTab = m_ribbon->addTab("Font");
    {
        RibbonGroup *fontGrp = makeGroup(fontTab, "Typeface");

        m_fontCombo = new QFontComboBox;
        connect(m_fontCombo, &QFontComboBox::currentFontChanged,
                this, &MainWindow::onFontChanged);
        fontGrp->addWidget(labeledWidget("Family", m_fontCombo));
        m_ribbonControls << m_fontCombo;

        m_fontSizeBox = new QSpinBox;
        m_fontSizeBox->setRange(6, 144);
        m_fontSizeBox->setValue(14);
        connect(m_fontSizeBox,
                static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged),
                this, &MainWindow::onFontSizeChanged);
        fontGrp->addWidget(labeledWidget("Size", m_fontSizeBox));
        m_ribbonControls << m_fontSizeBox;

        RibbonGroup *fitGrp = makeGroup(fontTab, "Auto");

        m_autoFitBtn = new QPushButton("Auto Fit");
        m_autoFitBtn->setToolTip("Fit font size and scale to fill bounding rectangle");
        connect(m_autoFitBtn, &QPushButton::clicked, this, &MainWindow::onAutoFitFont);
        fitGrp->addWidget(m_autoFitBtn);
        m_ribbonControls << m_autoFitBtn;
    }

    // -----------------------------------------------------------------------
    // Tab 2: Align
    // -----------------------------------------------------------------------
    QWidget *alignTab = m_ribbon->addTab("Align");
    {
        // Horizontal
        RibbonGroup *hGrp = makeGroup(alignTab, "Horizontal");
        m_alignLeft   = new QToolButton; m_alignLeft->setText("Left");   m_alignLeft->setCheckable(true);
        m_alignCenter = new QToolButton; m_alignCenter->setText("Center"); m_alignCenter->setCheckable(true);
        m_alignRight  = new QToolButton; m_alignRight->setText("Right");  m_alignRight->setCheckable(true);
        m_alignLeft->setChecked(true);
        connect(m_alignLeft,   &QToolButton::clicked, this, &MainWindow::onAlignLeft);
        connect(m_alignCenter, &QToolButton::clicked, this, &MainWindow::onAlignCenter);
        connect(m_alignRight,  &QToolButton::clicked, this, &MainWindow::onAlignRight);
        hGrp->addWidget(m_alignLeft);
        hGrp->addWidget(m_alignCenter);
        hGrp->addWidget(m_alignRight);
        m_ribbonControls << m_alignLeft << m_alignCenter << m_alignRight;

        // Vertical
        RibbonGroup *vGrp = makeGroup(alignTab, "Vertical");
        m_alignTop     = new QToolButton; m_alignTop->setText("Top");    m_alignTop->setCheckable(true);
        m_alignVCenter = new QToolButton; m_alignVCenter->setText("Mid"); m_alignVCenter->setCheckable(true);
        m_alignBottom  = new QToolButton; m_alignBottom->setText("Bot");  m_alignBottom->setCheckable(true);
        m_alignTop->setChecked(true);
        connect(m_alignTop,     &QToolButton::clicked, this, &MainWindow::onAlignTop);
        connect(m_alignVCenter, &QToolButton::clicked, this, &MainWindow::onAlignVCenter);
        connect(m_alignBottom,  &QToolButton::clicked, this, &MainWindow::onAlignBottom);
        vGrp->addWidget(m_alignTop);
        vGrp->addWidget(m_alignVCenter);
        vGrp->addWidget(m_alignBottom);
        m_ribbonControls << m_alignTop << m_alignVCenter << m_alignBottom;
    }

    // -----------------------------------------------------------------------
    // Tab 3: Border
    // -----------------------------------------------------------------------
    QWidget *borderTab = m_ribbon->addTab("Border");
    {
        RibbonGroup *sidesGrp = makeGroup(borderTab, "Sides");

        QGridLayout *grid = new QGridLayout;
        grid->setSpacing(4);
        m_borderTop    = new QToolButton; m_borderTop->setText("Top");    m_borderTop->setCheckable(true);
        m_borderBottom = new QToolButton; m_borderBottom->setText("Bot"); m_borderBottom->setCheckable(true);
        m_borderLeft   = new QToolButton; m_borderLeft->setText("Left");  m_borderLeft->setCheckable(true);
        m_borderRight  = new QToolButton; m_borderRight->setText("Right"); m_borderRight->setCheckable(true);
        grid->addWidget(m_borderTop,    0, 0);
        grid->addWidget(m_borderBottom, 0, 1);
        grid->addWidget(m_borderLeft,   1, 0);
        grid->addWidget(m_borderRight,  1, 1);
        sidesGrp->addLayout(grid);
        connect(m_borderTop,    &QToolButton::clicked, this, &MainWindow::onBorderSideToggled);
        connect(m_borderBottom, &QToolButton::clicked, this, &MainWindow::onBorderSideToggled);
        connect(m_borderLeft,   &QToolButton::clicked, this, &MainWindow::onBorderSideToggled);
        connect(m_borderRight,  &QToolButton::clicked, this, &MainWindow::onBorderSideToggled);
        m_ribbonControls << m_borderTop << m_borderBottom << m_borderLeft << m_borderRight;

        RibbonGroup *widthGrp = makeGroup(borderTab, "Line Width");
        m_borderWidthSpin = new QDoubleSpinBox;
        m_borderWidthSpin->setRange(0.5, 50.0);
        m_borderWidthSpin->setSingleStep(0.5);
        m_borderWidthSpin->setValue(2.0);
        m_borderWidthSpin->setDecimals(1);
        connect(m_borderWidthSpin,
                static_cast<void(QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
                this, &MainWindow::onBorderWidthChanged);
        widthGrp->addWidget(labeledWidget("px", m_borderWidthSpin));
        m_ribbonControls << m_borderWidthSpin;
    }

    // -----------------------------------------------------------------------
    // Tab 4: Transform
    // -----------------------------------------------------------------------
    QWidget *xfTab = m_ribbon->addTab("Transform");
    {
        RibbonGroup *rotGrp = makeGroup(xfTab, "Rotation");
        m_rot0   = new QToolButton; m_rot0->setText("0°");   m_rot0->setCheckable(true); m_rot0->setChecked(true);
        m_rot90  = new QToolButton; m_rot90->setText("90°");  m_rot90->setCheckable(true);
        m_rot180 = new QToolButton; m_rot180->setText("180°"); m_rot180->setCheckable(true);
        m_rot270 = new QToolButton; m_rot270->setText("270°"); m_rot270->setCheckable(true);
        connect(m_rot0,   &QToolButton::clicked, [this]() { onRotationClicked(0);   });
        connect(m_rot90,  &QToolButton::clicked, [this]() { onRotationClicked(90);  });
        connect(m_rot180, &QToolButton::clicked, [this]() { onRotationClicked(180); });
        connect(m_rot270, &QToolButton::clicked, [this]() { onRotationClicked(270); });
        rotGrp->addWidget(m_rot0);
        rotGrp->addWidget(m_rot90);
        rotGrp->addWidget(m_rot180);
        rotGrp->addWidget(m_rot270);
        m_ribbonControls << m_rot0 << m_rot90 << m_rot180 << m_rot270;
    }

    // -----------------------------------------------------------------------
    // Tab 5: View  (scene size + zoom — always enabled)
    // -----------------------------------------------------------------------
    QWidget *viewTab = m_ribbon->addTab("View");
    {
        // Scene size group
        RibbonGroup *sceneGrp = makeGroup(viewTab, "Scene Size");

        m_sceneWidthEdit = new QLineEdit;
        m_sceneWidthEdit->setPlaceholderText("W");
        m_sceneWidthEdit->setValidator(new QIntValidator(100, 9999, m_sceneWidthEdit));
        m_sceneWidthEdit->setText("900");
        connect(m_sceneWidthEdit, &QLineEdit::editingFinished,
                this, &MainWindow::onSceneWidthChanged);
        sceneGrp->addWidget(labeledWidget("Width", m_sceneWidthEdit));

        m_sceneHeightEdit = new QLineEdit;
        m_sceneHeightEdit->setPlaceholderText("H");
        m_sceneHeightEdit->setValidator(new QIntValidator(100, 9999, m_sceneHeightEdit));
        m_sceneHeightEdit->setText("650");
        connect(m_sceneHeightEdit, &QLineEdit::editingFinished,
                this, &MainWindow::onSceneHeightChanged);
        sceneGrp->addWidget(labeledWidget("Height", m_sceneHeightEdit));

        // Zoom group
        RibbonGroup *zoomGrp = makeGroup(viewTab, "Zoom");

        QToolButton *zoomInBtn = new QToolButton;
        zoomInBtn->setText("+");
        zoomInBtn->setToolTip("Zoom in (Ctrl++)");
        zoomInBtn->setShortcut(QKeySequence("Ctrl+="));
        connect(zoomInBtn, &QToolButton::clicked, this, &MainWindow::onZoomIn);
        zoomGrp->addWidget(zoomInBtn);

        QToolButton *zoomOutBtn = new QToolButton;
        zoomOutBtn->setText("−");
        zoomOutBtn->setToolTip("Zoom out (Ctrl+-)");
        zoomOutBtn->setShortcut(QKeySequence("Ctrl+-"));
        connect(zoomOutBtn, &QToolButton::clicked, this, &MainWindow::onZoomOut);
        zoomGrp->addWidget(zoomOutBtn);

        m_zoomEdit = new QLineEdit;
        m_zoomEdit->setPlaceholderText("100");
        m_zoomEdit->setText("100");
        m_zoomEdit->setValidator(new QIntValidator(10, 1600, m_zoomEdit));
        m_zoomEdit->setToolTip("Zoom percentage (10–1600%)");
        connect(m_zoomEdit, &QLineEdit::editingFinished,
                this, &MainWindow::onZoomEditChanged);
        zoomGrp->addWidget(labeledWidget("%", m_zoomEdit));

        QToolButton *zoomResetBtn = new QToolButton;
        zoomResetBtn->setText("1:1");
        zoomResetBtn->setToolTip("Reset zoom to 100%");
        connect(zoomResetBtn, &QToolButton::clicked, this, &MainWindow::onZoomReset);
        zoomGrp->addWidget(zoomResetBtn);
    }
}

// ---------------------------------------------------------------------------
// Sync sidebar → ribbon controls from a selected item
// ---------------------------------------------------------------------------

void MainWindow::updateSidebarFromItem(TextItem *item)
{
    if (!item) return;
    m_updatingSidebar = true;

    // Home tab
    m_widthEdit->setText(QString::number(item->textWidth(), 'f', 1));
    m_heightEdit->setText(QString::number(item->itemHeight(), 'f', 1));
    m_posXEdit->setText(QString::number(item->pos().x(), 'f', 1));
    m_posYEdit->setText(QString::number(item->pos().y(), 'f', 1));
    m_scaleEdit->setText(QString::number(item->scaleX(), 'f', 3));
    m_lockBtn->setChecked(item->isLocked());
    m_wordWrapBtn->setChecked(item->wordWrap());

    // Font tab
    m_fontCombo->setCurrentFont(item->font());
    m_fontSizeBox->setValue(item->font().pointSize());

    // Align tab
    Qt::Alignment a = item->alignment();
    m_alignLeft->setChecked(!!(a & Qt::AlignLeft));
    m_alignCenter->setChecked(!!(a & Qt::AlignHCenter));
    m_alignRight->setChecked(!!(a & Qt::AlignRight));
    m_alignTop->setChecked(!!(a & Qt::AlignTop) || !(a & (Qt::AlignVCenter | Qt::AlignBottom)));
    m_alignVCenter->setChecked(!!(a & Qt::AlignVCenter));
    m_alignBottom->setChecked(!!(a & Qt::AlignBottom));

    // Border tab
    const int bs = item->borderSides();
    m_borderTop->setChecked(bs & TextItem::BorderTop);
    m_borderBottom->setChecked(bs & TextItem::BorderBottom);
    m_borderLeft->setChecked(bs & TextItem::BorderLeft);
    m_borderRight->setChecked(bs & TextItem::BorderRight);
    m_borderWidthSpin->setValue(item->borderWidth());

    // Transform tab
    int r = item->textRotation();
    m_rot0->setChecked(r == 0);
    m_rot90->setChecked(r == 90);
    m_rot180->setChecked(r == 180);
    m_rot270->setChecked(r == 270);

    m_updatingSidebar = false;
}

void MainWindow::setRibbonEnabled(bool enabled)
{
    for (QWidget *w : m_ribbonControls)
        w->setEnabled(enabled);
}

// ---------------------------------------------------------------------------
// Slots
// ---------------------------------------------------------------------------

void MainWindow::onAddTextItem()
{
    static int count = 0;
    QPointF pos(100 + (count % 5) * 30, 100 + (count % 5) * 30);
    count++;
    TextItem *item = m_scene->addTextItem(pos);
    item->setText("");
    m_scene->clearSelection();
    item->setSelected(true);
    m_selectedItem = item;
    updateSidebarFromItem(item);
    setRibbonEnabled(true);
}

void MainWindow::onDeleteSelected()
{
    m_scene->deleteSelectedItems();
    m_selectedItem = nullptr;
    setRibbonEnabled(false);
    m_statusLabel->setText("Item deleted");
}

void MainWindow::onTextItemSelected(TextItem *item)
{
    m_selectedItem = item;
    updateSidebarFromItem(item);
    setRibbonEnabled(true);
    m_statusLabel->setText(
        item->isEditing() ?
        "Editing — Escape to finish, Enter for new line" :
        "Selected — double-click to edit, drag corners to resize"
    );
}

void MainWindow::onTextItemDeselected()
{
    m_selectedItem = nullptr;
    setRibbonEnabled(false);
    m_statusLabel->setText("Ready — double-click canvas to add text");
}

void MainWindow::onSceneWidthChanged()
{
    bool ok;
    int w = m_sceneWidthEdit->text().toInt(&ok);
    if (ok) {
        int h = qRound(m_scene->sceneRect().height()) - 120; // subtract margins
        m_scene->setSceneSize(w, h);
    }
}

void MainWindow::onSceneHeightChanged()
{
    bool ok;
    int h = m_sceneHeightEdit->text().toInt(&ok);
    if (ok) {
        int w = qRound(m_scene->sceneRect().width()) - 120; // subtract margins
        m_scene->setSceneSize(w, h);
    }
}

void MainWindow::applyZoom(double factor)
{
    m_zoomFactor = qBound(0.1, factor, 16.0);
    m_view->setTransform(QTransform::fromScale(m_zoomFactor, m_zoomFactor));
    m_zoomEdit->setText(QString::number(qRound(m_zoomFactor * 100)));
}

void MainWindow::onZoomIn()
{
    applyZoom(m_zoomFactor * 1.25);
}

void MainWindow::onZoomOut()
{
    applyZoom(m_zoomFactor / 1.25);
}

void MainWindow::onZoomReset()
{
    applyZoom(1.0);
}

void MainWindow::onZoomEditChanged()
{
    bool ok;
    int pct = m_zoomEdit->text().toInt(&ok);
    if (ok && pct >= 10)
        applyZoom(pct / 100.0);
}

void MainWindow::onSaveItemImages()
{
    const QList<QGraphicsItem *> allItems = m_scene->items();
    QList<TextItem *> textItems;
    for (QGraphicsItem *gi : allItems) {
        TextItem *ti = dynamic_cast<TextItem *>(gi);
        if (ti) textItems.prepend(ti); // items() returns in reverse Z order
    }

    if (textItems.isEmpty()) {
        QMessageBox::information(this, "Save PNGs", "No text items to save.");
        return;
    }

    const QString dir = QCoreApplication::applicationDirPath();
    int saved = 0;
    int failed = 0;

    for (int i = 0; i < textItems.size(); ++i) {
        const QString filename = QString("%1/item_%2.png")
                                     .arg(dir)
                                     .arg(i + 1, 3, 10, QChar('0'));
        const QImage img = textItems[i]->image();
        if (img.save(filename, "PNG"))
            ++saved;
        else
            ++failed;
    }

    QString msg = QString("Saved %1 item(s) to:\n%2").arg(saved).arg(dir);
    if (failed > 0)
        msg += QString("\n%1 item(s) failed to save.").arg(failed);
    QMessageBox::information(this, "Save PNGs", msg);
}

void MainWindow::onWordWrapToggled(bool wrap)
{
    if (m_selectedItem && !m_updatingSidebar)
        m_selectedItem->setWordWrap(wrap);
}

void MainWindow::onTextWidthChanged()
{
    if (m_updatingSidebar || !m_selectedItem) return;
    bool ok;
    double w = m_widthEdit->text().toDouble(&ok);
    if (ok) {
        m_selectedItem->setTextWidth(w);
        m_widthEdit->setText(QString::number(m_selectedItem->textWidth(), 'f', 1));
    }
}

void MainWindow::onTextHeightChanged()
{
    if (m_updatingSidebar || !m_selectedItem) return;
    bool ok;
    double h = m_heightEdit->text().toDouble(&ok);
    if (ok) {
        m_selectedItem->setItemHeight(h);
        m_heightEdit->setText(QString::number(m_selectedItem->itemHeight(), 'f', 1));
    }
}

void MainWindow::onPosXChanged()
{
    if (m_updatingSidebar || !m_selectedItem) return;
    bool ok;
    double x = m_posXEdit->text().toDouble(&ok);
    if (ok) {
        m_selectedItem->setPos(x, m_selectedItem->pos().y());
        m_posXEdit->setText(QString::number(m_selectedItem->pos().x(), 'f', 1));
    }
}

void MainWindow::onPosYChanged()
{
    if (m_updatingSidebar || !m_selectedItem) return;
    bool ok;
    double y = m_posYEdit->text().toDouble(&ok);
    if (ok) {
        m_selectedItem->setPos(m_selectedItem->pos().x(), y);
        m_posYEdit->setText(QString::number(m_selectedItem->pos().y(), 'f', 1));
    }
}

void MainWindow::onScaleWidthApplied()
{
    if (!m_selectedItem) return;
    bool ok;
    double sx = m_scaleEdit->text().toDouble(&ok);
    if (!ok || sx <= 0.0) return;
    m_selectedItem->setScaleX(sx);
}

void MainWindow::onAlignLeft()
{
    m_alignLeft->setChecked(true);
    m_alignCenter->setChecked(false);
    m_alignRight->setChecked(false);
    if (m_selectedItem && !m_updatingSidebar)
        m_selectedItem->setAlignment(
            (m_selectedItem->alignment() & Qt::AlignVertical_Mask) | Qt::AlignLeft);
}

void MainWindow::onAlignCenter()
{
    m_alignLeft->setChecked(false);
    m_alignCenter->setChecked(true);
    m_alignRight->setChecked(false);
    if (m_selectedItem && !m_updatingSidebar)
        m_selectedItem->setAlignment(
            (m_selectedItem->alignment() & Qt::AlignVertical_Mask) | Qt::AlignHCenter);
}

void MainWindow::onAlignRight()
{
    m_alignLeft->setChecked(false);
    m_alignCenter->setChecked(false);
    m_alignRight->setChecked(true);
    if (m_selectedItem && !m_updatingSidebar)
        m_selectedItem->setAlignment(
            (m_selectedItem->alignment() & Qt::AlignVertical_Mask) | Qt::AlignRight);
}

void MainWindow::onAlignTop()
{
    m_alignTop->setChecked(true);
    m_alignVCenter->setChecked(false);
    m_alignBottom->setChecked(false);
    if (m_selectedItem && !m_updatingSidebar)
        m_selectedItem->setAlignment(
            (m_selectedItem->alignment() & Qt::AlignHorizontal_Mask) | Qt::AlignTop);
}

void MainWindow::onAlignVCenter()
{
    m_alignTop->setChecked(false);
    m_alignVCenter->setChecked(true);
    m_alignBottom->setChecked(false);
    if (m_selectedItem && !m_updatingSidebar)
        m_selectedItem->setAlignment(
            (m_selectedItem->alignment() & Qt::AlignHorizontal_Mask) | Qt::AlignVCenter);
}

void MainWindow::onAlignBottom()
{
    m_alignTop->setChecked(false);
    m_alignVCenter->setChecked(false);
    m_alignBottom->setChecked(true);
    if (m_selectedItem && !m_updatingSidebar)
        m_selectedItem->setAlignment(
            (m_selectedItem->alignment() & Qt::AlignHorizontal_Mask) | Qt::AlignBottom);
}

void MainWindow::onFontChanged()
{
    if (m_updatingSidebar || !m_selectedItem) return;
    QFont f = m_selectedItem->font();
    f.setFamily(m_fontCombo->currentFont().family());
    m_selectedItem->setFont(f);
}

void MainWindow::onFontSizeChanged(int size)
{
    if (m_updatingSidebar || !m_selectedItem) return;
    QFont f = m_selectedItem->font();
    f.setPointSize(size);
    m_selectedItem->setFont(f);
}

void MainWindow::onAutoFitFont()
{
    if (!m_selectedItem) return;
    m_selectedItem->autoFitFont();
    m_updatingSidebar = true;
    m_fontSizeBox->setValue(m_selectedItem->font().pointSize());
    m_scaleEdit->setText(QString::number(m_selectedItem->scaleX(), 'f', 3));
    m_updatingSidebar = false;
}

void MainWindow::onLockToggled(bool locked)
{
    if (m_selectedItem && !m_updatingSidebar)
        m_selectedItem->setLocked(locked);
}

void MainWindow::onBorderSideToggled()
{
    if (!m_selectedItem || m_updatingSidebar) return;
    int sides = 0;
    if (m_borderTop->isChecked())    sides |= TextItem::BorderTop;
    if (m_borderBottom->isChecked()) sides |= TextItem::BorderBottom;
    if (m_borderLeft->isChecked())   sides |= TextItem::BorderLeft;
    if (m_borderRight->isChecked())  sides |= TextItem::BorderRight;
    m_selectedItem->setBorderSides(sides);
}

void MainWindow::onBorderWidthChanged(double w)
{
    if (!m_selectedItem || m_updatingSidebar) return;
    m_selectedItem->setBorderWidth(w);
}

void MainWindow::onRotationClicked(int degrees)
{
    if (m_updatingSidebar) return;
    m_rot0->setChecked(degrees == 0);
    m_rot90->setChecked(degrees == 90);
    m_rot180->setChecked(degrees == 180);
    m_rot270->setChecked(degrees == 270);
    if (m_selectedItem)
        m_selectedItem->setTextRotation(degrees);
}
