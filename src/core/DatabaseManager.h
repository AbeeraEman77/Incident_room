#pragma once

#include <QList>
#include <QSqlDatabase>
#include <QString>

class DatabaseManager
{
public:
    struct PlayerRecord
    {
        qint64 id = -1;
        QString name;
        qint64 createdAtMs = 0;
    };

    struct ProgressRecord
    {
        qint64 playerId = -1;
        QString challengeId;
        QString status;
        int hintsUsed = 0;
        int attempts = 0;
        qint64 startedAtMs = 0;
    };

    struct SolveRecord
    {
        qint64 playerId = -1;
        QString challengeId;
        int points = 0;
        qint64 solvedAtMs = 0;
    };

    struct ScoreboardEntry
    {
        qint64 playerId = -1;
        QString playerName;
        int totalPoints = 0;
        int solvedCount = 0;
        qint64 latestSolvedAtMs = 0;
        qint64 createdAtMs = 0;
    };

    struct PlayerResult
    {
        bool ok = false;
        PlayerRecord player;
        QString errorMessage;
    };

    enum class RecordSolveStatus
    {
        Saved,
        DuplicateSolve,
        Error
    };

    DatabaseManager();
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    static QString defaultDatabasePath();

    bool open(const QString &dbFilePath = defaultDatabasePath(), QString *errorMessage = nullptr);
    void close();
    bool isOpen() const;
    QString databasePath() const;

    PlayerResult createPlayer(const QString &name, qint64 createdAtMs = 0);
    PlayerResult renamePlayer(qint64 playerId, const QString &newName);
    bool deletePlayer(qint64 playerId, QString *errorMessage = nullptr);
    PlayerResult getPlayerById(qint64 playerId) const;
    PlayerResult getPlayerByName(const QString &name) const;
    QList<PlayerRecord> listPlayers(QString *errorMessage = nullptr) const;

    bool saveProgress(const ProgressRecord &record, QString *errorMessage = nullptr);
    bool loadProgress(qint64 playerId,
                      const QString &challengeId,
                      ProgressRecord &outRecord,
                      bool &found,
                      QString *errorMessage = nullptr) const;
    QList<ProgressRecord> loadAllProgressForPlayer(qint64 playerId,
                                                   QString *errorMessage = nullptr) const;

    RecordSolveStatus recordSolve(qint64 playerId,
                                  const QString &challengeId,
                                  int points,
                                  qint64 solvedAtMs = 0,
                                  QString *errorMessage = nullptr);
    bool hasSolve(qint64 playerId,
                  const QString &challengeId,
                  bool &solved,
                  QString *errorMessage = nullptr) const;
    QList<SolveRecord> loadSolvesForPlayer(qint64 playerId, QString *errorMessage = nullptr) const;

    QList<ScoreboardEntry> loadScoreboard(QString *errorMessage = nullptr) const;

private:
    bool ensureOpen(QString *errorMessage) const;
    bool createSchema(QString *errorMessage);

    QString m_connectionName;
    QString m_databasePath;
    QSqlDatabase m_db;
};
