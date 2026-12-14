#include <QtTest/QtTest>

#include <QDir>
#include <QTemporaryDir>

#include "core/Challenge.h"
#include "core/DatabaseManager.h"
#include "core/FlagChecker.h"
#include "core/GameManager.h"
#include "core/ScoreManager.h"

namespace {

Challenge makeChallenge(const QString &id,
                        Challenge::Type type,
                        int order,
                        int points,
                        const QString &plainFlag,
                        const QStringList &hints = {QStringLiteral("H1"), QStringLiteral("H2")})
{
    Challenge ch;
    ch.setSchemaVersion(1);
    ch.setId(id);
    ch.setTitle(id);
    ch.setType(type);
    ch.setOrder(order);
    ch.setStory(QStringLiteral("Story for %1").arg(id));
    ch.setQuestion(QStringLiteral("Question for %1").arg(id));
    ch.setFlagFormat(QStringLiteral("FLAG{...}"));
    ch.setFlagHash(FlagChecker::hashFlag(plainFlag));
    ch.setPoints(points);
    ch.setHints(hints);
    ch.setExplanation(QStringLiteral("Explanation for %1").arg(id));
    return ch;
}

} // namespace

class TestGameScore : public QObject
{
    Q_OBJECT

private slots:
    void unlockOrderAndMissingChapterProtection();
    void hintCostsIntegerDivisionAndRepeatSafety();
    void scoringOnceAndWrongAttempts();
    void timerPersistenceWithoutScorePenalty();
    void scoreboardRankingAndTieBreaking();
};

void TestGameScore::unlockOrderAndMissingChapterProtection()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    DatabaseManager db;
    QVERIFY(db.open(QDir(tempDir.path()).filePath(QStringLiteral("unlock.db"))));

    GameManager game(&db);
    game.setChallenges({
        makeChallenge(QStringLiteral("ch1"), Challenge::Type::Story, 1, 100, QStringLiteral("FLAG{one}")),
        makeChallenge(QStringLiteral("ch2"), Challenge::Type::Story, 2, 150, QStringLiteral("FLAG{two}")),
        makeChallenge(QStringLiteral("ch3"), Challenge::Type::Story, 3, 200, QStringLiteral("FLAG{three}")),
        makeChallenge(QStringLiteral("pr1"), Challenge::Type::Practice, 1, 50, QStringLiteral("FLAG{p1}")),
    });

    QVERIFY(game.createAndSelectPlayer(QStringLiteral("Alice"), 1000).ok);

    QCOMPARE(game.challengeStatus(QStringLiteral("ch1")), GameManager::ChallengeStatus::Unlocked);
    QCOMPARE(game.challengeStatus(QStringLiteral("ch2")), GameManager::ChallengeStatus::Locked);
    QCOMPARE(game.challengeStatus(QStringLiteral("ch3")), GameManager::ChallengeStatus::Locked);
    QCOMPARE(game.challengeStatus(QStringLiteral("pr1")), GameManager::ChallengeStatus::Unlocked);

    const auto openLocked = game.openChallenge(QStringLiteral("ch2"), 2000);
    QVERIFY(!openLocked.ok);

    const auto lockedSubmit = game.submitFlag(QStringLiteral("ch2"), QStringLiteral("FLAG{two}"), 2000);
    QVERIFY(!lockedSubmit.ok);

    // Solving practice does not unlock chapter 2
    const auto solvePractice = game.submitFlag(QStringLiteral("pr1"), QStringLiteral("FLAG{p1}"), 2500);
    QVERIFY(solvePractice.ok && solvePractice.correct);
    QCOMPARE(game.challengeStatus(QStringLiteral("ch2")), GameManager::ChallengeStatus::Locked);

    // Solving ch1 unlocks ch2 only
    const auto solveCh1 = game.submitFlag(QStringLiteral("ch1"), QStringLiteral("FLAG{one}"), 3000);
    QVERIFY(solveCh1.ok && solveCh1.correct);
    QCOMPARE(game.challengeStatus(QStringLiteral("ch1")), GameManager::ChallengeStatus::Solved);
    QCOMPARE(game.challengeStatus(QStringLiteral("ch2")), GameManager::ChallengeStatus::Unlocked);
    QCOMPARE(game.challengeStatus(QStringLiteral("ch3")), GameManager::ChallengeStatus::Locked);

    // If ch2 is missing (damaged challenge), ch3 must stay locked
    GameManager damagedGame(&db);
    damagedGame.setChallenges({
        makeChallenge(QStringLiteral("ch1"), Challenge::Type::Story, 1, 100, QStringLiteral("FLAG{one}")),
        makeChallenge(QStringLiteral("ch3"), Challenge::Type::Story, 3, 200, QStringLiteral("FLAG{three}")),
    });
    QVERIFY(damagedGame.selectPlayerByName(QStringLiteral("Alice")).ok);
    QCOMPARE(damagedGame.challengeStatus(QStringLiteral("ch3")), GameManager::ChallengeStatus::Locked);
}

