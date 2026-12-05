#include "MainWindow.h"
#include "Theme.h"

#include <QApplication>
#include <QStyleFactory>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Cobolt Edge"));
    app.setOrganizationName(QStringLiteral("Cobolt Edge"));
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    app.setStyleSheet(Theme::styleSheet());

    MainWindow window;
    window.show();

    return app.exec();
}
