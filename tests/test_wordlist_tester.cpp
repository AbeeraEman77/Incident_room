#include <QtTest/QtTest>

#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QProcess>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTimer>

#include "core/ChallengeLoader.h"
#include "core/DatabaseManager.h"
#include "core/FlagChecker.h"
#include "core/GameManager.h"
#include "core/WordlistTester.h"
#include "ui/ToolboxPanel.h"
#include "ui/WordlistTesterWidget.h"

namespace {

bool writeLinesFile(const QString &path, const QByteArray &content)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    return file.write(content) == content.size();
}

} // namespace

class TestWordlistTester : public QObject
{
    Q_OBJECT

private slots:
    void foundNotFoundEmptyAndInvalidInputs();
    void cancelAndUiStaysResponsive();
    void solveChapter4AndVerifyDeterminism();
};

void TestWordlistTester::foundNotFoundEmptyAndInvalidInputs()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString listPath = QDir(tempDir.path()).filePath(QStringLiteral("words.txt"));
    QVERIFY(writeLinesFile(listPath, QByteArrayLiteral("alpha\nbeta\ngamma\ndelta\n")));

    const QString gammaHash = FlagChecker::sha256Hex(QByteArrayLiteral("gamma"));
    const auto foundRes = WordlistTester::searchWordlistSync(listPath, gammaHash);
    QCOMPARE(foundRes.status, WordlistTester::Status::Found);
    QCOMPARE(foundRes.matchedPassword, QStringLiteral("gamma"));
    QCOMPARE(foundRes.testedCount, 3);
    QCOMPARE(foundRes.totalCount, 4);

    const QString missingHash = FlagChecker::sha256Hex(QByteArrayLiteral("omega"));
    const auto notFoundRes = WordlistTester::searchWordlistSync(listPath, missingHash);
    QCOMPARE(notFoundRes.status, WordlistTester::Status::NotFound);
    QVERIFY(notFoundRes.matchedPassword.isEmpty());
    QCOMPARE(notFoundRes.testedCount, 4);

    // Empty file and whitespace-only file
    const QString emptyPath = QDir(tempDir.path()).filePath(QStringLiteral("empty.txt"));
    QVERIFY(writeLinesFile(emptyPath, QByteArray()));
    const auto emptyRes = WordlistTester::searchWordlistSync(emptyPath, gammaHash);
    QCOMPARE(emptyRes.status, WordlistTester::Status::EmptyFile);
    QVERIFY(!emptyRes.errorMessage.isEmpty());

    const QString blankPath = QDir(tempDir.path()).filePath(QStringLiteral("blank.txt"));
    QVERIFY(writeLinesFile(blankPath, QByteArrayLiteral("\n\r\n\n")));
    const auto blankRes = WordlistTester::searchWordlistSync(blankPath, gammaHash);
    QCOMPARE(blankRes.status, WordlistTester::Status::EmptyFile);

    // Bad hash & missing file
    const auto badHashRes = WordlistTester::searchWordlistSync(listPath, QStringLiteral("1234"));
    QCOMPARE(badHashRes.status, WordlistTester::Status::Error);
    const auto noFileRes = WordlistTester::searchWordlistSync(
        QDir(tempDir.path()).filePath(QStringLiteral("missing.txt")), gammaHash);
    QCOMPARE(noFileRes.status, WordlistTester::Status::Error);
}

void TestWordlistTester::cancelAndUiStaysResponsive()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    // Create a large wordlist (~400,000 entries) so async search lasts long enough to verify responsiveness and cancel.
    const QString bigListPath = QDir(tempDir.path()).filePath(QStringLiteral("big_wordlist.txt"));
    {
        QFile file(bigListPath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        QByteArray chunk;
        chunk.reserve(400000 * 14);
        for (int i = 0; i < 400000; ++i) {
            chunk.append("candidate_");
            chunk.append(QByteArray::number(i));
            chunk.append('\n');
        }
        QCOMPARE(file.write(chunk), chunk.size());
    }

    WordlistTesterWidget widget;
    widget.show();
    widget.setWordlistPath(bigListPath);
    widget.setTargetHash(FlagChecker::sha256Hex(QByteArrayLiteral("definitely_not_present")));

    QSignalSpy finishedSpy(widget.tester(), &WordlistTester::searchFinished);
    QSignalSpy progressSpy(widget.tester(), &WordlistTester::progressChanged);

    int uiTimerTicks = 0;
    QTimer responsivenessTimer;
    responsivenessTimer.setInterval(5);
    connect(&responsivenessTimer, &QTimer::timeout, this, [&uiTimerTicks]() {
        ++uiTimerTicks;
    });
    responsivenessTimer.start();

    bool cancelTriggered = false;
    connect(widget.tester(), &WordlistTester::progressChanged, this, [&](int, int) {
        if (!cancelTriggered) {
            cancelTriggered = true;
            QTest::mouseClick(widget.cancelButton(), Qt::LeftButton);
        }
    });

    QTest::mouseClick(widget.startButton(), Qt::LeftButton);
    QVERIFY(finishedSpy.wait(10000));
    responsivenessTimer.stop();

    QVERIFY(uiTimerTicks > 0);
    QVERIFY(progressSpy.count() >= 1);
    QCOMPARE(finishedSpy.count(), 1);
    const auto result = finishedSpy.at(0).at(0).value<WordlistTester::Result>();
    QCOMPARE(result.status, WordlistTester::Status::Cancelled);
    QVERIFY(widget.startButton()->isEnabled());
    QVERIFY(!widget.cancelButton()->isEnabled());
    QVERIFY(widget.statusLabel()->text().contains(QStringLiteral("cancelled"), Qt::CaseInsensitive));
}

