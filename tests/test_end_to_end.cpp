#include <QtTest/QtTest>

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QProcess>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>

#include "core/LogAnalyzer.h"
#include "core/WordlistTester.h"
#include "ui/CaseMapScreen.h"
#include "ui/ChallengeScreen.h"
#include "ui/DecoderWidget.h"
#include "ui/LogViewer.h"
#include "ui/MainWindow.h"
#include "ui/ScoreboardScreen.h"
#include "ui/StartScreen.h"
#include "ui/StegoExtractorWidget.h"
#include "ui/ToolboxPanel.h"
#include "ui/WordlistTesterWidget.h"

class TestEndToEnd : public QObject
{
    Q_OBJECT

private slots:
    void playAllFiveChaptersRestartAndDamagedChallenge();
};

void TestEndToEnd::playAllFiveChaptersRestartAndDamagedChallenge()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString challengesDir = QDir(tempDir.path()).filePath(QStringLiteral("challenges"));
    const QString dbPath = QDir(tempDir.path()).filePath(QStringLiteral("e2e.db"));

    const QString generatorExe = QDir(QCoreApplication::applicationDirPath())
                                     .filePath(QStringLiteral("asset_generator"));
    QProcess genProc;
    genProc.start(generatorExe, {QStringLiteral("--out"), challengesDir});
    QVERIFY2(genProc.waitForFinished(10000), qPrintable(genProc.errorString()));
    QCOMPARE(genProc.exitCode(), 0);

    // 1. Full 5-chapter playthrough for a new player
    {
        MainWindow window(dbPath, challengesDir);
        QVERIFY2(window.isInitialized(), qPrintable(window.initError()));
        window.show();

        window.startScreen()->nameInput()->setText(QStringLiteral("FinalPlayer"));
        QTest::mouseClick(window.startScreen()->createButton(), Qt::LeftButton);
        QCOMPARE(window.activeScreen(), static_cast<QWidget *>(window.caseMapScreen()));

        QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch1-recon")), QStringLiteral("Unlocked"));
        QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch2-decode")), QStringLiteral("Locked"));
        QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch3-hidden")), QStringLiteral("Locked"));
        QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch4-password")), QStringLiteral("Locked"));
        QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch5-report")), QStringLiteral("Locked"));

        // Chapter 1: Log Viewer
        QTest::mouseClick(window.caseMapScreen()->openButtonForChallenge(QStringLiteral("ch1-recon")), Qt::LeftButton);
        QTest::mouseClick(window.challengeScreen()->openFileButton(), Qt::LeftButton);
        const QString attackerIp = window.toolboxPanel()->logViewer()->topFailedIp();
        QCOMPARE(attackerIp, QStringLiteral("203.0.113.45"));
        window.challengeScreen()->flagInput()->setText(QStringLiteral("FLAG{%1}").arg(attackerIp));
        QTest::mouseClick(window.challengeScreen()->submitButton(), Qt::LeftButton);
        QVERIFY(window.challengeScreen()->explanationGroup()->isVisible());
        QTest::mouseClick(window.challengeScreen()->backButton(), Qt::LeftButton);

        // Chapter 2: Decoder
        QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch2-decode")), QStringLiteral("Unlocked"));
        QTest::mouseClick(window.caseMapScreen()->openButtonForChallenge(QStringLiteral("ch2-decode")), Qt::LeftButton);
        window.challengeScreen()->filesList()->setCurrentRow(1); // intercepted.txt
        QTest::mouseClick(window.challengeScreen()->openFileButton(), Qt::LeftButton);
        DecoderWidget *dec = window.toolboxPanel()->decoderWidget();
        dec->selectOperation(DecoderWidget::Operation::Base64Decode);
        QVERIFY(dec->runStep());
        dec->useOutputAsInput();
        dec->selectOperation(DecoderWidget::Operation::XorWithKey);
        dec->setXorKey(QStringLiteral("nightowl"));
        QVERIFY(dec->runStep());
        dec->useOutputAsInput();
        dec->selectOperation(DecoderWidget::Operation::CaesarDecode);
        dec->setCaesarShift(3);
        QVERIFY(dec->runStep());
        window.challengeScreen()->flagInput()->setText(QString::fromUtf8(dec->outputBytes()));
        QTest::mouseClick(window.challengeScreen()->submitButton(), Qt::LeftButton);
        QVERIFY(window.challengeScreen()->explanationGroup()->isVisible());
        QTest::mouseClick(window.challengeScreen()->backButton(), Qt::LeftButton);

        // Chapter 3: Stego Extractor
        QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch3-hidden")), QStringLiteral("Unlocked"));
        QTest::mouseClick(window.caseMapScreen()->openButtonForChallenge(QStringLiteral("ch3-hidden")), Qt::LeftButton);
        QTest::mouseClick(window.challengeScreen()->openFileButton(), Qt::LeftButton);
        QApplication::processEvents();
        StegoExtractorWidget *stego = window.toolboxPanel()->stegoExtractorWidget();
        QVERIFY(stego->extractButton()->isEnabled());
        QTest::mouseClick(stego->extractButton(), Qt::LeftButton);
        QCOMPARE(stego->extractedText(), QStringLiteral("FLAG{hash_me_if_you_can}"));
        window.challengeScreen()->flagInput()->setText(stego->extractedText());
        QTest::mouseClick(window.challengeScreen()->submitButton(), Qt::LeftButton);
        QVERIFY(window.challengeScreen()->explanationGroup()->isVisible());
        QTest::mouseClick(window.challengeScreen()->backButton(), Qt::LeftButton);

        // Chapter 4: Wordlist Tester
        QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch4-password")), QStringLiteral("Unlocked"));
        QTest::mouseClick(window.caseMapScreen()->openButtonForChallenge(QStringLiteral("ch4-password")), Qt::LeftButton);
        window.challengeScreen()->filesList()->setCurrentRow(1); // target_hash.txt
        QTest::mouseClick(window.challengeScreen()->openFileButton(), Qt::LeftButton);
        window.challengeScreen()->filesList()->setCurrentRow(2); // wordlist.txt
        QTest::mouseClick(window.challengeScreen()->openFileButton(), Qt::LeftButton);
        QApplication::processEvents();
        WordlistTesterWidget *wl = window.toolboxPanel()->wordlistTesterWidget();
        QSignalSpy wlSpy(wl->tester(), &WordlistTester::searchFinished);
        QTest::mouseClick(wl->startButton(), Qt::LeftButton);
        QVERIFY(wlSpy.wait(10000));
        QCOMPARE(wl->resultOutput()->text(), QStringLiteral("bruno2019"));
        window.challengeScreen()->flagInput()->setText(
            QStringLiteral("FLAG{%1}").arg(wl->resultOutput()->text()));
        QTest::mouseClick(window.challengeScreen()->submitButton(), Qt::LeftButton);
        QVERIFY(window.challengeScreen()->explanationGroup()->isVisible());
        QTest::mouseClick(window.challengeScreen()->backButton(), Qt::LeftButton);

        // Chapter 5: Combined Log Analysis
        QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch5-report")), QStringLiteral("Unlocked"));
        QTest::mouseClick(window.caseMapScreen()->openButtonForChallenge(QStringLiteral("ch5-report")), Qt::LeftButton);
        window.challengeScreen()->filesList()->setCurrentRow(1); // file_transfer.log
        QTest::mouseClick(window.challengeScreen()->openFileButton(), Qt::LeftButton);
        window.toolboxPanel()->logViewer()->setFilters(
            QStringLiteral("payroll.csv"), attackerIp, LogAnalyzer::AuthStatus::All);
        QCOMPARE(window.toolboxPanel()->logViewer()->visibleLineCount(), 1);
        window.challengeScreen()->flagInput()->setText(
            QStringLiteral("FLAG{backup_admin_bruteforce_payroll.csv}"));
        QTest::mouseClick(window.challengeScreen()->submitButton(), Qt::LeftButton);
        QVERIFY(window.challengeScreen()->explanationGroup()->isVisible());
        QTest::mouseClick(window.challengeScreen()->backButton(), Qt::LeftButton);

        QVERIFY(window.caseMapScreen()->playerSummaryLabel()->text().contains(QStringLiteral("1000")));
        QTest::mouseClick(window.caseMapScreen()->scoreboardButton(), Qt::LeftButton);
        QCOMPARE(window.scoreboardScreen()->playerNameAtRow(0), QStringLiteral("FinalPlayer"));
        QCOMPARE(window.scoreboardScreen()->pointsAtRow(0), 1000);
    }

    // 2. Restart test: reload database and verify all 5 chapters remain solved & score = 1000
    {
        MainWindow restarted(dbPath, challengesDir);
        QVERIFY2(restarted.isInitialized(), qPrintable(restarted.initError()));
        restarted.show();

        QCOMPARE(restarted.startScreen()->playersList()->count(), 1);
        restarted.startScreen()->playersList()->setCurrentRow(0);
        QTest::mouseClick(restarted.startScreen()->selectButton(), Qt::LeftButton);

        QCOMPARE(restarted.activeScreen(), static_cast<QWidget *>(restarted.caseMapScreen()));
        QCOMPARE(restarted.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch1-recon")), QStringLiteral("Solved"));
        QCOMPARE(restarted.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch2-decode")), QStringLiteral("Solved"));
        QCOMPARE(restarted.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch3-hidden")), QStringLiteral("Solved"));
        QCOMPARE(restarted.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch4-password")), QStringLiteral("Solved"));
        QCOMPARE(restarted.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch5-report")), QStringLiteral("Solved"));
        QVERIFY(restarted.caseMapScreen()->playerSummaryLabel()->text().contains(QStringLiteral("1000")));
    }

    // 3. Damaged-challenge test: add malformed challenge folder; app must not crash and valid challenges must load
    const QString brokenDir = QDir(challengesDir).filePath(QStringLiteral("zz-damaged"));
    QVERIFY(QDir().mkpath(brokenDir));
    {
        QFile brokenFile(QDir(brokenDir).filePath(QStringLiteral("challenge.json")));
        QVERIFY(brokenFile.open(QIODevice::WriteOnly));
        brokenFile.write("{ broken json");
    }

    MainWindow damagedWindow(dbPath, challengesDir);
    QVERIFY2(damagedWindow.isInitialized(), qPrintable(damagedWindow.initError()));
    damagedWindow.show();

    damagedWindow.startScreen()->playersList()->setCurrentRow(0);
    QTest::mouseClick(damagedWindow.startScreen()->selectButton(), Qt::LeftButton);
    QCOMPARE(damagedWindow.activeScreen(), static_cast<QWidget *>(damagedWindow.caseMapScreen()));
    QVERIFY(damagedWindow.caseMapScreen()->loadWarningLabel()->isVisible());
    QVERIFY(damagedWindow.caseMapScreen()->loadWarningLabel()->text().contains(QStringLiteral("zz-damaged")));
    QCOMPARE(damagedWindow.gameManager()->challenges().size(), 7);
    QCOMPARE(damagedWindow.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch1-recon")), QStringLiteral("Solved"));
    QCOMPARE(damagedWindow.caseMapScreen()->statusTextForChallenge(QStringLiteral("practice-1")), QStringLiteral("Unlocked"));
}

QTEST_MAIN(TestEndToEnd)
#include "test_end_to_end.moc"
