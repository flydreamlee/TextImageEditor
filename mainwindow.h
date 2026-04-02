#pragma once
#include <QMainWindow>

class EditorScene;
class QGraphicsView;
class TextItem;
class QLineEdit;
class QSpinBox;
class QToolButton;
class QLabel;
class QFontComboBox;
class QPushButton;
class QDoubleSpinBox;
class RibbonBar;
class RibbonGroup;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onAddTextItem();
    void onDeleteSelected();
    void onTextItemSelected(TextItem *item);
    void onTextItemDeselected();
    void onTextWidthChanged();
    void onTextHeightChanged();
    void onPosXChanged();
    void onPosYChanged();
    void onScaleWidthApplied();
    void onAlignLeft();
    void onAlignCenter();
    void onAlignRight();
    void onAlignTop();
    void onAlignVCenter();
    void onAlignBottom();
    void onFontChanged();
    void onFontSizeChanged(int size);
    void onAutoFitFont();
    void onLockToggled(bool locked);
    void onBorderSideToggled();
    void onBorderWidthChanged(double w);
    void onRotationClicked(int degrees);
    void onWordWrapToggled(bool wrap);
    void onSaveItemImages();
    void onSceneWidthChanged();
    void onSceneHeightChanged();
    void onZoomIn();
    void onZoomOut();
    void onZoomReset();
    void onZoomEditChanged();
    void applyZoom(double factor);

private:
    void buildUI();
    void buildRibbon();
    void updateSidebarFromItem(TextItem *item);
    void setRibbonEnabled(bool enabled);

    RibbonGroup* makeGroup(QWidget *page, const QString &title);

    EditorScene   *m_scene;
    QGraphicsView *m_view;
    RibbonBar     *m_ribbon;

    // Tab: Text
    QToolButton   *m_wordWrapBtn;
    QLineEdit     *m_widthEdit;
    QLineEdit     *m_heightEdit;
    QLineEdit     *m_posXEdit;
    QLineEdit     *m_posYEdit;
    QLineEdit     *m_scaleEdit;
    QPushButton   *m_autoFitBtn;
    QToolButton   *m_lockBtn;

    // Tab: Font
    QFontComboBox *m_fontCombo;
    QSpinBox      *m_fontSizeBox;

    // Tab: Align
    QToolButton   *m_alignLeft;
    QToolButton   *m_alignCenter;
    QToolButton   *m_alignRight;
    QToolButton   *m_alignTop;
    QToolButton   *m_alignVCenter;
    QToolButton   *m_alignBottom;

    // Tab: Border
    QToolButton   *m_borderTop;
    QToolButton   *m_borderBottom;
    QToolButton   *m_borderLeft;
    QToolButton   *m_borderRight;
    QDoubleSpinBox *m_borderWidthSpin;

    // Tab: Transform
    QToolButton   *m_rot0;
    QToolButton   *m_rot90;
    QToolButton   *m_rot180;
    QToolButton   *m_rot270;

    // Tab: View
    QLineEdit     *m_sceneWidthEdit;
    QLineEdit     *m_sceneHeightEdit;
    QLineEdit     *m_zoomEdit;
    double         m_zoomFactor = 1.0;

    QLabel        *m_statusLabel;

    TextItem *m_selectedItem    = nullptr;
    bool      m_updatingSidebar = false;

    // All controls that should be enabled only when an item is selected
    QList<QWidget*> m_ribbonControls;
};
