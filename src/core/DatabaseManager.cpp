#include "core/DatabaseManager.h"

#include <atomic>

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QVariant>

namespace {

std::atomic<quint64> g_connectionCounter{0};

void setError(QString *out, const QString &message)
{
    if (out != nullptr) {
        *out = message;
    }
}

qint64 resolveTimestampMs(qint64 providedMs)
{
    return (providedMs > 0) ? providedMs : QDateTime::currentMSecsSinceEpoch();
}

} // namespace

DatabaseManager::DatabaseManager()
{
    const quint64 seq = ++g_connectionCounter;
    m_connectionName = QStringLiteral("incident_room_db_%1").arg(seq);
}

DatabaseManager::~DatabaseManager()
{
    close();
}

QString DatabaseManager::defaultDatabasePath()
{
    const QString appDataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(appDataDir).filePath(QStringLiteral("incident_room.db"));
}

bool DatabaseManager::open(const QString &dbFilePath, QString *errorMessage)
{
    close();

    if (dbFilePath.trimmed().isEmpty()) {
        setError(errorMessage, QStringLiteral("Database file path cannot be empty."));
        return false;
    }

    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"))) {
        setError(errorMessage, QStringLiteral("Qt SQLite driver (QSQLITE) is not available."));
        return false;
    }

    const QFileInfo dbInfo(dbFilePath);
    if (!QDir().mkpath(dbInfo.absolutePath())) {
        setError(errorMessage,
                 QStringLiteral("Failed to create database directory '%1'.").arg(dbInfo.absolutePath()));
        return false;
    }

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    m_db.setDatabaseName(dbFilePath);
    if (!m_db.open()) {
        const QString err = m_db.lastError().text();
        close();
        setError(errorMessage, QStringLiteral("Failed to open database '%1': %2").arg(dbFilePath, err));
        return false;
    }

    m_databasePath = dbFilePath;
    if (!createSchema(errorMessage)) {
        close();
        return false;
    }

    return true;
}

void DatabaseManager::close()
{
    if (m_db.isValid()) {
        if (m_db.isOpen()) {
            m_db.close();
        }
        // Release the handle before removing the connection so Qt does not warn about an active reference.
        m_db = QSqlDatabase();
        QSqlDatabase::removeDatabase(m_connectionName);
    }
    m_databasePath.clear();
}

bool DatabaseManager::isOpen() const
{
    return m_db.isValid() && m_db.isOpen();
}

QString DatabaseManager::databasePath() const
{
    return m_databasePath;
}

bool DatabaseManager::ensureOpen(QString *errorMessage) const
{
    if (!isOpen()) {
        setError(errorMessage, QStringLiteral("Database is not open."));
        return false;
    }
    return true;
}

