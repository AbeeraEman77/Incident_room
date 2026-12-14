#include <QtTest/QtTest>

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QGroupBox>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTimer>

#include "core/FlagChecker.h"
#include "core/LogAnalyzer.h"
#include "ui/CaseMapScreen.h"
#include "ui/ChallengeScreen.h"
#include "ui/LogViewer.h"
#include "ui/MainWindow.h"
#include "ui/StartScreen.h"
#include "ui/ToolboxPanel.h"

namespace {

bool writeJsonFile(const QString &path, const QJsonObject &obj)
{
    const QFileInfo info(path);
    if (!QDir().mkpath(info.absolutePath())) {
        return false;
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    const QByteArray bytes = QJsonDocument(obj).toJson(QJsonDocument::Indented);
    return file.write(bytes) == bytes.size();
}

} // namespace

class TestUiChapter1 : public QObject
{
    Q_OBJECT

private slots:
    void createPlayerSolveChapter1UnlockChapter2AndRestart();
    void manageProfilesRenameAndDeleteInUi();
};

void TestUiChapter1::createPlayerSolveChapter1UnlockChapter2AndRestart()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString challengesDir = QDir(tempDir.path()).filePath(QStringLiteral("challenges"));
    const QString dbPath = QDir(tempDir.path()).filePath(QStringLiteral("ui_ch1.db"));

    // Generate Chapter 1 using asset_generator
    const QString generatorExe = QDir(QCoreApplication::applicationDirPath())
                                     .filePath(QStringLiteral("asset_generator"));
    QProcess genProc;
    genProc.start(generatorExe, {QStringLiteral("--out"), challengesDir});
    QVERIFY2(genProc.waitForFinished(10000), qPrintable(genProc.errorString()));
    QCOMPARE(genProc.exitCode(), 0);

    // Add a Chapter 2 stub challenge in the temp challenges directory to test unlock progression
    QJsonObject ch2Obj;
    ch2Obj.insert(QStringLiteral("schemaVersion"), 1);
    ch2Obj.insert(QStringLiteral("id"), QStringLiteral("ch2-placeholder"));
    ch2Obj.insert(QStringLiteral("title"), QStringLiteral("Chapter 2: Next Step"));
    ch2Obj.insert(QStringLiteral("type"), QStringLiteral("story"));
    ch2Obj.insert(QStringLiteral("order"), 2);
    ch2Obj.insert(QStringLiteral("story"), QStringLiteral("Follow-up story."));
    ch2Obj.insert(QStringLiteral("question"), QStringLiteral("Follow-up question."));
    ch2Obj.insert(QStringLiteral("flagFormat"), QStringLiteral("FLAG{...}"));
    ch2Obj.insert(QStringLiteral("flagHash"), FlagChecker::hashFlag(QStringLiteral("FLAG{next}")));
    ch2Obj.insert(QStringLiteral("points"), 150);
    ch2Obj.insert(QStringLiteral("hints"), QJsonArray{});
    ch2Obj.insert(QStringLiteral("files"), QJsonArray{});
    ch2Obj.insert(QStringLiteral("explanation"), QStringLiteral("Follow-up explanation."));
    QVERIFY(writeJsonFile(QDir(challengesDir).filePath(QStringLiteral("ch2-placeholder/challenge.json")), ch2Obj));