void TestGameScore::hintCostsIntegerDivisionAndRepeatSafety()
{
    QCOMPARE(ScoreManager::hintCost(100), 20);
    QCOMPARE(ScoreManager::hintCost(150), 30);
    QCOMPARE(ScoreManager::hintCost(50), 10);
    QCOMPARE(ScoreManager::hintCost(12), 2);
    QCOMPARE(ScoreManager::calculatePoints(12, 2), 8);
    QCOMPARE(ScoreManager::calculatePoints(100, 3), 40);
    QCOMPARE(ScoreManager::calculatePoints(100, 10), 0);

    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    DatabaseManager db;
    QVERIFY(db.open(QDir(tempDir.path()).filePath(QStringLiteral("hints.db"))));

    GameManager game(&db);
    game.setChallenges({
        makeChallenge(QStringLiteral("ch1"), Challenge::Type::Story, 1, 100, QStringLiteral("FLAG{one}"),
                      {QStringLiteral("First hint"), QStringLiteral("Second hint"), QStringLiteral("Third hint")}),
    });
    QVERIFY(game.createAndSelectPlayer(QStringLiteral("Bob"), 1000).ok);

    // Out-of-order hint rejected
    const auto skipHint = game.revealHint(QStringLiteral("ch1"), 1);
    QVERIFY(!skipHint.ok);
    QCOMPARE(game.availablePointsForChallenge(QStringLiteral("ch1")), 100);

    // Reveal hint 0 -> costs 20
    const auto h0 = game.revealHint(QStringLiteral("ch1"), 0);
    QVERIFY(h0.ok && h0.newlyRevealed);
    QCOMPARE(h0.hintText, QStringLiteral("First hint"));
    QCOMPARE(h0.hintsUsed, 1);
    QCOMPARE(h0.availablePoints, 80);

    // Reveal hint 0 again -> costs nothing
    const auto h0Again = game.revealHint(QStringLiteral("ch1"), 0);
    QVERIFY(h0Again.ok);
    QVERIFY(!h0Again.newlyRevealed);
    QCOMPARE(h0Again.hintsUsed, 1);
    QCOMPARE(h0Again.availablePoints, 80);

    // Reveal hint 1 -> costs another 20 (available 60)
    const auto h1 = game.revealHint(QStringLiteral("ch1"), 1);
    QVERIFY(h1.ok && h1.newlyRevealed);
    QCOMPARE(h1.hintsUsed, 2);
    QCOMPARE(h1.availablePoints, 60);

    // Invalid hint index rejected
    QVERIFY(!game.revealHint(QStringLiteral("ch1"), 3).ok);
    QVERIFY(!game.revealHint(QStringLiteral("ch1"), -1).ok);

    const auto solve = game.submitFlag(QStringLiteral("ch1"), QStringLiteral("FLAG{one}"), 5000);
    QVERIFY(solve.ok && solve.correct);
    QCOMPARE(solve.pointsAwarded, 60);
    QCOMPARE(game.currentPlayerTotalPoints(), 60);
}

void TestGameScore::scoringOnceAndWrongAttempts()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    DatabaseManager db;
    QVERIFY(db.open(QDir(tempDir.path()).filePath(QStringLiteral("score_once.db"))));

    GameManager game(&db);
    game.setChallenges({
        makeChallenge(QStringLiteral("ch1"), Challenge::Type::Story, 1, 100, QStringLiteral("FLAG{one}")),
    });
    QVERIFY(game.createAndSelectPlayer(QStringLiteral("Cara"), 1000).ok);

    // Wrong flags increment attempts but cost 0 points
    const auto wrong1 = game.submitFlag(QStringLiteral("ch1"), QStringLiteral("FLAG{nope1}"), 2000);
    QVERIFY(wrong1.ok && !wrong1.correct);
    QCOMPARE(wrong1.attempts, 1);
    QCOMPARE(game.availablePointsForChallenge(QStringLiteral("ch1")), 100);

    const auto wrong2 = game.submitFlag(QStringLiteral("ch1"), QStringLiteral("FLAG{nope2}"), 3000);
    QVERIFY(wrong2.ok && !wrong2.correct);
    QCOMPARE(wrong2.attempts, 2);

    // Empty / non-FLAG input rejected with clear message and does not increment attempts
    const auto badFmt = game.submitFlag(QStringLiteral("ch1"), QStringLiteral("nope"), 3500);
    QVERIFY(!badFmt.ok);
    QCOMPARE(game.attemptsForChallenge(QStringLiteral("ch1")), 2);

    // First solve awards 100 points
    const auto firstSolve = game.submitFlag(QStringLiteral("ch1"), QStringLiteral("FLAG{one}"), 4000);
    QVERIFY(firstSolve.ok && firstSolve.correct && !firstSolve.alreadySolved);
    QCOMPARE(firstSolve.pointsAwarded, 100);
    QCOMPARE(firstSolve.attempts, 3);
    QCOMPARE(game.currentPlayerTotalPoints(), 100);

    // Second solve awards 0 points and does not change total
    const auto secondSolve = game.submitFlag(QStringLiteral("ch1"), QStringLiteral("FLAG{one}"), 6000);
    QVERIFY(secondSolve.ok && secondSolve.correct && secondSolve.alreadySolved);
    QCOMPARE(secondSolve.pointsAwarded, 0);
    QCOMPARE(game.currentPlayerTotalPoints(), 100);
}

