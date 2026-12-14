#pragma once

#include <QList>
#include <QString>

#include "core/Challenge.h"
#include "core/DatabaseManager.h"

class ScoreManager
{
public:
    struct AwardResult
    {
        bool ok = false;
        bool alreadySolved = false;
        int awardedPoints = 0;
        QString errorMessage;
    };

    static int hintCost(int basePoints);
    static int calculatePoints(int basePoints, int hintsUsed);
    static void sortScoreboard(QList<DatabaseManager::ScoreboardEntry> &entries);

    AwardResult awardSolve(DatabaseManager &db,
                           qint64 playerId,
                           const Challenge &challenge,
                           int hintsUsed,
                           qint64 solvedAtMs = 0) const;

    int totalPointsForPlayer(const DatabaseManager &db,
                             qint64 playerId,
                             QString *errorMessage = nullptr) const;

    QList<DatabaseManager::ScoreboardEntry> rankedScoreboard(const DatabaseManager &db,
                                                             QString *errorMessage = nullptr) const;
};
