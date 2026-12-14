#include <QApplication>
#include <QCoreApplication>

#include "core/AppInfo.h"
#include "ui/MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(AppInfo::appName());
    QCoreApplication::setOrganizationName(AppInfo::organizationName());
    QCoreApplication::setApplicationVersion(AppInfo::appVersion());

    MainWindow window;
    window.show();

    return app.exec();
}
