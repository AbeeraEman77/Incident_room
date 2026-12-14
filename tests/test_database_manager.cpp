#include <QtTest/QtTest>

#include <QDir>
#include <QTemporaryDir>

#include "core/DatabaseManager.h"

class TestDatabaseManager : public QObject
{
    Q_OBJECT

private slots:
    void createSaveAndReloadAcrossRestart();
    void rejectDuplicatePlayer();
    void rejectDoubleSolveAndPreserveOriginal();
    void scoreboardOrderingAndTieBreaking();
    void renameAndDeletePlayerCascades();
    void rejectBadInputsAndClosedDatabase();
};

void TestDatabaseManager::createSaveAndReloadAcrossRestart()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString dbPath = QDir(tempDir.path()).filePath(QStringLiteral("test_game.db"));

    qint64 playerId = -1;
    {
        DatabaseManager db;
        QString err;
        QVERIFY2(db.open(dbPath, &err), qPrintable(err));
        QVERIFY(db.isOpen());

        const auto created = db.createPlayer(QStringLiteral("  Alice  "), 1000);
        QVERIFY2(created.ok, qPrintable(created.errorMessage));
        QCOMPARE(created.player.name, QStringLiteral("Alice"));
        QCOMPARE(created.player.createdAtMs, 1000);
        playerId = created.player.id;
        QVERIFY(playerId > 0);

        DatabaseManager::ProgressRecord prog{playerId, QStringLiteral("ch1-recon"),
                                             QStringLiteral("unlocked"), 1, 2, 2000};
        QVERIFY2(db.saveProgress(prog, &err), qPrintable(err));

        // Update existing progress row via upsert
        prog.status = QStringLiteral("solved");
        prog.attempts = 3;
        QVERIFY2(db.saveProgress(prog, &err), qPrintable(err));

        const auto solveStatus = db.recordSolve(playerId, QStringLiteral("ch1-recon"), 80, 3500, &err);
        QCOMPARE(solveStatus, DatabaseManager::RecordSolveStatus::Saved);
    }

    // Reload from disk using a fresh DatabaseManager instance
    DatabaseManager reloaded;
    QString err;
    QVERIFY2(reloaded.open(dbPath, &err), qPrintable(err));

    const auto fetched = reloaded.getPlayerByName(QStringLiteral("Alice"));
    QVERIFY2(fetched.ok, qPrintable(fetched.errorMessage));
    QCOMPARE(fetched.player.id, playerId);
    QCOMPARE(fetched.player.createdAtMs, 1000);

    DatabaseManager::ProgressRecord loadedProg;
    bool found = false;
    QVERIFY2(reloaded.loadProgress(playerId, QStringLiteral("ch1-recon"), loadedProg, found, &err),
             qPrintable(err));
    QVERIFY(found);
    QCOMPARE(loadedProg.status, QStringLiteral("solved"));
    QCOMPARE(loadedProg.hintsUsed, 1);
    QCOMPARE(loadedProg.attempts, 3);
    QCOMPARE(loadedProg.startedAtMs, 2000);

    const auto solves = reloaded.loadSolvesForPlayer(playerId, &err);
    QVERIFY2(err.isEmpty(), qPrintable(err));
    QCOMPARE(solves.size(), 1);
    QCOMPARE(solves.at(0).challengeId, QStringLiteral("ch1-recon"));
    QCOMPARE(solves.at(0).points, 80);
    QCOMPARE(solves.at(0).solvedAtMs, 3500);
}

void TestDatabaseManager::rejectDuplicatePlayer()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString dbPath = QDir(tempDir.path()).filePath(QStringLiteral("dup_player.db"));

    DatabaseManager db;
    QString err;
    QVERIFY2(db.open(dbPath, &err), qPrintable(err));

    const auto first = db.createPlayer(QStringLiteral("Analyst1"));
    QVERIFY(first.ok);

    const auto dup = db.createPlayer(QStringLiteral("  Analyst1 "));
    QVERIFY(!dup.ok);
    QVERIFY(!dup.errorMessage.isEmpty());

    const auto players = db.listPlayers(&err);
    QCOMPARE(players.size(), 1);
}

