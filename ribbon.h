#pragma once
// ---------------------------------------------------------------------------
// RibbonBar — a QTabWidget-based ribbon control
//
// Layout:  [ Tab1 | Tab2 | Tab3 | Tab4 ]
//          [ -------- horizontal groups of controls -------- ]
//
// Each tab page is a QWidget with a QHBoxLayout containing RibbonGroup
// widgets.  A RibbonGroup has a vertical stack: controls on top, label below.
// ---------------------------------------------------------------------------
#include <QWidget>
#include <QTabWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QFrame>

// One labelled group inside a ribbon tab
class RibbonGroup : public QFrame
{
    Q_OBJECT
public:
    explicit RibbonGroup(const QString &title, QWidget *parent = nullptr);
    // Add a widget to the content row
    void addWidget(QWidget *w);
    // Add a sub-layout (e.g. a QGridLayout) to the content row
    void addLayout(QLayout *l);
    // Add a vertical separator line
    void addSeparator();

private:
    QHBoxLayout *m_contentLayout;
};

// The full ribbon bar
class RibbonBar : public QWidget
{
    Q_OBJECT
public:
    explicit RibbonBar(QWidget *parent = nullptr);
    // Add a tab; returns the page widget (add RibbonGroups to its layout)
    QWidget* addTab(const QString &title);

    QTabWidget* tabWidget() { return m_tabs; }

private:
    QTabWidget *m_tabs;
};