    {
        MainWindow window(dbPath, challengesDir);
        QVERIFY2(window.isInitialized(), qPrintable(window.initError()));
        window.show();

        QCOMPARE(window.activeScreen(), static_cast<QWidget *>(window.startScreen()));

        // Reject empty player name
        QTest::mouseClick(window.startScreen()->createButton(), Qt::LeftButton);
        QVERIFY(window.startScreen()->errorLabel()->isVisible());
        QCOMPARE(window.activeScreen(), static_cast<QWidget *>(window.startScreen()));

        // Create player
        window.startScreen()->nameInput()->setText(QStringLiteral("Detective01"));
        QTest::mouseClick(window.startScreen()->createButton(), Qt::LeftButton);

        QCOMPARE(window.activeScreen(), static_cast<QWidget *>(window.caseMapScreen()));
        QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch1-recon")),
                 QStringLiteral("Unlocked"));
        QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch2-placeholder")),
                 QStringLiteral("Locked"));

        QPushButton *openCh1 = window.caseMapScreen()->openButtonForChallenge(QStringLiteral("ch1-recon"));
        QPushButton *openCh2 = window.caseMapScreen()->openButtonForChallenge(QStringLiteral("ch2-placeholder"));
        QVERIFY(openCh1 != nullptr && openCh1->isEnabled());
        QVERIFY(openCh2 != nullptr && !openCh2->isEnabled());

        // Open Chapter 1
        QTest::mouseClick(openCh1, Qt::LeftButton);
        QCOMPARE(window.activeScreen(), static_cast<QWidget *>(window.challengeScreen()));
        QCOMPARE(window.challengeScreen()->currentChallengeId(), QStringLiteral("ch1-recon"));
        QVERIFY(!window.challengeScreen()->explanationGroup()->isVisible());

        // Open auth.log in the Log Viewer via ChallengeScreen
        QVERIFY(window.challengeScreen()->filesList()->count() == 1);
        QTest::mouseClick(window.challengeScreen()->openFileButton(), Qt::LeftButton);
        QVERIFY(window.toolboxPanel()->isVisible());

        LogViewer *logViewer = window.toolboxPanel()->logViewer();
        QVERIFY(logViewer->visibleLineCount() >= 200);
        const QString suspectIp = logViewer->topFailedIp();
        QCOMPARE(suspectIp, QStringLiteral("203.0.113.45"));

        // Verify UI filtering on LogViewer
        logViewer->setFilters(QStringLiteral("backup_admin"), suspectIp, LogAnalyzer::AuthStatus::Success);
        QCOMPARE(logViewer->visibleLineCount(), 1);

        // Submit wrong flag first
        window.challengeScreen()->flagInput()->setText(QStringLiteral("FLAG{198.51.100.1}"));
        QTest::mouseClick(window.challengeScreen()->submitButton(), Qt::LeftButton);
        QVERIFY(!window.challengeScreen()->explanationGroup()->isVisible());
        QVERIFY(window.challengeScreen()->feedbackLabel()->text().contains(QStringLiteral("Incorrect")));

        // Submit discovered flag
        window.challengeScreen()->flagInput()->setText(QStringLiteral("FLAG{%1}").arg(suspectIp));
        QTest::mouseClick(window.challengeScreen()->submitButton(), Qt::LeftButton);
        QVERIFY(window.challengeScreen()->explanationGroup()->isVisible());
        QVERIFY(window.challengeScreen()->feedbackLabel()->text().contains(QStringLiteral("100")));

        // Return to Case Map and verify Chapter 2 is now Unlocked
        QTest::mouseClick(window.challengeScreen()->backButton(), Qt::LeftButton);
        QCOMPARE(window.activeScreen(), static_cast<QWidget *>(window.caseMapScreen()));
        QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch1-recon")),
                 QStringLiteral("Solved"));
        QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch2-placeholder")),
                 QStringLiteral("Unlocked"));
        QVERIFY(window.caseMapScreen()->openButtonForChallenge(QStringLiteral("ch2-placeholder"))->isEnabled());
        QVERIFY(window.caseMapScreen()->playerSummaryLabel()->text().contains(QStringLiteral("100")));
    }

    // Restart simulation: new MainWindow reading the same SQLite database
    MainWindow restarted(dbPath, challengesDir);
    QVERIFY2(restarted.isInitialized(), qPrintable(restarted.initError()));
    restarted.show();

    QCOMPARE(restarted.activeScreen(), static_cast<QWidget *>(restarted.startScreen()));
    QCOMPARE(restarted.startScreen()->playersList()->count(), 1);
    restarted.startScreen()->playersList()->setCurrentRow(0);
    QTest::mouseClick(restarted.startScreen()->selectButton(), Qt::LeftButton);

    QCOMPARE(restarted.activeScreen(), static_cast<QWidget *>(restarted.caseMapScreen()));
    QCOMPARE(restarted.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch1-recon")),
             QStringLiteral("Solved"));
    QCOMPARE(restarted.caseMapScreen()->statusTextForChallenge(QStringLiteral("ch2-placeholder")),
             QStringLiteral("Unlocked"));
    QVERIFY(restarted.caseMapScreen()->playerSummaryLabel()->text().contains(QStringLiteral("100")));
}

