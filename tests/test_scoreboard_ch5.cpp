#include <QtTest/QtTest>

#include <QDir>
#include <QFile>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QProcess>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>

#include "core/DatabaseManager.h"
#include "core/GameManager.h"
#include "core/LogAnalyzer.h"
#include "ui/CaseMapScreen.h"
#include "ui/ChallengeScreen.h"
#include "ui/LogViewer.h"
#include "ui/MainWindow.h"
#include "ui/ScoreboardScreen.h"
#include "ui/StartScreen.h"
#include "ui/ToolboxPanel.h"

class TestScoreboardCh5 : public QObject
{
    Q_OBJECT

private slots:
    void solveChapter5AndCheckScoreboardRankingAndTies();
};

void TestScoreboardCh5::solveChapter5AndCheckScoreboardRankingAndTies()
{
    QTemporaryDir tempDirA;
    QTemporaryDir tempDirB;
    QVERIFY(tempDirA.isValid() && tempDirB.isValid());

    const QString chDirA = QDir(tempDirA.path()).filePath(QStringLiteral("challenges"));
    const QString chDirB = QDir(tempDirB.path()).filePath(QStringLiteral("challenges"));
    const QString generatorExe = QDir(QCoreApplication::applicationDirPath())
                                     .filePath(QStringLiteral("asset_generator"));

    auto runGen = [&](const QString &outDir) {
        QProcess proc;
        proc.start(generatorExe, {QStringLiteral("--out"), outDir});
        QVERIFY2(proc.waitForFinished(10000), qPrintable(proc.errorString()));
        QCOMPARE(proc.exitCode(), 0);
    };
    runGen(chDirA);
    runGen(chDirB);

    // Determinism check for Chapter 5 files
    for (const QString &rel : {QStringLiteral("ch5-report/challenge.json"),
                               QStringLiteral("ch5-report/auth.log"),
                               QStringLiteral("ch5-report/file_transfer.log")}) {
        QFile f1(QDir(chDirA).filePath(rel));
        QFile f2(QDir(chDirB).filePath(rel));
        QVERIFY(f1.open(QIODevice::ReadOnly));
        QVERIFY(f2.open(QIODevice::ReadOnly));
        QCOMPARE(f1.readAll(), f2.readAll());
    }

    const QString dbPath = QDir(tempDirA.path()).filePath(QStringLiteral("ch5_board.db"));
    {
        DatabaseManager seedDb;
        QVERIFY(seedDb.open(dbPath));
        GameManager seedGame(&seedDb);
        QVERIFY(seedGame.loadDefaultChallenges(chDirA));

        // Seed zero-point players and tied 50-point players with explicit timestamps
        QVERIFY(seedGame.createAndSelectPlayer(QStringLiteral("ZeroLater"), 5000).ok);
        QVERIFY(seedGame.createAndSelectPlayer(QStringLiteral("ZeroEarlier"), 2000).ok);

        QVERIFY(seedGame.createAndSelectPlayer(QStringLiteral("TieSlow"), 1000).ok);
        QVERIFY(seedGame.submitFlag(QStringLiteral("practice-1"), QStringLiteral("FLAG{warm_up}"), 9000).correct);

        QVERIFY(seedGame.createAndSelectPlayer(QStringLiteral("TieFast"), 3000).ok);
        QVERIFY(seedGame.submitFlag(QStringLiteral("practice-1"), QStringLiteral("FLAG{warm_up}"), 4000).correct);

        // Investigator solves Chapters 1-4 so Chapter 5 is unlocked
        QVERIFY(seedGame.createAndSelectPlayer(QStringLiteral("Investigator"), 6000).ok);
        QVERIFY(seedGame.submitFlag(QStringLiteral("ch1-recon"), QStringLiteral("FLAG{203.0.113.45}"), 6100).correct);
        QVERIFY(seedGame.submitFlag(QStringLiteral("ch2-decode"), QStringLiteral("FLAG{photo_holds_the_secret}"), 6200).correct);
        QVERIFY(seedGame.submitFlag(QStringLiteral("ch3-hidden"), QStringLiteral("FLAG{hash_me_if_you_can}"), 6300).correct);
        QVERIFY(seedGame.submitFlag(QStringLiteral("ch4-password"), QStringLiteral("FLAG{bruno2019}"), 6400).correct);
    }

    MainWindow window(dbPath, chDirA);
    QVERIFY2(window.isInitialized(), qPrintable(window.initError()));
    window.show();

    // Select Investigator from StartScreen
    int invRow = -1;
    for (int i = 0; i < window.startScreen()->playersList()->count(); ++i) {
        if (window.startScreen()->playersList()->item(i)->text().startsWith(QStringLiteral("Investigator"))) {
            invRow = i;
            break;
        }
    }
    QVERIFY(invRow >= 0);
    window.startScreen()->playersList()->setCurrentRow(invRow);
    QTest::mouseClick(window.startScreen()->selectButton(), Qt::LeftButton);

    QCOMPARE(window.activeScreen(), static_cast<QWidget *>(window.caseMapScreen()));
    QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch5-report")),
             QStringLiteral("Unlocked"));

    // Open Chapter 5 and inspect file_transfer.log in LogViewer
    QPushButton *openCh5 = window.caseMapScreen()->openButtonForChallenge(QStringLiteral("ch5-report"));
    QVERIFY(openCh5 != nullptr && openCh5->isEnabled());
    QTest::mouseClick(openCh5, Qt::LeftButton);
    QCOMPARE(window.activeScreen(), static_cast<QWidget *>(window.challengeScreen()));
    QCOMPARE(window.challengeScreen()->filesList()->count(), 2);

    window.challengeScreen()->filesList()->setCurrentRow(1);
    QTest::mouseClick(window.challengeScreen()->openFileButton(), Qt::LeftButton);
    QVERIFY(window.toolboxPanel()->isVisible());
    window.toolboxPanel()->logViewer()->setFilters(
        QStringLiteral("DOWNLOAD"), QStringLiteral("203.0.113.45"), LogAnalyzer::AuthStatus::All);
    QCOMPARE(window.toolboxPanel()->logViewer()->visibleLineCount(), 1);

    // Submit Chapter 5 flag
    window.challengeScreen()->flagInput()->setText(
        QStringLiteral("FLAG{backup_admin_bruteforce_payroll.csv}"));
    QTest::mouseClick(window.challengeScreen()->submitButton(), Qt::LeftButton);
    QVERIFY(window.challengeScreen()->explanationGroup()->isVisible());
    QVERIFY(window.challengeScreen()->feedbackLabel()->text().contains(QStringLiteral("300")));

    // Return to CaseMap and open Scoreboard
    QTest::mouseClick(window.challengeScreen()->backButton(), Qt::LeftButton);
    QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch5-report")),
             QStringLiteral("Solved"));
    QTest::mouseClick(window.caseMapScreen()->scoreboardButton(), Qt::LeftButton);
    QCOMPARE(window.activeScreen(), static_cast<QWidget *>(window.scoreboardScreen()));

    ScoreboardScreen *board = window.scoreboardScreen();
    QCOMPARE(board->rowCount(), 5);
    QCOMPARE(board->playerNameAtRow(0), QStringLiteral("Investigator"));
    QCOMPARE(board->pointsAtRow(0), 1000);
    QCOMPARE(board->playerNameAtRow(1), QStringLiteral("TieFast"));
    QCOMPARE(board->pointsAtRow(1), 50);
    QCOMPARE(board->playerNameAtRow(2), QStringLiteral("TieSlow"));
    QCOMPARE(board->pointsAtRow(2), 50);
    QCOMPARE(board->playerNameAtRow(3), QStringLiteral("ZeroEarlier"));
    QCOMPARE(board->pointsAtRow(3), 0);
    QCOMPARE(board->playerNameAtRow(4), QStringLiteral("ZeroLater"));
    QCOMPARE(board->pointsAtRow(4), 0);

    // Back button returns to Case Map
    QTest::mouseClick(board->backButton(), Qt::LeftButton);
    QCOMPARE(window.activeScreen(), static_cast<QWidget *>(window.caseMapScreen()));
}

QTEST_MAIN(TestScoreboardCh5)
#include "test_scoreboard_ch5.moc"
