#pragma once

#include <QJsonObject>
#include <QSet>
#include <QString>
#include <QStringList>

#include "core/Challenge.h"

class ChallengeCreator
{
public:
    struct Draft
    {
        QString id;
        QString title;
        int order = 1;
        QString story;
        QString question;
        QString flagFormat = QStringLiteral("FLAG{...}");
        QString plainFlag;
        int points = 50;
        QStringList hints;
        QStringList sourceFilePaths;
        QString explanation;
    };

    struct ValidationResult
    {
        bool ok = false;
        QString errorMessage;
        QJsonObject jsonObject;
        QString previewText;
    };

    struct SaveResult
    {
        bool ok = false;
        QString challengeDirectory;
        QString jsonFilePath;
        QString errorMessage;
        Challenge challenge;
    };

    static QString defaultCustomChallengesDir();
    static bool isValidChallengeId(const QString &id);

    static ValidationResult validateAndBuildPreview(const Draft &draft,
                                                    const QSet<QString> &existingIds);

    static SaveResult saveChallenge(const Draft &draft,
                                    const QSet<QString> &existingIds,
                                    const QString &saveRootDir = defaultCustomChallengesDir());
};