void TestDatabaseManager::rejectDoubleSolveAndPreserveOriginal()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString dbPath = QDir(tempDir.path()).filePath(QStringLiteral("double_solve.db"));

    DatabaseManager db;
    QString err;
    QVERIFY2(db.open(dbPath, &err), qPrintable(err));

    const auto player = db.createPlayer(QStringLiteral("Bob"));
    QVERIFY(player.ok);

    const auto firstSolve =
        db.recordSolve(player.player.id, QStringLiteral("ch1-recon"), 100, 5000, &err);
    QCOMPARE(firstSolve, DatabaseManager::RecordSolveStatus::Saved);

    const auto secondSolve =
        db.recordSolve(player.player.id, QStringLiteral("ch1-recon"), 60, 9000, &err);
    QCOMPARE(secondSolve, DatabaseManager::RecordSolveStatus::DuplicateSolve);
    QVERIFY(!err.isEmpty());

    const auto solves = db.loadSolvesForPlayer(player.player.id);
    QCOMPARE(solves.size(), 1);
    QCOMPARE(solves.at(0).points, 100);
    QCOMPARE(solves.at(0).solvedAtMs, 5000);
}

void TestDatabaseManager::scoreboardOrderingAndTieBreaking()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString dbPath = QDir(tempDir.path()).filePath(QStringLiteral("scoreboard.db"));

    DatabaseManager db;
    QString err;
    QVERIFY2(db.open(dbPath, &err), qPrintable(err));

    const auto p1 = db.createPlayer(QStringLiteral("ZeroLater"), 300);
    const auto p2 = db.createPlayer(QStringLiteral("ZeroEarlierId2"), 100);
    const auto p3 = db.createPlayer(QStringLiteral("ZeroEarlierId3"), 100);
    const auto p4 = db.createPlayer(QStringLiteral("TieSlow"), 50);
    const auto p5 = db.createPlayer(QStringLiteral("TieFast"), 200);
    const auto p6 = db.createPlayer(QStringLiteral("Leader"), 400);
    QVERIFY(p1.ok && p2.ok && p3.ok && p4.ok && p5.ok && p6.ok);

    // Leader: 250 pts
    QCOMPARE(db.recordSolve(p6.player.id, QStringLiteral("ch1"), 100, 1000),
             DatabaseManager::RecordSolveStatus::Saved);
    QCOMPARE(db.recordSolve(p6.player.id, QStringLiteral("ch2"), 150, 2000),
             DatabaseManager::RecordSolveStatus::Saved);

    // TieFast: 150 pts total, MAX(solved_at) = 1500
    QCOMPARE(db.recordSolve(p5.player.id, QStringLiteral("ch1"), 100, 1200),
             DatabaseManager::RecordSolveStatus::Saved);
    QCOMPARE(db.recordSolve(p5.player.id, QStringLiteral("practice-1"), 50, 1500),
             DatabaseManager::RecordSolveStatus::Saved);

    // TieSlow: 150 pts total, MAX(solved_at) = 1800
    QCOMPARE(db.recordSolve(p4.player.id, QStringLiteral("ch2"), 150, 1800),
             DatabaseManager::RecordSolveStatus::Saved);

    const auto board = db.loadScoreboard(&err);
    QVERIFY2(err.isEmpty(), qPrintable(err));
    QCOMPARE(board.size(), 6);

    QCOMPARE(board.at(0).playerName, QStringLiteral("Leader"));
    QCOMPARE(board.at(0).totalPoints, 250);
    QCOMPARE(board.at(1).playerName, QStringLiteral("TieFast"));
    QCOMPARE(board.at(1).totalPoints, 150);
    QCOMPARE(board.at(2).playerName, QStringLiteral("TieSlow"));
    QCOMPARE(board.at(2).totalPoints, 150);
    QCOMPARE(board.at(3).playerName, QStringLiteral("ZeroEarlierId2"));
    QCOMPARE(board.at(3).totalPoints, 0);
    QCOMPARE(board.at(4).playerName, QStringLiteral("ZeroEarlierId3"));
    QCOMPARE(board.at(4).totalPoints, 0);
    QCOMPARE(board.at(5).playerName, QStringLiteral("ZeroLater"));
    QCOMPARE(board.at(5).totalPoints, 0);
}

