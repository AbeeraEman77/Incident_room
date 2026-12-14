#include "core/AppInfo.h"

QString AppInfo::appName()
{
    return QStringLiteral("Incident Room");
}

QString AppInfo::organizationName()
{
    return QStringLiteral("IncidentRoomProject");
}

QString AppInfo::appVersion()
{
    return QStringLiteral("0.1.0");
}

QString AppInfo::challengesDirName()
{
    return QStringLiteral("challenges");
}