void TestWordlistTester::solveChapter4AndVerifyDeterminism()
{
    QTemporaryDir dirA;
    QTemporaryDir dirB;
    QVERIFY(dirA.isValid() && dirB.isValid());

    const QString chDirA = QDir(dirA.path()).filePath(QStringLiteral("challenges"));
    const QString chDirB = QDir(dirB.path()).filePath(QStringLiteral("challenges"));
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

    for (const QString &rel : {QStringLiteral("ch4-password/challenge.json"),
                               QStringLiteral("ch4-password/target_hash.txt"),
                               QStringLiteral("ch4-password/clue.txt"),
                               QStringLiteral("ch4-password/wordlist.txt")}) {
        QFile f1(QDir(chDirA).filePath(rel));
        QFile f2(QDir(chDirB).filePath(rel));
        QVERIFY(f1.open(QIODevice::ReadOnly));
        QVERIFY(f2.open(QIODevice::ReadOnly));
        QCOMPARE(f1.readAll(), f2.readAll());
    }

    DatabaseManager db;
    QVERIFY(db.open(QDir(dirA.path()).filePath(QStringLiteral("mod9.db"))));
    GameManager game(&db);
    QStringList loadErrors;
    QVERIFY2(game.loadDefaultChallenges(chDirA, &loadErrors),
             qPrintable(loadErrors.join(QLatin1Char('\n'))));
    QVERIFY(loadErrors.isEmpty());
    QVERIFY(game.createAndSelectPlayer(QStringLiteral("Analyst")).ok);

    // Unlock chapters 1..3 first
    QVERIFY(game.submitFlag(QStringLiteral("ch1-recon"), QStringLiteral("FLAG{203.0.113.45}")).correct);
    QVERIFY(game.submitFlag(QStringLiteral("ch2-decode"), QStringLiteral("FLAG{photo_holds_the_secret}")).correct);
    QVERIFY(game.submitFlag(QStringLiteral("ch3-hidden"), QStringLiteral("FLAG{hash_me_if_you_can}")).correct);
    QCOMPARE(game.challengeStatus(QStringLiteral("ch4-password")), GameManager::ChallengeStatus::Unlocked);

    const Challenge *ch4 = game.findChallenge(QStringLiteral("ch4-password"));
    QVERIFY(ch4 != nullptr);
    const QString hashPath = ch4->resolvedFilePath(QStringLiteral("target_hash.txt"));
    const QString wordlistPath = ch4->resolvedFilePath(QStringLiteral("wordlist.txt"));

    // Verify wordlist has ~200 entries (200 exact)
    QFile wlFile(wordlistPath);
    QVERIFY(wlFile.open(QIODevice::ReadOnly | QIODevice::Text));
    const QStringList wlLines = QString::fromUtf8(wlFile.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    QCOMPARE(wlLines.size(), 200);

    // Load both files via ToolboxPanel -> WordlistTesterWidget and solve asynchronously
    ToolboxPanel panel;
    QString err;
    QVERIFY2(panel.openFileInAppropriateTool(hashPath, &err), qPrintable(err));
    QVERIFY2(panel.openFileInAppropriateTool(wordlistPath, &err), qPrintable(err));

    WordlistTesterWidget *widget = panel.wordlistTesterWidget();
    QSignalSpy finishedSpy(widget->tester(), &WordlistTester::searchFinished);
    QVERIFY(widget->startSearch());
    QVERIFY(finishedSpy.wait(10000));

    const QString password = widget->resultOutput()->text();
    QVERIFY(!password.isEmpty());
    QCOMPARE(wlLines.count(password), 1);

    const auto submit = game.submitFlag(QStringLiteral("ch4-password"),
                                        QStringLiteral("FLAG{%1}").arg(password));
    QVERIFY(submit.ok && submit.correct);
    QCOMPARE(submit.pointsAwarded, 250);
}

QTEST_MAIN(TestWordlistTester)
#include "test_wordlist_tester.moc"
