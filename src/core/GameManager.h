#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include "core/Challenge.h"
#include "core/DatabaseManager.h"
#include "core/ScoreManager.h"

class GameManager : public QObject
{
    Q_OBJECT

public:
    enum class ChallengeStatus
    {
        Locked,
        Unlocked,
        Solved
    };

    struct OpenResult
    {
        bool ok = false;
        Challenge challenge;
        ChallengeStatus status = ChallengeStatus::Locked;
        int hintsUsed = 0;
        int attempts = 0;
        qint64 elapsedSeconds = 0;
        QString errorMessage;
    };

    struct HintResult
    {
        bool ok = false;
        bool newlyRevealed = false;
        QString hintText;
        int hintsUsed = 0;
        int nextHintCost = 0;
        int availablePoints = 0;
        QString errorMessage;
    };

    struct SubmitResult
    {
        bool ok = false;
        bool correct = false;
        bool alreadySolved = false;
        int pointsAwarded = 0;
        int attempts = 0;
        qint64 elapsedSeconds = 0;
        QString message;
    };

    explicit GameManager(DatabaseManager *db, QObject *parent = nullptr);

    bool loadChallenges(const QStringList &directories,
                        bool ignoreMissingDirs = true,
                        QStringList *loadErrors = nullptr);
    bool loadDefaultChallenges(const QString &overrideDir = QString(),
                               QStringList *loadErrors = nullptr);
    void setChallenges(const QList<Challenge> &challenges);

    QList<Challenge> challenges() const;
    QStringList loadErrors() const;
    const Challenge *findChallenge(const QString &challengeId) const;

    DatabaseManager::PlayerResult createAndSelectPlayer(const QString &name, qint64 createdAtMs = 0);
    DatabaseManager::PlayerResult renamePlayer(qint64 playerId, const QString &newName);
    bool deletePlayer(qint64 playerId, QString *errorMessage = nullptr);
    DatabaseManager::PlayerResult selectPlayerById(qint64 playerId);
    DatabaseManager::PlayerResult selectPlayerByName(const QString &name);
    QList<DatabaseManager::PlayerRecord> listPlayers(QString *errorMessage = nullptr) const;
    bool hasCurrentPlayer() const;
    DatabaseManager::PlayerRecord currentPlayer() const;

    ChallengeStatus challengeStatus(const QString &challengeId) const;
    OpenResult openChallenge(const QString &challengeId, qint64 nowMs = 0);
    HintResult revealHint(const QString &challengeId, int hintIndex);
    SubmitResult submitFlag(const QString &challengeId,
                            const QString &submittedFlag,
                            qint64 nowMs = 0);

    int hintsUsedForChallenge(const QString &challengeId) const;
    int attemptsForChallenge(const QString &challengeId) const;
    int availablePointsForChallenge(const QString &challengeId) const;
    qint64 elapsedSecondsForChallenge(const QString &challengeId, qint64 nowMs = 0) const;

    int currentPlayerTotalPoints(QString *errorMessage = nullptr) const;
    QList<DatabaseManager::ScoreboardEntry> scoreboard(QString *errorMessage = nullptr) const;

signals:
    void playerChanged(qint64 playerId);
    void progressUpdated(const QString &challengeId);
    void challengeSolved(const QString &challengeId, int pointsAwarded);

private:
    bool ensureReady(QString *errorMessage) const;
    const Challenge *findStoryChapterByOrder(int order) const;
    bool isChallengeSolved(const QString &challengeId) const;
    DatabaseManager::ProgressRecord loadOrInitProgress(const QString &challengeId, bool *ok) const;

    DatabaseManager *m_db = nullptr;
    ScoreManager m_scoreManager;
    QList<Challenge> m_challenges;
    QStringList m_loadErrors;
    DatabaseManager::PlayerRecord m_currentPlayer;
};
