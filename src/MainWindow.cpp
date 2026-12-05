#include "MainWindow.h"

#include "DesignTokens.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QSet>
#include <QSettings>
#include <QStackedWidget>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <memory>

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

QFrame* makeCreditCard(const QString& projectName,
                       const QString& description,
                       const QUrl& repositoryUrl,
                       QWidget* parent)
{
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("creditCard"));

    auto* layout = new QHBoxLayout(card);
    layout->setContentsMargins(DesignTokens::spacingMd,
                               DesignTokens::spacingMd,
                               DesignTokens::spacingMd,
                               DesignTokens::spacingMd);
    layout->setSpacing(DesignTokens::spacingMd);

    auto* projectDetails = new QVBoxLayout;
    projectDetails->setSpacing(DesignTokens::spacingXs);
    projectDetails->addWidget(makeLabel(projectName, QStringLiteral("heroTitle")));
    projectDetails->addWidget(makeLabel(description, QStringLiteral("muted")));
    layout->addLayout(projectDetails, 1);

    auto* repositoryButton = new QPushButton(QStringLiteral("View GitHub repository"), card);
    repositoryButton->setObjectName(QStringLiteral("repoLink"));
    repositoryButton->setCursor(Qt::PointingHandCursor);
    QObject::connect(repositoryButton, &QPushButton::clicked, card, [repositoryUrl] {
        QDesktopServices::openUrl(repositoryUrl);
    });
    layout->addWidget(repositoryButton, 0, Qt::AlignVCenter);

    return card;
}

QStringList scanIsoFiles(const QStringList& roots)
{
    QStringList files;
    QSet<QString> seen;

    for (const QString& root : roots)
    {
        QDirIterator iterator(root,
                              QDir::Files | QDir::NoDotAndDotDot,
                              QDirIterator::Subdirectories);
        while (iterator.hasNext())
        {
            const QString path = iterator.next();
            if (QFileInfo(path).suffix().compare(QStringLiteral("iso"), Qt::CaseInsensitive) != 0)
            {
                continue;
            }

            const QFileInfo fileInfo(path);
            const QString canonicalPath = fileInfo.canonicalFilePath();
            const QString normalizedPath = canonicalPath.isEmpty()
                                               ? fileInfo.absoluteFilePath()
                                               : canonicalPath;
            const QString key = normalizedPath.toCaseFolded();
            if (!seen.contains(key))
            {
                seen.insert(key);
                files.append(normalizedPath);
            }
        }
    }

    return files;
}