void TestGameScore::timerPersistenceWithoutScorePenalty()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString dbPath = QDir(tempDir.path()).filePath(QStringLiteral("timer.db"));

    {
        DatabaseManager db;
        QVERIFY(db.open(dbPath));
        GameManager game(&db);
        game.setChallenges({
            makeChallenge(QStringLiteral("ch1"), Challenge::Type::Story, 1, 100, QStringLiteral("FLAG{one}")),
        });
        QVERIFY(game.createAndSelectPlayer(QStringLiteral("Dan"), 1000).ok);

        const auto open1 = game.openChallenge(QStringLiteral("ch1"), 10000);
        QVERIFY(open1.ok);
        QCOMPARE(open1.elapsedSeconds, 0);

        // Re-opening later keeps initial started_at
        const auto open2 = game.openChallenge(QStringLiteral("ch1"), 25000);
        QVERIFY(open2.ok);
        QCOMPARE(open2.elapsedSeconds, 15);
    }

    // Restart with fresh DatabaseManager + GameManager
    DatabaseManager db2;
    QVERIFY(db2.open(dbPath));
    GameManager game2(&db2);
    game2.setChallenges({
        makeChallenge(QStringLiteral("ch1"), Challenge::Type::Story, 1, 100, QStringLiteral("FLAG{one}")),
    });
    QVERIFY(game2.selectPlayerByName(QStringLiteral("Dan")).ok);

    QCOMPARE(game2.elapsedSecondsForChallenge(QStringLiteral("ch1"), 40000), 30);

    const auto solve = game2.submitFlag(QStringLiteral("ch1"), QStringLiteral("FLAG{one}"), 52000);
    QVERIFY(solve.ok && solve.correct);
    QCOMPARE(solve.elapsedSeconds, 42);
    QCOMPARE(solve.pointsAwarded, 100);
    // Elapsed seconds after solve remains fixed at solve time
    QCOMPARE(game2.elapsedSecondsForChallenge(QStringLiteral("ch1"), 999000), 42);
}

void TestGameScore::scoreboardRankingAndTieBreaking()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    DatabaseManager db;
    QVERIFY(db.open(QDir(tempDir.path()).filePath(QStringLiteral("rank.db"))));

    GameManager game(&db);
    game.setChallenges({
        makeChallenge(QStringLiteral("ch1"), Challenge::Type::Story, 1, 100, QStringLiteral("FLAG{one}")),
        makeChallenge(QStringLiteral("pr1"), Challenge::Type::Practice, 1, 50, QStringLiteral("FLAG{p1}")),
    });

    QVERIFY(game.createAndSelectPlayer(QStringLiteral("Zero2"), 500).ok);
    QVERIFY(game.createAndSelectPlayer(QStringLiteral("Zero1"), 200).ok);

    QVERIFY(game.createAndSelectPlayer(QStringLiteral("Slow"), 100).ok);
    QVERIFY(game.openChallenge(QStringLiteral("ch1"), 1000).ok);
    QVERIFY(game.submitFlag(QStringLiteral("ch1"), QStringLiteral("FLAG{one}"), 9000).correct);

    QVERIFY(game.createAndSelectPlayer(QStringLiteral("Fast"), 300).ok);
    QVERIFY(game.openChallenge(QStringLiteral("ch1"), 1000).ok);
    QVERIFY(game.submitFlag(QStringLiteral("ch1"), QStringLiteral("FLAG{one}"), 4000).correct);

    QVERIFY(game.createAndSelectPlayer(QStringLiteral("Top"), 400).ok);
    QVERIFY(game.openChallenge(QStringLiteral("ch1"), 1000).ok);
    QVERIFY(game.submitFlag(QStringLiteral("ch1"), QStringLiteral("FLAG{one}"), 5000).correct);
    QVERIFY(game.openChallenge(QStringLiteral("pr1"), 5000).ok);
    QVERIFY(game.submitFlag(QStringLiteral("pr1"), QStringLiteral("FLAG{p1}"), 6000).correct);

    const auto board = game.scoreboard();
    QCOMPARE(board.size(), 5);
    QCOMPARE(board.at(0).playerName, QStringLiteral("Top"));
    QCOMPARE(board.at(0).totalPoints, 150);
    QCOMPARE(board.at(1).playerName, QStringLiteral("Fast"));
    QCOMPARE(board.at(1).totalPoints, 100);
    QCOMPARE(board.at(2).playerName, QStringLiteral("Slow"));
    QCOMPARE(board.at(2).totalPoints, 100);
    QCOMPARE(board.at(3).playerName, QStringLiteral("Zero1"));
    QCOMPARE(board.at(4).playerName, QStringLiteral("Zero2"));
}

QTEST_MAIN(TestGameScore)
#include "test_game_score.moc"
