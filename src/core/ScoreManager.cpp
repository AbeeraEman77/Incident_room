#include "core/ScoreManager.h"

#include <algorithm>

int ScoreManager::hintCost(int basePoints)
{
    if (basePoints <= 0) {
        return 0;
    }
    // Each hint costs 20% using exact integer division.
    return basePoints / 5;
}

int ScoreManager::calculatePoints(int basePoints, int hintsUsed)
{
    if (basePoints <= 0) {
        return 0;
    }
    const int clampedHints = qMax(0, hintsUsed);
    const int penalty = clampedHints * hintCost(basePoints);
    return qMax(0, basePoints - penalty);
}

void ScoreManager::sortScoreboard(QList<DatabaseManager::ScoreboardEntry> &entries)
{
    std::sort(entries.begin(), entries.end(),
              [](const DatabaseManager::ScoreboardEntry &a,
                 const DatabaseManager::ScoreboardEntry &b) {
                  if (a.totalPoints != b.totalPoints) {
                      return a.totalPoints > b.totalPoints;
                  }
                  if (a.totalPoints > 0 && a.latestSolvedAtMs != b.latestSolvedAtMs) {
                      return a.latestSolvedAtMs < b.latestSolvedAtMs;
                  }
                  if (a.createdAtMs != b.createdAtMs) {
                      return a.createdAtMs < b.createdAtMs;
                  }
                  return a.playerId < b.playerId;
              });
}

ScoreManager::AwardResult ScoreManager::awardSolve(DatabaseManager &db,
                                                   qint64 playerId,
                                                   const Challenge &challenge,
                                                   int hintsUsed,
                                                   qint64 solvedAtMs) const
{
    const int points = calculatePoints(challenge.points(), hintsUsed);
    QString err;
    const DatabaseManager::RecordSolveStatus status =
        db.recordSolve(playerId, challenge.id(), points, solvedAtMs, &err);

    switch (status) {
    case DatabaseManager::RecordSolveStatus::Saved:
        return {true, false, points, QString()};
    case DatabaseManager::RecordSolveStatus::DuplicateSolve:
        return {false, true, 0, err};
    case DatabaseManager::RecordSolveStatus::Error:
        return {false, false, 0, err};
    }

    return {false, false, 0, QStringLiteral("Unexpected solve status.")};
}

int ScoreManager::totalPointsForPlayer(const DatabaseManager &db,
                                       qint64 playerId,
                                       QString *errorMessage) const
{
    const QList<DatabaseManager::SolveRecord> solves =
        db.loadSolvesForPlayer(playerId, errorMessage);
    int total = 0;
    for (const DatabaseManager::SolveRecord &solve : solves) {
        total += solve.points;
    }
    return total;
}

QList<DatabaseManager::ScoreboardEntry> ScoreManager::rankedScoreboard(
    const DatabaseManager &db, QString *errorMessage) const
{
    QList<DatabaseManager::ScoreboardEntry> entries = db.loadScoreboard(errorMessage);
    sortScoreboard(entries);
    return entries;
}