QFrame* makeIsoCard(const QString& filePath,
                    const QString& xeniaExecutable,
                    QWidget* parent)
{
    const QFileInfo fileInfo(filePath);
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("gameCard"));
    card->setToolTip(filePath);

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(10);

    auto* artwork = new QFrame(card);
    artwork->setObjectName(QStringLiteral("gameArtwork"));
    artwork->setFixedHeight(78);
    auto* artworkLayout = new QHBoxLayout(artwork);
    artworkLayout->setContentsMargins(14, 8, 14, 8);
    auto* monogram = makeLabel(QStringLiteral("360"), QStringLiteral("artworkMonogram"));
    artworkLayout->addWidget(monogram, 0, Qt::AlignVCenter);
    artworkLayout->addStretch();
    artworkLayout->addWidget(makeLabel(QStringLiteral("ISO"), QStringLiteral("formatTag")),
                             0,
                             Qt::AlignTop);
    layout->addWidget(artwork);

    auto* title = makeLabel(fileInfo.completeBaseName(), QStringLiteral("gameTitle"));
    title->setToolTip(filePath);
    layout->addWidget(title);

    auto* footer = new QHBoxLayout;
    auto* location = makeLabel(fileInfo.dir().dirName(), QStringLiteral("gameLocation"));
    location->setToolTip(fileInfo.absolutePath());
    footer->addWidget(location, 1);
    auto* launchButton = new QPushButton(QStringLiteral("Launch"), card);
    launchButton->setObjectName(QStringLiteral("launchButton"));
    launchButton->setCursor(Qt::PointingHandCursor);
    launchButton->setEnabled(QFileInfo(xeniaExecutable).isFile());
    launchButton->setToolTip(launchButton->isEnabled()
                                 ? QStringLiteral("Launch this ISO in Xenia Edge")
                                 : QStringLiteral("Choose the Xenia Edge executable first"));
    footer->addWidget(launchButton);
    layout->addLayout(footer);

    QObject::connect(launchButton, &QPushButton::clicked, card, [filePath, xeniaExecutable, card] {
        if (!QFileInfo::exists(filePath))
        {
            QMessageBox::warning(card,
                                 QStringLiteral("Game file not found"),
                                 QStringLiteral("This ISO is no longer available at its saved path. "
                                                "Refresh the library and try again."));
            return;
        }

        if (!QFileInfo(xeniaExecutable).isFile())
        {
            QMessageBox::warning(card,
                                 QStringLiteral("Xenia Edge is not configured"),
                                 QStringLiteral("Choose the Xenia Edge executable before launching "
                                                "a game."));
            return;
        }

        QProcess process;
        process.setProgram(xeniaExecutable);
        process.setArguments({filePath});
        process.setWorkingDirectory(QFileInfo(xeniaExecutable).absolutePath());
        if (!process.startDetached())
        {
            QMessageBox::critical(card,
                                  QStringLiteral("Could not start Xenia Edge"),
                                  process.errorString());
        }
    });

    return card;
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

    sidebarLayout->addWidget(makeLabel(QStringLiteral("MENU"), QStringLiteral("eyebrow")));
    auto* libraryButton = new QPushButton(QStringLiteral("Your collection"), sidebar);
    libraryButton->setObjectName(QStringLiteral("navItem"));
    libraryButton->setCheckable(true);
    libraryButton->setChecked(true);
    sidebarLayout->addWidget(libraryButton);
    auto* creditsButton = new QPushButton(QStringLiteral("About && Credits"), sidebar);
    creditsButton->setObjectName(QStringLiteral("navItem"));
    creditsButton->setCheckable(true);
    sidebarLayout->addWidget(creditsButton);
    sidebarLayout->addStretch();
    sidebarLayout->addWidget(makeDivider());
    sidebarLayout->addWidget(makeLabel(QStringLiteral("COBOLT EDGE"), QStringLiteral("eyebrow")));
    sidebarLayout->addWidget(makeLabel(QStringLiteral("Independent Xbox 360 frontend."),
                                       QStringLiteral("muted")));

    auto* pageStack = new QStackedWidget(centralWidget);

    auto* libraryPage = new QWidget(pageStack);
    auto* contentLayout = new QVBoxLayout(libraryPage);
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
    auto* addFolderButton = new QPushButton(QStringLiteral("Add folder"), libraryPage);
    addFolderButton->setObjectName(QStringLiteral("primaryButton"));
    addFolderButton->setCursor(Qt::PointingHandCursor);
    auto* xeniaPathButton = new QPushButton(libraryPage);
    xeniaPathButton->setObjectName(QStringLiteral("secondaryButton"));
    xeniaPathButton->setCursor(Qt::PointingHandCursor);
    pageHeader->addWidget(xeniaPathButton, 0, Qt::AlignTop);
    pageHeader->addWidget(addFolderButton, 0, Qt::AlignTop);
    contentLayout->addLayout(pageHeader);

    auto* libraryToolbar = new QHBoxLayout;
    auto* searchField = new QLineEdit(libraryPage);
    searchField->setObjectName(QStringLiteral("searchField"));
    searchField->setPlaceholderText(QStringLiteral("Search your library"));
    searchField->setClearButtonEnabled(true);
    searchField->setAccessibleName(QStringLiteral("Search ISO games"));
    libraryToolbar->addWidget(searchField, 1);
    auto* refreshButton = new QPushButton(QStringLiteral("Refresh"), libraryPage);
    refreshButton->setObjectName(QStringLiteral("secondaryButton"));
    refreshButton->setCursor(Qt::PointingHandCursor);
    refreshButton->setEnabled(false);
    libraryToolbar->addWidget(refreshButton);
    auto* sortCombo = new QComboBox(libraryPage);
    sortCombo->setObjectName(QStringLiteral("sortCombo"));
    sortCombo->addItem(QStringLiteral("Name (A-Z)"));
    sortCombo->addItem(QStringLiteral("Name (Z-A)"));
    sortCombo->addItem(QStringLiteral("Folder"));
    sortCombo->setAccessibleName(QStringLiteral("Sort games"));
    libraryToolbar->addWidget(sortCombo);
    contentLayout->addLayout(libraryToolbar);

    auto* libraryStatus = new QHBoxLayout;
    auto* gameCount = makeLabel(QStringLiteral("0 games"), QStringLiteral("eyebrow"));
    auto* folderCount = makeLabel(QStringLiteral("No library folders added"),
                                  QStringLiteral("muted"));
    auto* manageFoldersButton = new QPushButton(QStringLiteral("Manage folders"), libraryPage);
    manageFoldersButton->setObjectName(QStringLiteral("secondaryButton"));
    manageFoldersButton->setCursor(Qt::PointingHandCursor);
    libraryStatus->addWidget(gameCount);
    libraryStatus->addWidget(manageFoldersButton);
    libraryStatus->addStretch();
    libraryStatus->addWidget(folderCount);
    contentLayout->addLayout(libraryStatus);

    auto* emptyState = new QFrame(libraryPage);
    emptyState->setObjectName(QStringLiteral("hero"));
    auto* emptyLayout = new QVBoxLayout(emptyState);
    emptyLayout->setContentsMargins(DesignTokens::spacingXl,
                                    DesignTokens::spacingXl,
                                    DesignTokens::spacingXl,
                                    DesignTokens::spacingXl);
    emptyLayout->setSpacing(DesignTokens::spacingMd);
    emptyLayout->addWidget(makeLabel(QStringLiteral("YOUR LIBRARY"),
                                     QStringLiteral("eyebrow")));
    auto* emptyTitle = makeLabel(QStringLiteral("Your library starts here"),
                                 QStringLiteral("heroTitle"));
    emptyLayout->addWidget(emptyTitle);
    auto* emptyDescription = makeLabel(
        QStringLiteral("Add a folder containing your .iso files. We’ll search its subfolders too."),
        QStringLiteral("muted"));
    emptyLayout->addWidget(emptyDescription);
    auto* emptyAddFolderButton = new QPushButton(QStringLiteral("Choose a game folder"),
                                                 emptyState);
    emptyAddFolderButton->setObjectName(QStringLiteral("primaryButton"));
    emptyAddFolderButton->setCursor(Qt::PointingHandCursor);
    emptyLayout->addWidget(emptyAddFolderButton, 0, Qt::AlignLeft);
    contentLayout->addWidget(emptyState);

    auto* noResults = makeLabel(QStringLiteral("No games match your search."),
                                QStringLiteral("muted"));
    noResults->setAlignment(Qt::AlignCenter);
    contentLayout->addWidget(noResults);

    auto* gameList = new QListWidget(libraryPage);
    gameList->setObjectName(QStringLiteral("gameList"));
    gameList->setViewMode(QListView::IconMode);
    gameList->setFlow(QListView::LeftToRight);
    gameList->setWrapping(true);
    gameList->setResizeMode(QListView::Adjust);
    gameList->setMovement(QListView::Static);
    gameList->setGridSize(QSize(286, 194));
    gameList->setSpacing(10);
    gameList->setSelectionMode(QAbstractItemView::NoSelection);
    gameList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    gameList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    contentLayout->addWidget(gameList, 1);

    auto libraryRoots = std::make_shared<QStringList>(
        QSettings().value(QStringLiteral("library/folders")).toStringList());
    auto discoveredFiles = std::make_shared<QStringList>();
    auto xeniaExecutable = std::make_shared<QString>(
        QSettings().value(QStringLiteral("xenia/executable")).toString());
    auto updateXeniaPathButton = [xeniaExecutable, xeniaPathButton] {
        const QFileInfo executableInfo(*xeniaExecutable);
        if (executableInfo.isFile())
        {
            xeniaPathButton->setText(QStringLiteral("Xenia: %1").arg(executableInfo.fileName()));
            xeniaPathButton->setToolTip(*xeniaExecutable);
        }
        else
        {
            xeniaPathButton->setText(xeniaExecutable->isEmpty()
                                         ? QStringLiteral("Choose Xenia Edge")
                                         : QStringLiteral("Xenia not found — choose again"));
            xeniaPathButton->setToolTip(QStringLiteral("Select the Xenia Edge executable"));
        }
    };
    updateXeniaPathButton();
    auto* scanWatcher = new QFutureWatcher<QStringList>(this);
    auto updateCards = [libraryRoots,
                        discoveredFiles,
                        xeniaExecutable,
                        gameList,
                        searchField,
                        sortCombo,
                        emptyState,
                        noResults,
                        gameCount,
                        emptyTitle,
                        emptyDescription] {
        QStringList visibleFiles;
        const QString query = searchField->text().trimmed();
        for (const QString& path : *discoveredFiles)
        {
            if (QFileInfo(path).completeBaseName().contains(query, Qt::CaseInsensitive))
            {
                visibleFiles.append(path);
            }
        }

        if (sortCombo->currentIndex() == 0)
        {
            std::stable_sort(visibleFiles.begin(), visibleFiles.end(), [](const QString& left,
                                                                          const QString& right) {
                return QFileInfo(left).completeBaseName().compare(
                           QFileInfo(right).completeBaseName(), Qt::CaseInsensitive) < 0;
            });
        }
        else if (sortCombo->currentIndex() == 1)
        {
            std::stable_sort(visibleFiles.begin(), visibleFiles.end(), [](const QString& left,
                                                                          const QString& right) {
                return QFileInfo(left).completeBaseName().compare(
                           QFileInfo(right).completeBaseName(), Qt::CaseInsensitive) > 0;
            });
        }
        else
        {
            std::stable_sort(visibleFiles.begin(), visibleFiles.end(), [](const QString& left,
                                                                          const QString& right) {
                return left.compare(right, Qt::CaseInsensitive) < 0;
            });
        }

        gameList->clear();
        for (const QString& path : visibleFiles)
        {
            auto* item = new QListWidgetItem(gameList);
            item->setSizeHint(QSize(276, 184));
            gameList->setItemWidget(item, makeIsoCard(path, *xeniaExecutable, gameList));
        }

        gameCount->setText(QStringLiteral("%1 %2")
                               .arg(discoveredFiles->size())
                               .arg(discoveredFiles->size() == 1 ? QStringLiteral("game")
                                                                : QStringLiteral("games")));
        const bool hasFiles = !discoveredFiles->isEmpty();
        const bool showEmptyState = libraryRoots->isEmpty() || (!hasFiles && query.isEmpty());
        emptyState->setVisible(showEmptyState);
        noResults->setVisible(!showEmptyState && !query.isEmpty() && visibleFiles.isEmpty());
        gameList->setVisible(!visibleFiles.isEmpty());
        emptyTitle->setText(libraryRoots->isEmpty()
                                ? QStringLiteral("Your library starts here")
                                : QStringLiteral("No .iso files found"));
        emptyDescription->setText(
            libraryRoots->isEmpty()
                ? QStringLiteral("Add a folder containing your .iso files. We’ll search its "
                                 "subfolders too.")
                : QStringLiteral("No .iso files were found in the selected folders. Add another "
                                 "folder or check its contents."));
    };

    auto startScan = [libraryRoots,
                      scanWatcher,
                      addFolderButton,
                      emptyAddFolderButton,
                      refreshButton,
                      manageFoldersButton,
                      folderCount,
                      updateCards] {
        if (scanWatcher->isRunning())
        {
            return;
        }

        folderCount->setText(libraryRoots->isEmpty()
                                 ? QStringLiteral("No library folders added")
                                 : QStringLiteral("Scanning %1 %2...")
                                       .arg(libraryRoots->size())
                                       .arg(libraryRoots->size() == 1
                                                ? QStringLiteral("folder")
                                                : QStringLiteral("folders")));
        addFolderButton->setEnabled(false);
        emptyAddFolderButton->setEnabled(false);
        refreshButton->setEnabled(false);
        manageFoldersButton->setEnabled(false);
        const QStringList roots = *libraryRoots;
        scanWatcher->setFuture(QtConcurrent::run([roots] { return scanIsoFiles(roots); }));
        updateCards();
    };

    QObject::connect(scanWatcher,
                     &QFutureWatcher<QStringList>::finished,
                     libraryPage,
                     [libraryRoots,
                      discoveredFiles,
                      scanWatcher,
                      addFolderButton,
                      emptyAddFolderButton,
                      refreshButton,
                      manageFoldersButton,
                      folderCount,
                      updateCards] {
                         *discoveredFiles = scanWatcher->result();
                         addFolderButton->setEnabled(true);
                         emptyAddFolderButton->setEnabled(true);
                         refreshButton->setEnabled(!libraryRoots->isEmpty());
                         manageFoldersButton->setEnabled(!libraryRoots->isEmpty());
                         folderCount->setText(QStringLiteral("%1 library %2")
                                                  .arg(libraryRoots->size())
                                                  .arg(libraryRoots->size() == 1
                                                           ? QStringLiteral("folder")
                                                           : QStringLiteral("folders")));
                         updateCards();
                     });

    auto addLibraryFolder = [this, libraryRoots, startScan] {
        const QString folder = QFileDialog::getExistingDirectory(
            this, QStringLiteral("Choose a folder containing ISO games"));
        if (folder.isEmpty())
        {
            return;
        }

        const QString canonicalFolder = QDir(folder).canonicalPath();
        const QString normalizedFolder = canonicalFolder.isEmpty()
                                             ? QDir::cleanPath(QDir().absoluteFilePath(folder))
                                             : canonicalFolder;
        const bool alreadyAdded = std::any_of(
            libraryRoots->cbegin(),
            libraryRoots->cend(),
            [&normalizedFolder](const QString& root) {
                return root.compare(normalizedFolder, Qt::CaseInsensitive) == 0;
            });
        if (!alreadyAdded)
        {
            libraryRoots->append(normalizedFolder);
            QSettings().setValue(QStringLiteral("library/folders"), *libraryRoots);
        }
        startScan();
    };
    QObject::connect(addFolderButton, &QPushButton::clicked, libraryPage, addLibraryFolder);
    QObject::connect(emptyAddFolderButton,
                     &QPushButton::clicked,
                     libraryPage,
                     addLibraryFolder);
    QObject::connect(refreshButton, &QPushButton::clicked, libraryPage, startScan);
    QObject::connect(xeniaPathButton,
                     &QPushButton::clicked,
                     libraryPage,
                     [this, xeniaExecutable, updateXeniaPathButton, updateCards] {
        const QString executable = QFileDialog::getOpenFileName(
            this,
            QStringLiteral("Choose the Xenia Edge executable"),
            QString(),
            QStringLiteral("Applications (*.exe)"));
        if (executable.isEmpty())
        {
            return;
        }

        *xeniaExecutable = QDir::cleanPath(executable);
        QSettings().setValue(QStringLiteral("xenia/executable"), *xeniaExecutable);
        updateXeniaPathButton();
        updateCards();
    });

    manageFoldersButton->setEnabled(!libraryRoots->isEmpty());
    QObject::connect(manageFoldersButton,
                     &QPushButton::clicked,
                     libraryPage,
                     [this, libraryRoots, startScan] {
        if (libraryRoots->isEmpty())
        {
            return;
        }
        bool accepted = false;
        const QString folder = QInputDialog::getItem(this,
                                                     QStringLiteral("Manage library folders"),
                                                     QStringLiteral("Select a folder to remove:"),
                                                     *libraryRoots,
                                                     0,
                                                     false,
                                                     &accepted);
        if (accepted)
        {
            libraryRoots->removeAll(folder);
            QSettings().setValue(QStringLiteral("library/folders"), *libraryRoots);
            startScan();
        }
    });

    QObject::connect(searchField, &QLineEdit::textChanged, libraryPage, updateCards);
    QObject::connect(sortCombo, qOverload<int>(&QComboBox::currentIndexChanged), libraryPage, updateCards);
    updateCards();
    if (!libraryRoots->isEmpty())
    {
        startScan();
    }
    pageStack->addWidget(libraryPage);

    auto* creditsPage = new QWidget(pageStack);
    auto* creditsLayout = new QVBoxLayout(creditsPage);
    creditsLayout->setContentsMargins(0, 0, 0, 0);
    creditsLayout->setSpacing(DesignTokens::spacingLg);

    auto* creditsHeader = new QHBoxLayout;
    auto* creditsHeading = new QVBoxLayout;
    creditsHeading->setSpacing(DesignTokens::spacingXs);
    creditsHeading->addWidget(makeLabel(QStringLiteral("About & Credits"),
                                        QStringLiteral("pageTitle")));
    creditsHeading->addWidget(makeLabel(
        QStringLiteral("An independent frontend inspired by the projects below."),
        QStringLiteral("muted")));
    creditsHeader->addLayout(creditsHeading);
    creditsHeader->addStretch();
    creditsHeader->addWidget(makeLabel(QStringLiteral("PROJECT CREDITS"),
                                       QStringLiteral("statusBadge")),
                             0,
                             Qt::AlignTop);
    creditsLayout->addLayout(creditsHeader);

    creditsLayout->addWidget(makeLabel(
        QStringLiteral("Cobolt Edge is a separate project and is not affiliated with or endorsed "
                       "by these projects. This starter contains no code from them. Visit each "
                       "repository for its project details and license."),
        QStringLiteral("muted")));
    creditsLayout->addWidget(makeCreditCard(
        QStringLiteral("Xenia Edge"),
        QStringLiteral("The Xbox 360 emulator project that inspired this frontend. Xenia Edge "
                       "remains a separate application."),
        QUrl(QStringLiteral("https://github.com/has207/xenia-edge")),
        creditsPage));
    creditsLayout->addWidget(makeCreditCard(
        QStringLiteral("NXRS"),
        QStringLiteral("A project that also inspired Cobolt Edge. Visit its repository for "
                       "project details and licensing."),
        QUrl(QStringLiteral("https://github.com/ChrisColeTech/nxrs")),
        creditsPage));
    creditsLayout->addStretch();
    pageStack->addWidget(creditsPage);

    auto* navigation = new QButtonGroup(sidebar);
    navigation->setExclusive(true);
    navigation->addButton(libraryButton, 0);
    navigation->addButton(creditsButton, 1);
    QObject::connect(navigation,
                     &QButtonGroup::idClicked,
                     pageStack,
                     &QStackedWidget::setCurrentIndex);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(pageStack, 1);
    setCentralWidget(centralWidget);
}
