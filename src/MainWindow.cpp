#include "MainWindow.h"

#include "DesignTokens.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>

namespace
{
QLabel* makeLabel(const QString& text, const QString& objectName = {})
{
    auto* label = new QLabel(text);
    label->setWordWrap(true);
    if (!objectName.isEmpty())
    {
        label->setObjectName(objectName);
    }
    return label;
}

QFrame* makeDivider()
{
    auto* divider = new QFrame;
    divider->setObjectName(QStringLiteral("divider"));
    divider->setFrameShape(QFrame::HLine);
    return divider;
}
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Cobolt Edge"));
    setMinimumSize(900, 600);
    resize(1120, 720);

    auto* centralWidget = new QWidget(this);
    auto* rootLayout = new QHBoxLayout(centralWidget);
    rootLayout->setContentsMargins(DesignTokens::spacingLg,
                                   DesignTokens::spacingLg,
                                   DesignTokens::spacingLg,
                                   DesignTokens::spacingLg);
    rootLayout->setSpacing(DesignTokens::spacingLg);

    auto* sidebar = new QFrame(centralWidget);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(220);
    auto* sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(20, 22, 20, 20);
    sidebarLayout->setSpacing(DesignTokens::spacingMd);

    auto* brandRow = new QHBoxLayout;
    brandRow->setSpacing(DesignTokens::spacingSm);
    auto* accentMark = new QFrame(sidebar);
    accentMark->setObjectName(QStringLiteral("accentMark"));
    accentMark->setFixedSize(6, 30);
    brandRow->addWidget(accentMark);
    brandRow->addWidget(makeLabel(QStringLiteral("COBOLT EDGE"), QStringLiteral("brandName")));
    brandRow->addStretch();
    sidebarLayout->addLayout(brandRow);
    sidebarLayout->addSpacing(DesignTokens::spacingLg);

    sidebarLayout->addWidget(makeLabel(QStringLiteral("LIBRARY"), QStringLiteral("eyebrow")));
    sidebarLayout->addWidget(makeLabel(QStringLiteral("Your collection"), QStringLiteral("navItem")));
    sidebarLayout->addStretch();
    sidebarLayout->addWidget(makeDivider());
    sidebarLayout->addWidget(makeLabel(QStringLiteral("XENIA EDGE"), QStringLiteral("eyebrow")));
    sidebarLayout->addWidget(makeLabel(QStringLiteral("Runs separately from this frontend."),
                                       QStringLiteral("muted")));

    auto* content = new QWidget(centralWidget);
    auto* contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(DesignTokens::spacingLg);

    auto* pageHeader = new QHBoxLayout;
    auto* pageHeading = new QVBoxLayout;
    pageHeading->setSpacing(DesignTokens::spacingXs);
    pageHeading->addWidget(makeLabel(QStringLiteral("Your collection"), QStringLiteral("pageTitle")));
    pageHeading->addWidget(makeLabel(QStringLiteral("A focused home for your Xbox 360 library."),
                                     QStringLiteral("muted")));
    pageHeader->addLayout(pageHeading);
    pageHeader->addStretch();
    pageHeader->addWidget(makeLabel(QStringLiteral("STARTER BUILD"), QStringLiteral("statusBadge")),
                          0,
                          Qt::AlignTop);
    contentLayout->addLayout(pageHeader);

    auto* hero = new QFrame(content);
    hero->setObjectName(QStringLiteral("hero"));
    auto* heroLayout = new QVBoxLayout(hero);
    heroLayout->setContentsMargins(DesignTokens::spacingXl,
                                   DesignTokens::spacingXl,
                                   DesignTokens::spacingXl,
                                   DesignTokens::spacingXl);
    heroLayout->setSpacing(DesignTokens::spacingMd);
    heroLayout->addWidget(makeLabel(QStringLiteral("LIBRARY"), QStringLiteral("eyebrow")));
    heroLayout->addWidget(makeLabel(QStringLiteral("Your library starts here"),
                                    QStringLiteral("heroTitle")));
    heroLayout->addWidget(makeLabel(
        QStringLiteral("This starter provides the Qt application shell. Game discovery and "
                       "launching through Xenia Edge are not implemented."),
        QStringLiteral("muted")));

    auto* formatsRow = new QHBoxLayout;
    formatsRow->setSpacing(DesignTokens::spacingSm);
    formatsRow->addWidget(makeLabel(QStringLiteral(".iso"), QStringLiteral("formatTag")));
    formatsRow->addWidget(makeLabel(QStringLiteral(".xex"), QStringLiteral("formatTag")));
    formatsRow->addStretch();
    heroLayout->addSpacing(DesignTokens::spacingSm);
    heroLayout->addLayout(formatsRow);
    heroLayout->addWidget(makeLabel(QStringLiteral("Initial target formats · not yet supported"),
                                    QStringLiteral("muted")));

    contentLayout->addWidget(hero);
    contentLayout->addStretch();

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(content, 1);
    setCentralWidget(centralWidget);
}