void TestDatabaseManager::renameAndDeletePlayerCascades()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString dbPath = QDir(tempDir.path()).filePath(QStringLiteral("manage_players.db"));

    DatabaseManager db;
    QString err;
    QVERIFY2(db.open(dbPath, &err), qPrintable(err));

    const auto alice = db.createPlayer(QStringLiteral("Alice"), 100);
    const auto bob = db.createPlayer(QStringLiteral("Bob"), 200);
    QVERIFY(alice.ok && bob.ok);

    QVERIFY(db.saveProgress({alice.player.id, QStringLiteral("ch1-recon"),
                             QStringLiteral("solved"), 0, 1, 300}, &err));
    QCOMPARE(db.recordSolve(alice.player.id, QStringLiteral("ch1-recon"), 100, 400, &err),
             DatabaseManager::RecordSolveStatus::Saved);
    QCOMPARE(db.recordSolve(bob.player.id, QStringLiteral("ch1-recon"), 100, 500, &err),
             DatabaseManager::RecordSolveStatus::Saved);

    // Reject duplicate / empty / missing rename
    QVERIFY(!db.renamePlayer(alice.player.id, QStringLiteral("   ")).ok);
    QVERIFY(!db.renamePlayer(alice.player.id, QStringLiteral("Bob")).ok);
    QVERIFY(!db.renamePlayer(9999, QStringLiteral("Ghost")).ok);

    // Rename Alice -> AliceUpdated
    const auto renamed = db.renamePlayer(alice.player.id, QStringLiteral("  AliceUpdated  "));
    QVERIFY2(renamed.ok, qPrintable(renamed.errorMessage));
    QCOMPARE(renamed.player.name, QStringLiteral("AliceUpdated"));

    const auto boardAfterRename = db.loadScoreboard(&err);
    QCOMPARE(boardAfterRename.size(), 2);
    QCOMPARE(boardAfterRename.at(0).playerName, QStringLiteral("AliceUpdated"));

    // Delete AliceUpdated and verify cascading cleanup while Bob remains
    QVERIFY2(db.deletePlayer(alice.player.id, &err), qPrintable(err));
    QVERIFY(!db.getPlayerById(alice.player.id).ok);

    DatabaseManager::ProgressRecord loadedProg;
    bool found = true;
    QVERIFY(db.loadProgress(alice.player.id, QStringLiteral("ch1-recon"), loadedProg, found, &err));
    QVERIFY(!found);
    QVERIFY(db.loadSolvesForPlayer(alice.player.id, &err).isEmpty());

    const auto remainingPlayers = db.listPlayers(&err);
    QCOMPARE(remainingPlayers.size(), 1);
    QCOMPARE(remainingPlayers.at(0).name, QStringLiteral("Bob"));
    QCOMPARE(db.loadSolvesForPlayer(bob.player.id, &err).size(), 1);

    // Reject deleting non-existent or invalid id
    QVERIFY(!db.deletePlayer(alice.player.id, &err));
    QVERIFY(!err.isEmpty());
    QVERIFY(!db.deletePlayer(0, &err));
}

void TestDatabaseManager::rejectBadInputsAndClosedDatabase()
{
    DatabaseManager db;
    QString err;
    QVERIFY(!db.isOpen());
    QVERIFY(!db.createPlayer(QStringLiteral("Alice")).ok);
    QVERIFY(!db.saveProgress({1, QStringLiteral("ch1"), QStringLiteral("unlocked"), 0, 0, 0}, &err));
    QVERIFY(!err.isEmpty());
    QCOMPARE(db.recordSolve(1, QStringLiteral("ch1"), 10, 100, &err),
             DatabaseManager::RecordSolveStatus::Error);

    QVERIFY(!db.open(QStringLiteral("   "), &err));

    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    QVERIFY2(db.open(QDir(tempDir.path()).filePath(QStringLiteral("bad_inputs.db")), &err),
             qPrintable(err));

    QVERIFY(!db.createPlayer(QStringLiteral("   ")).ok);
    QVERIFY(!db.getPlayerById(9999).ok);
    QVERIFY(!db.getPlayerByName(QStringLiteral("Missing")).ok);

    const auto validPlayer = db.createPlayer(QStringLiteral("ValidUser"));
    QVERIFY(validPlayer.ok);

    // Foreign key and validation checks
    QVERIFY(!db.saveProgress({9999, QStringLiteral("ch1"), QStringLiteral("unlocked"), 0, 0, 0}, &err));
    QVERIFY(!db.saveProgress({validPlayer.player.id, QString(), QStringLiteral("unlocked"), 0, 0, 0}, &err));
    QVERIFY(!db.saveProgress({validPlayer.player.id, QStringLiteral("ch1"), QStringLiteral("unlocked"), -1, 0, 0}, &err));
    QCOMPARE(db.recordSolve(validPlayer.player.id, QStringLiteral("ch1"), -5, 100, &err),
             DatabaseManager::RecordSolveStatus::Error);
    QCOMPARE(db.recordSolve(9999, QStringLiteral("ch1"), 50, 100, &err),
             DatabaseManager::RecordSolveStatus::Error);
}

QTEST_MAIN(TestDatabaseManager)
#include "test_database_manager.moc"
