#include "ribbon.h"
#include <QFrame>

// ---------------------------------------------------------------------------
// RibbonGroup
// ---------------------------------------------------------------------------

RibbonGroup::RibbonGroup(const QString &title, QWidget *parent)
    : QFrame(parent)
{
    setObjectName("RibbonGroup");

    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(6, 4, 6, 2);
    outer->setSpacing(2);

    // Content row
    QWidget *content = new QWidget;
    m_contentLayout = new QHBoxLayout(content);
    m_contentLayout->setContentsMargins(0, 0, 0, 0);
    m_contentLayout->setSpacing(4);
    m_contentLayout->addStretch();
    outer->addWidget(content, 1);

    // Group title label at bottom
    QLabel *lbl = new QLabel(title);
    lbl->setAlignment(Qt::AlignHCenter);
    lbl->setObjectName("RibbonGroupLabel");
    outer->addWidget(lbl);

    // Right-side separator line
    setFrameShape(QFrame::NoFrame);
}

void RibbonGroup::addWidget(QWidget *w)
{
    // Insert before the trailing stretch
    int stretchIdx = m_contentLayout->count() - 1;
    m_contentLayout->insertWidget(stretchIdx, w);
}

void RibbonGroup::addLayout(QLayout *l)
{
    int stretchIdx = m_contentLayout->count() - 1;
    m_contentLayout->insertLayout(stretchIdx, l);
}

void RibbonGroup::addSeparator()
{
    QFrame *sep = new QFrame;
    sep->setFrameShape(QFrame::VLine);
    sep->setObjectName("RibbonSep");
    int stretchIdx = m_contentLayout->count() - 1;
    m_contentLayout->insertWidget(stretchIdx, sep);
}

// ---------------------------------------------------------------------------
// RibbonBar
// ---------------------------------------------------------------------------

RibbonBar::RibbonBar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("RibbonBar");
    QVBoxLayout *vl = new QVBoxLayout(this);
    vl->setContentsMargins(0, 0, 0, 0);
    vl->setSpacing(0);

    m_tabs = new QTabWidget;
    m_tabs->setObjectName("RibbonTabs");
    m_tabs->setTabPosition(QTabWidget::North);
    m_tabs->setDocumentMode(true);
    vl->addWidget(m_tabs);
}

QWidget* RibbonBar::addTab(const QString &title)
{
    QWidget *page = new QWidget;
    page->setObjectName("RibbonPage");
    QHBoxLayout *hl = new QHBoxLayout(page);
    hl->setContentsMargins(4, 4, 4, 0);
    hl->setSpacing(0);
    hl->addStretch();
    m_tabs->addTab(page, title);
    return page;
}