bool DatabaseManager::createSchema(QString *errorMessage)
{
    QSqlQuery pragmaQuery(m_db);
    if (!pragmaQuery.exec(QStringLiteral("PRAGMA foreign_keys = ON;"))) {
        setError(errorMessage,
                 QStringLiteral("Failed to enable SQLite foreign keys: %1")
                     .arg(pragmaQuery.lastError().text()));
        return false;
    }

    const QStringList statements = {
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS players ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "name TEXT NOT NULL UNIQUE, "
            "created_at INTEGER NOT NULL"
            ");"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS progress ("
            "player_id INTEGER NOT NULL, "
            "challenge_id TEXT NOT NULL, "
            "status TEXT NOT NULL, "
            "hints_used INTEGER NOT NULL DEFAULT 0, "
            "attempts INTEGER NOT NULL DEFAULT 0, "
            "started_at INTEGER NOT NULL DEFAULT 0, "
            "PRIMARY KEY(player_id, challenge_id), "
            "FOREIGN KEY(player_id) REFERENCES players(id) ON DELETE CASCADE"
            ");"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS solves ("
            "player_id INTEGER NOT NULL, "
            "challenge_id TEXT NOT NULL, "
            "points INTEGER NOT NULL, "
            "solved_at INTEGER NOT NULL, "
            "PRIMARY KEY(player_id, challenge_id), "
            "FOREIGN KEY(player_id) REFERENCES players(id) ON DELETE CASCADE"
            ");")
    };

    for (const QString &sql : statements) {
        QSqlQuery query(m_db);
        if (!query.exec(sql)) {
            setError(errorMessage,
                     QStringLiteral("Failed to initialize database schema: %1")
                         .arg(query.lastError().text()));
            return false;
        }
    }

    return true;
}

DatabaseManager::PlayerResult DatabaseManager::createPlayer(const QString &name, qint64 createdAtMs)
{
    QString err;
    if (!ensureOpen(&err)) {
        return {false, {}, err};
    }

    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        return {false, {}, QStringLiteral("Player name cannot be empty.")};
    }

    const PlayerResult existing = getPlayerByName(trimmed);
    if (existing.ok) {
        return {false, {}, QStringLiteral("A player named '%1' already exists.").arg(trimmed)};
    }

    const qint64 timestamp = resolveTimestampMs(createdAtMs);
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("INSERT INTO players (name, created_at) VALUES (:name, :created_at);"));
    query.bindValue(QStringLiteral(":name"), trimmed);
    query.bindValue(QStringLiteral(":created_at"), timestamp);

    if (!query.exec()) {
        return {false, {}, QStringLiteral("Failed to create player '%1': %2")
                               .arg(trimmed, query.lastError().text())};
    }

    const qint64 insertedId = query.lastInsertId().toLongLong();
    return {true, {insertedId, trimmed, timestamp}, QString()};
}

DatabaseManager::PlayerResult DatabaseManager::renamePlayer(qint64 playerId, const QString &newName)
{
    QString err;
    if (!ensureOpen(&err)) {
        return {false, {}, err};
    }
    if (playerId <= 0) {
        return {false, {}, QStringLiteral("Invalid player id.")};
    }

    const QString trimmed = newName.trimmed();
    if (trimmed.isEmpty()) {
        return {false, {}, QStringLiteral("Player name cannot be empty.")};
    }

    const PlayerResult current = getPlayerById(playerId);
    if (!current.ok) {
        return current;
    }
    if (current.player.name == trimmed) {
        return {true, current.player, QString()};
    }

    const PlayerResult duplicate = getPlayerByName(trimmed);
    if (duplicate.ok && duplicate.player.id != playerId) {
        return {false, {}, QStringLiteral("A player named '%1' already exists.").arg(trimmed)};
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("UPDATE players SET name = :name WHERE id = :id;"));
    query.bindValue(QStringLiteral(":name"), trimmed);
    query.bindValue(QStringLiteral(":id"), playerId);

    if (!query.exec()) {
        return {false, {}, QStringLiteral("Failed to rename player: %1").arg(query.lastError().text())};
    }

    PlayerRecord updated = current.player;
    updated.name = trimmed;
    return {true, updated, QString()};
}

bool DatabaseManager::deletePlayer(qint64 playerId, QString *errorMessage)
{
    if (!ensureOpen(errorMessage)) {
        return false;
    }
    if (playerId <= 0) {
        setError(errorMessage, QStringLiteral("Invalid player id."));
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("DELETE FROM players WHERE id = :id;"));
    query.bindValue(QStringLiteral(":id"), playerId);

    if (!query.exec()) {
        setError(errorMessage, QStringLiteral("Failed to delete player: %1").arg(query.lastError().text()));
        return false;
    }
    if (query.numRowsAffected() <= 0) {
        setError(errorMessage, QStringLiteral("Player id %1 not found.").arg(playerId));
        return false;
    }

    return true;
}

