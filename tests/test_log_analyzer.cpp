#include <QtTest/QtTest>

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>

#include "core/ChallengeLoader.h"
#include "core/DatabaseManager.h"
#include "core/GameManager.h"
#include "core/LogAnalyzer.h"

class TestLogAnalyzer : public QObject
{
    Q_OBJECT

private slots:
    void parseFiltersAndExactIpMatching();
    void failureCountsAndMalformedLines();
    void missingFileReturnsError();
    void chapter1GeneratedIsDeterministicAndSolvable();
};

void TestLogAnalyzer::parseFiltersAndExactIpMatching()
{
    const QString sample = QStringLiteral(
        "Oct 14 08:00:01 srv sshd[101]: Failed password for alice from 10.0.0.1 port 1001 ssh2\n"
        "Oct 14 08:00:02 srv sshd[102]: Failed password for bob from 10.0.0.10 port 1002 ssh2\n"
        "Oct 14 08:00:03 srv sshd[103]: Accepted password for alice from 10.0.0.1 port 1003 ssh2\n"
        "Oct 14 08:00:04 srv CRON[104]: pam_unix(cron:session): session opened for user root\n");

    LogAnalyzer analyzer;
    analyzer.loadFromText(sample);
    QCOMPARE(analyzer.lineCount(), 4);
    QCOMPARE(analyzer.malformedLineCount(), 0);

    // Exact full IPv4 filter must not match 10.0.0.10 when filtering for 10.0.0.1
    const auto ipExact = analyzer.filter({QString(), QStringLiteral("10.0.0.1"), LogAnalyzer::AuthStatus::All});
    QCOMPARE(ipExact.size(), 2);
    QCOMPARE(ipExact.at(0).lineNumber, 1);
    QCOMPARE(ipExact.at(1).lineNumber, 3);

    // Partial IP filter matches prefix
    const auto ipPartial = analyzer.filter({QString(), QStringLiteral("10.0.0."), LogAnalyzer::AuthStatus::All});
    QCOMPARE(ipPartial.size(), 3);

    // Status filter
    const auto failures = analyzer.filter({QString(), QString(), LogAnalyzer::AuthStatus::Failure});
    QCOMPARE(failures.size(), 2);
    const auto successes = analyzer.filter({QString(), QString(), LogAnalyzer::AuthStatus::Success});
    QCOMPARE(successes.size(), 1);
    QCOMPARE(successes.at(0).username, QStringLiteral("alice"));

    // Combined text + IP + status filter
    const auto combined = analyzer.filter(
        {QStringLiteral("alice"), QStringLiteral("10.0.0.1"), LogAnalyzer::AuthStatus::Failure});
    QCOMPARE(combined.size(), 1);
    QCOMPARE(combined.at(0).lineNumber, 1);
}

void TestLogAnalyzer::failureCountsAndMalformedLines()
{
    const QString sample = QStringLiteral(
        "Oct 14 08:01:00 srv sshd[1]: Failed password for root from 203.0.113.9 port 2000 ssh2\n"
        "Oct 14 08:01:01 srv sshd[2]: Failed password for admin from 203.0.113.9 port 2001 ssh2\n"
        "Oct 14 08:01:02 srv sshd[3]: Failed password for user from 198.51.100.5 port 2002 ssh2\n"
        "Oct 14 08:01:03 srv sshd[4]: Failed password for ghost from 999.0.0.1 port 2003 ssh2\n"
        "completely malformed line without syslog header\n"
        "\n"
        "Oct 14 08:01:05 srv sshd[5]: Accepted password for root from 203.0.113.9 port 2004 ssh2\n");

    LogAnalyzer analyzer;
    analyzer.loadFromText(sample);
    QCOMPARE(analyzer.lineCount(), 7);
    QCOMPARE(analyzer.malformedLineCount(), 1);

    const auto counts = analyzer.failedLoginCounts();
    QCOMPARE(counts.size(), 2);
    QCOMPARE(counts.at(0).ipAddress, QStringLiteral("203.0.113.9"));
    QCOMPARE(counts.at(0).failureCount, 2);
    QCOMPARE(counts.at(0).successCount, 1);
    QCOMPARE(counts.at(1).ipAddress, QStringLiteral("198.51.100.5"));
    QCOMPARE(counts.at(1).failureCount, 1);
    QCOMPARE(counts.at(1).successCount, 0);
}

