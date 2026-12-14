#pragma once

#include <QList>
#include <QString>
#include <QStringList>

#include "core/Challenge.h"

class ChallengeLoader
{
public:
    struct SingleLoadResult
    {
        bool ok = false;
        Challenge challenge;
        QString errorMessage;
    };

    struct LoadResult
    {
        QList<Challenge> challenges;
        QStringList errors;
    };

    static SingleLoadResult loadChallengeFile(const QString &jsonFilePath);
    static LoadResult loadFromDirectory(const QString &directoryPath);
    static LoadResult loadFromDirectories(const QStringList &directoryPaths,
                                            bool ignoreMissingDirs = true);
    static QStringList defaultDirectories();
};