DatabaseManager::PlayerResult DatabaseManager::getPlayerById(qint64 playerId) const
{
    QString err;
    if (!ensureOpen(&err)) {
        return {false, {}, err};
    }
    if (playerId <= 0) {
        return {false, {}, QStringLiteral("Invalid player id.")};
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("SELECT id, name, created_at FROM players WHERE id = :id;"));
    query.bindValue(QStringLiteral(":id"), playerId);

    if (!query.exec()) {
        return {false, {}, QStringLiteral("Failed to query player: %1").arg(query.lastError().text())};
    }
    if (!query.next()) {
        return {false, {}, QStringLiteral("Player id %1 not found.").arg(playerId)};
    }

    PlayerRecord record;
    record.id = query.value(0).toLongLong();
    record.name = query.value(1).toString();
    record.createdAtMs = query.value(2).toLongLong();
    return {true, record, QString()};
}

DatabaseManager::PlayerResult DatabaseManager::getPlayerByName(const QString &name) const
{
    QString err;
    if (!ensureOpen(&err)) {
        return {false, {}, err};
    }

    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        return {false, {}, QStringLiteral("Player name cannot be empty.")};
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("SELECT id, name, created_at FROM players WHERE name = :name;"));
    query.bindValue(QStringLiteral(":name"), trimmed);

    if (!query.exec()) {
        return {false, {}, QStringLiteral("Failed to query player: %1").arg(query.lastError().text())};
    }
    if (!query.next()) {
        return {false, {}, QStringLiteral("Player '%1' not found.").arg(trimmed)};
    }

    PlayerRecord record;
    record.id = query.value(0).toLongLong();
    record.name = query.value(1).toString();
    record.createdAtMs = query.value(2).toLongLong();
    return {true, record, QString()};
}

QList<DatabaseManager::PlayerRecord> DatabaseManager::listPlayers(QString *errorMessage) const
{
    QList<PlayerRecord> players;
    if (!ensureOpen(errorMessage)) {
        return players;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("SELECT id, name, created_at FROM players ORDER BY created_at ASC, id ASC;"));
    if (!query.exec()) {
        setError(errorMessage, QStringLiteral("Failed to list players: %1").arg(query.lastError().text()));
        return players;
    }

    while (query.next()) {
        PlayerRecord rec;
        rec.id = query.value(0).toLongLong();
        rec.name = query.value(1).toString();
        rec.createdAtMs = query.value(2).toLongLong();
        players.append(rec);
    }
    return players;
}

bool DatabaseManager::saveProgress(const ProgressRecord &record, QString *errorMessage)
{
    if (!ensureOpen(errorMessage)) {
        return false;
    }
    if (record.playerId <= 0) {
        setError(errorMessage, QStringLiteral("Invalid player id in progress record."));
        return false;
    }
    if (record.challengeId.trimmed().isEmpty()) {
        setError(errorMessage, QStringLiteral("Challenge id cannot be empty in progress record."));
        return false;
    }
    if (record.status.trimmed().isEmpty()) {
        setError(errorMessage, QStringLiteral("Status cannot be empty in progress record."));
        return false;
    }
    if (record.hintsUsed < 0 || record.attempts < 0 || record.startedAtMs < 0) {
        setError(errorMessage, QStringLiteral("Progress counters and timestamp must not be negative."));
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT INTO progress (player_id, challenge_id, status, hints_used, attempts, started_at) "
        "VALUES (:player_id, :challenge_id, :status, :hints_used, :attempts, :started_at) "
        "ON CONFLICT(player_id, challenge_id) DO UPDATE SET "
        "status = excluded.status, "
        "hints_used = excluded.hints_used, "
        "attempts = excluded.attempts, "
        "started_at = excluded.started_at;"));
    query.bindValue(QStringLiteral(":player_id"), record.playerId);
    query.bindValue(QStringLiteral(":challenge_id"), record.challengeId);
    query.bindValue(QStringLiteral(":status"), record.status);
    query.bindValue(QStringLiteral(":hints_used"), record.hintsUsed);
    query.bindValue(QStringLiteral(":attempts"), record.attempts);
    query.bindValue(QStringLiteral(":started_at"), record.startedAtMs);

    if (!query.exec()) {
        setError(errorMessage,
                 QStringLiteral("Failed to save progress: %1").arg(query.lastError().text()));
        return false;
    }
    return true;
}