void TestLogAnalyzer::missingFileReturnsError()
{
    LogAnalyzer analyzer;
    QString err;
    QVERIFY(!analyzer.loadFromFile(QStringLiteral("C:/definitely/nonexistent/auth.log"), &err));
    QVERIFY(!err.isEmpty());
}

void TestLogAnalyzer::chapter1GeneratedIsDeterministicAndSolvable()
{
    QTemporaryDir dir1;
    QTemporaryDir dir2;
    QVERIFY(dir1.isValid() && dir2.isValid());

    const QString generatorExe = QDir(QCoreApplication::applicationDirPath())
                                     .filePath(QStringLiteral("asset_generator"));

    auto runGenerator = [&](const QString &outDir) {
        QProcess proc;
        proc.start(generatorExe, {QStringLiteral("--out"), outDir});
        QVERIFY2(proc.waitForFinished(10000), qPrintable(proc.errorString()));
        QCOMPARE(proc.exitStatus(), QProcess::NormalExit);
        QCOMPARE(proc.exitCode(), 0);
    };

    runGenerator(dir1.path());
    runGenerator(dir2.path());

    // Deterministic output check
    for (const QString &rel : {QStringLiteral("ch1-recon/challenge.json"),
                               QStringLiteral("ch1-recon/auth.log")}) {
        QFile f1(QDir(dir1.path()).filePath(rel));
        QFile f2(QDir(dir2.path()).filePath(rel));
        QVERIFY(f1.open(QIODevice::ReadOnly));
        QVERIFY(f2.open(QIODevice::ReadOnly));
        QCOMPARE(f1.readAll(), f2.readAll());
    }

    const ChallengeLoader::LoadResult loaded = ChallengeLoader::loadFromDirectory(dir1.path());
    QVERIFY2(loaded.errors.isEmpty(), qPrintable(loaded.errors.join(QLatin1Char('\n'))));
    QVERIFY(!loaded.challenges.isEmpty());

    const Challenge *ch1Ptr = nullptr;
    for (const Challenge &ch : loaded.challenges) {
        if (ch.id() == QStringLiteral("ch1-recon")) {
            ch1Ptr = &ch;
            break;
        }
    }
    QVERIFY(ch1Ptr != nullptr);
    const Challenge &ch1 = *ch1Ptr;
    QCOMPARE(ch1.id(), QStringLiteral("ch1-recon"));
    QCOMPARE(ch1.points(), 100);
    QCOMPARE(ch1.files(), QStringList{QStringLiteral("auth.log")});

    LogAnalyzer analyzer;
    QString err;
    QVERIFY2(analyzer.loadFromFile(ch1.resolvedFilePath(QStringLiteral("auth.log")), &err),
             qPrintable(err));
    QVERIFY(analyzer.lineCount() >= 200);

    const auto failureCounts = analyzer.failedLoginCounts();
    QVERIFY(!failureCounts.isEmpty());
    const QString suspectIp = failureCounts.at(0).ipAddress;
    QVERIFY(failureCounts.at(0).failureCount > 10);
    for (int i = 1; i < failureCounts.size(); ++i) {
        QVERIFY(failureCounts.at(i).failureCount <= 3);
    }

    const auto suspectSuccesses = analyzer.filter(
        {QStringLiteral("backup_admin"), suspectIp, LogAnalyzer::AuthStatus::Success});
    QCOMPARE(suspectSuccesses.size(), 1);

    // Solve Chapter 1 using the discovered IP via GameManager
    QTemporaryDir dbDir;
    QVERIFY(dbDir.isValid());
    DatabaseManager db;
    QVERIFY(db.open(QDir(dbDir.path()).filePath(QStringLiteral("ch1.db"))));
    GameManager game(&db);
    QVERIFY(game.loadChallenges({dir1.path()}, false));
    QVERIFY(game.createAndSelectPlayer(QStringLiteral("Analyst")).ok);

    const QString discoveredFlag = QStringLiteral("FLAG{%1}").arg(suspectIp);
    const auto submit = game.submitFlag(QStringLiteral("ch1-recon"), discoveredFlag);
    QVERIFY(submit.ok);
    QVERIFY(submit.correct);
    QCOMPARE(submit.pointsAwarded, 100);
}

QTEST_MAIN(TestLogAnalyzer)
#include "test_log_analyzer.moc"