void TestUiChapter1::manageProfilesRenameAndDeleteInUi()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString challengesDir = QDir(tempDir.path()).filePath(QStringLiteral("challenges"));
    const QString dbPath = QDir(tempDir.path()).filePath(QStringLiteral("ui_profiles.db"));
    QVERIFY(QDir().mkpath(challengesDir));

    {
        MainWindow window(dbPath, challengesDir);
        QVERIFY2(window.isInitialized(), qPrintable(window.initError()));
        window.show();

        StartScreen *start = window.startScreen();
        QVERIFY(!start->selectButton()->isEnabled());
        QVERIFY(!start->renameButton()->isEnabled());
        QVERIFY(!start->deleteButton()->isEnabled());

        // Create two analyst profiles and return to Start screen
        start->nameInput()->setText(QStringLiteral("AnalystA"));
        QTest::mouseClick(start->createButton(), Qt::LeftButton);
        QCOMPARE(window.activeScreen(), static_cast<QWidget *>(window.caseMapScreen()));
        QTest::mouseClick(window.caseMapScreen()->switchPlayerButton(), Qt::LeftButton);
        QCOMPARE(window.activeScreen(), static_cast<QWidget *>(start));

        start->nameInput()->setText(QStringLiteral("AnalystB"));
        QTest::mouseClick(start->createButton(), Qt::LeftButton);
        QTest::mouseClick(window.caseMapScreen()->switchPlayerButton(), Qt::LeftButton);

        QCOMPARE(start->playersList()->count(), 2);
        start->playersList()->setCurrentRow(0);
        QVERIFY(start->selectButton()->isEnabled());
        QVERIFY(start->renameButton()->isEnabled());
        QVERIFY(start->deleteButton()->isEnabled());

        // Rename AnalystA -> AnalystA_Renamed via modal QInputDialog
        QTimer::singleShot(0, &window, []() {
            if (auto *dlg = qobject_cast<QInputDialog *>(QApplication::activeModalWidget())) {
                dlg->setTextValue(QStringLiteral("AnalystA_Renamed"));
                dlg->accept();
            }
        });
        QTest::mouseClick(start->renameButton(), Qt::LeftButton);
        QVERIFY(start->playersList()->item(0)->text().startsWith(QStringLiteral("AnalystA_Renamed")));

        // Cancel delete when choosing No
        start->playersList()->setCurrentRow(0);
        QTimer::singleShot(0, &window, []() {
            if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
                if (QAbstractButton *noBtn = box->button(QMessageBox::No)) {
                    noBtn->click();
                }
            }
        });
        QTest::mouseClick(start->deleteButton(), Qt::LeftButton);
        QCOMPARE(start->playersList()->count(), 2);

        // Confirm delete when choosing Yes
        start->playersList()->setCurrentRow(0);
        QTimer::singleShot(0, &window, []() {
            if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
                if (QAbstractButton *yesBtn = box->button(QMessageBox::Yes)) {
                    yesBtn->click();
                }
            }
        });
        QTest::mouseClick(start->deleteButton(), Qt::LeftButton);
        QCOMPARE(start->playersList()->count(), 1);
        QVERIFY(start->playersList()->item(0)->text().startsWith(QStringLiteral("AnalystB")));
    }

    // Verify deletion persists across restart
    MainWindow restarted(dbPath, challengesDir);
    QVERIFY2(restarted.isInitialized(), qPrintable(restarted.initError()));
    QCOMPARE(restarted.startScreen()->playersList()->count(), 1);
    QVERIFY(restarted.startScreen()->playersList()->item(0)->text().startsWith(QStringLiteral("AnalystB")));
}

QTEST_MAIN(TestUiChapter1)
#include "test_ui_chapter1.moc"