bool DatabaseManager::loadProgress(qint64 playerId,
                                   const QString &challengeId,
                                   ProgressRecord &outRecord,
                                   bool &found,
                                   QString *errorMessage) const
{
    found = false;
    if (!ensureOpen(errorMessage)) {
        return false;
    }
    if (playerId <= 0 || challengeId.trimmed().isEmpty()) {
        setError(errorMessage, QStringLiteral("Invalid player id or challenge id."));
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "SELECT player_id, challenge_id, status, hints_used, attempts, started_at "
        "FROM progress WHERE player_id = :player_id AND challenge_id = :challenge_id;"));
    query.bindValue(QStringLiteral(":player_id"), playerId);
    query.bindValue(QStringLiteral(":challenge_id"), challengeId);

    if (!query.exec()) {
        setError(errorMessage,
                 QStringLiteral("Failed to load progress: %1").arg(query.lastError().text()));
        return false;
    }

    if (query.next()) {
        found = true;
        outRecord.playerId = query.value(0).toLongLong();
        outRecord.challengeId = query.value(1).toString();
        outRecord.status = query.value(2).toString();
        outRecord.hintsUsed = query.value(3).toInt();
        outRecord.attempts = query.value(4).toInt();
        outRecord.startedAtMs = query.value(5).toLongLong();
    }
    return true;
}

QList<DatabaseManager::ProgressRecord> DatabaseManager::loadAllProgressForPlayer(
    qint64 playerId, QString *errorMessage) const
{
    QList<ProgressRecord> records;
    if (!ensureOpen(errorMessage)) {
        return records;
    }
    if (playerId <= 0) {
        setError(errorMessage, QStringLiteral("Invalid player id."));
        return records;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "SELECT player_id, challenge_id, status, hints_used, attempts, started_at "
        "FROM progress WHERE player_id = :player_id ORDER BY challenge_id ASC;"));
    query.bindValue(QStringLiteral(":player_id"), playerId);

    if (!query.exec()) {
        setError(errorMessage,
                 QStringLiteral("Failed to load player progress: %1").arg(query.lastError().text()));
        return records;
    }

    while (query.next()) {
        ProgressRecord rec;
        rec.playerId = query.value(0).toLongLong();
        rec.challengeId = query.value(1).toString();
        rec.status = query.value(2).toString();
        rec.hintsUsed = query.value(3).toInt();
        rec.attempts = query.value(4).toInt();
        rec.startedAtMs = query.value(5).toLongLong();
        records.append(rec);
    }
    return records;
}

DatabaseManager::RecordSolveStatus DatabaseManager::recordSolve(qint64 playerId,
                                                                const QString &challengeId,
                                                                int points,
                                                                qint64 solvedAtMs,
                                                                QString *errorMessage)
{
    if (!ensureOpen(errorMessage)) {
        return RecordSolveStatus::Error;
    }
    if (playerId <= 0 || challengeId.trimmed().isEmpty()) {
        setError(errorMessage, QStringLiteral("Invalid player id or challenge id."));
        return RecordSolveStatus::Error;
    }
    if (points < 0) {
        setError(errorMessage, QStringLiteral("Solved points cannot be negative."));
        return RecordSolveStatus::Error;
    }

    bool alreadySolved = false;
    if (!hasSolve(playerId, challengeId, alreadySolved, errorMessage)) {
        return RecordSolveStatus::Error;
    }
    if (alreadySolved) {
        setError(errorMessage,
                 QStringLiteral("Challenge '%1' is already solved by player %2.")
                     .arg(challengeId)
                     .arg(playerId));
        return RecordSolveStatus::DuplicateSolve;
    }

    const qint64 timestamp = resolveTimestampMs(solvedAtMs);
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT INTO solves (player_id, challenge_id, points, solved_at) "
        "VALUES (:player_id, :challenge_id, :points, :solved_at);"));
    query.bindValue(QStringLiteral(":player_id"), playerId);
    query.bindValue(QStringLiteral(":challenge_id"), challengeId);
    query.bindValue(QStringLiteral(":points"), points);
    query.bindValue(QStringLiteral(":solved_at"), timestamp);

    if (!query.exec()) {
        setError(errorMessage,
                 QStringLiteral("Failed to record solve: %1").arg(query.lastError().text()));
        return RecordSolveStatus::Error;
    }
    return RecordSolveStatus::Saved;
}

