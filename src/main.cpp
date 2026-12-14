#include <QApplication>
#include <QCoreApplication>
#include <QIcon>

#include "core/AppInfo.h"
#include "ui/MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(AppInfo::appName());
    QCoreApplication::setOrganizationName(AppInfo::organizationName());
    QCoreApplication::setApplicationVersion(AppInfo::appVersion());
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/incident_room.png")));

    MainWindow window;
    window.show();

    return app.exec();
}