bool DatabaseManager::hasSolve(qint64 playerId,
                               const QString &challengeId,
                               bool &solved,
                               QString *errorMessage) const
{
    solved = false;
    if (!ensureOpen(errorMessage)) {
        return false;
    }
    if (playerId <= 0 || challengeId.trimmed().isEmpty()) {
        setError(errorMessage, QStringLiteral("Invalid player id or challenge id."));
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "SELECT 1 FROM solves WHERE player_id = :player_id AND challenge_id = :challenge_id LIMIT 1;"));
    query.bindValue(QStringLiteral(":player_id"), playerId);
    query.bindValue(QStringLiteral(":challenge_id"), challengeId);

    if (!query.exec()) {
        setError(errorMessage,
                 QStringLiteral("Failed to check solve record: %1").arg(query.lastError().text()));
        return false;
    }

    solved = query.next();
    return true;
}

QList<DatabaseManager::SolveRecord> DatabaseManager::loadSolvesForPlayer(qint64 playerId,
                                                                         QString *errorMessage) const
{
    QList<SolveRecord> solves;
    if (!ensureOpen(errorMessage)) {
        return solves;
    }
    if (playerId <= 0) {
        setError(errorMessage, QStringLiteral("Invalid player id."));
        return solves;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "SELECT player_id, challenge_id, points, solved_at "
        "FROM solves WHERE player_id = :player_id ORDER BY solved_at ASC, challenge_id ASC;"));
    query.bindValue(QStringLiteral(":player_id"), playerId);

    if (!query.exec()) {
        setError(errorMessage,
                 QStringLiteral("Failed to load solves: %1").arg(query.lastError().text()));
        return solves;
    }

    while (query.next()) {
        SolveRecord rec;
        rec.playerId = query.value(0).toLongLong();
        rec.challengeId = query.value(1).toString();
        rec.points = query.value(2).toInt();
        rec.solvedAtMs = query.value(3).toLongLong();
        solves.append(rec);
    }
    return solves;
}

QList<DatabaseManager::ScoreboardEntry> DatabaseManager::loadScoreboard(QString *errorMessage) const
{
    QList<ScoreboardEntry> entries;
    if (!ensureOpen(errorMessage)) {
        return entries;
    }

    // Order by highest total points; break non-zero ties by earliest MAX(solved_at),
    // and break zero-point ties by created_at then player id.
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "SELECT p.id, "
        "       p.name, "
        "       COALESCE(SUM(s.points), 0) AS total_points, "
        "       COUNT(s.challenge_id) AS solved_count, "
        "       COALESCE(MAX(s.solved_at), 0) AS latest_solved_at, "
        "       p.created_at "
        "FROM players p "
        "LEFT JOIN solves s ON s.player_id = p.id "
        "GROUP BY p.id, p.name, p.created_at "
        "ORDER BY total_points DESC, "
        "         CASE WHEN total_points > 0 THEN latest_solved_at ELSE p.created_at END ASC, "
        "         p.created_at ASC, "
        "         p.id ASC;"));

    if (!query.exec()) {
        setError(errorMessage,
                 QStringLiteral("Failed to load scoreboard: %1").arg(query.lastError().text()));
        return entries;
    }

    while (query.next()) {
        ScoreboardEntry entry;
        entry.playerId = query.value(0).toLongLong();
        entry.playerName = query.value(1).toString();
        entry.totalPoints = query.value(2).toInt();
        entry.solvedCount = query.value(3).toInt();
        entry.latestSolvedAtMs = query.value(4).toLongLong();
        entry.createdAtMs = query.value(5).toLongLong();
        entries.append(entry);
    }
    return entries;
}
