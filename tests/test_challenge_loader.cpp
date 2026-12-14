#include <QtTest/QtTest>

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>

#include "core/ChallengeLoader.h"
#include "core/FlagChecker.h"

namespace {

QJsonObject makeValidChallengeJson(const QString &id, const QString &fileName = QStringLiteral("evidence.txt"))
{
    QJsonObject obj;
    obj.insert(QStringLiteral("schemaVersion"), 1);
    obj.insert(QStringLiteral("id"), id);
    obj.insert(QStringLiteral("title"), QStringLiteral("Sample Challenge"));
    obj.insert(QStringLiteral("type"), QStringLiteral("story"));
    obj.insert(QStringLiteral("order"), 1);
    obj.insert(QStringLiteral("story"), QStringLiteral("An incident occurred on server-01."));
    obj.insert(QStringLiteral("question"), QStringLiteral("Find the sample token."));
    obj.insert(QStringLiteral("flagFormat"), QStringLiteral("FLAG{...}"));
    obj.insert(QStringLiteral("flagHash"), FlagChecker::hashFlag(QStringLiteral("FLAG{sample_ok}")));
    obj.insert(QStringLiteral("points"), 100);
    obj.insert(QStringLiteral("hints"), QJsonArray{QStringLiteral("Check the file.")});
    obj.insert(QStringLiteral("files"), fileName.isEmpty() ? QJsonArray{} : QJsonArray{fileName});
    obj.insert(QStringLiteral("explanation"), QStringLiteral("Sample explanation."));
    return obj;
}

bool writeTextFile(const QString &path, const QByteArray &content)
{
    const QFileInfo info(path);
    if (!QDir().mkpath(info.absolutePath())) {
        return false;
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    return file.write(content) == content.size();
}

bool writeChallengeDir(const QString &rootDir,
                       const QString &folderName,
                       const QJsonObject &json,
                       const QStringList &filesToCreate = {QStringLiteral("evidence.txt")})
{
    const QString chDir = QDir(rootDir).filePath(folderName);
    if (!QDir().mkpath(chDir)) {
        return false;
    }
    for (const QString &rel : filesToCreate) {
        if (!writeTextFile(QDir(chDir).filePath(rel), QByteArrayLiteral("sample data\n"))) {
            return false;
        }
    }
    return writeTextFile(QDir(chDir).filePath(QStringLiteral("challenge.json")),
                         QJsonDocument(json).toJson(QJsonDocument::Indented));
}

} // namespace

class TestChallengeLoader : public QObject
{
    Q_OBJECT

private slots:
    void loadValidStoryAndPracticeChallenges();
    void rejectMissingRequiredFields_data();
    void rejectMissingRequiredFields();
    void rejectWrongTypedAndInvalidFields();
    void rejectUnsafeAndMissingFiles();
    void rejectMalformedJsonAndNonObject();
    void rejectDuplicateIdsAndIsolateBadChallenges();
};

void TestChallengeLoader::loadValidStoryAndPracticeChallenges()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    QJsonObject storyObj = makeValidChallengeJson(QStringLiteral("ch1-sample"), QStringLiteral("logs/auth.log"));
    storyObj.insert(QStringLiteral("hints"), QJsonArray{
        QStringLiteral("Hint 1"), QStringLiteral("Hint 2"), QStringLiteral("Hint 3")
    });
    QVERIFY(writeChallengeDir(tempDir.path(), QStringLiteral("ch1-sample"), storyObj,
                              {QStringLiteral("logs/auth.log")}));

    QJsonObject practiceObj = makeValidChallengeJson(QStringLiteral("practice-sample"), QString());
    practiceObj.insert(QStringLiteral("type"), QStringLiteral("practice"));
    practiceObj.insert(QStringLiteral("order"), 1);
    practiceObj.insert(QStringLiteral("points"), 50);
    practiceObj.insert(QStringLiteral("hints"), QJsonArray{});
    QVERIFY(writeChallengeDir(tempDir.path(), QStringLiteral("practice-sample"), practiceObj, {}));

    const ChallengeLoader::LoadResult result = ChallengeLoader::loadFromDirectory(tempDir.path());
    QVERIFY2(result.errors.isEmpty(), qPrintable(result.errors.join(QLatin1Char('\n'))));
    QCOMPARE(result.challenges.size(), 2);

    const Challenge &ch1 = result.challenges.at(0);
    QCOMPARE(ch1.id(), QStringLiteral("ch1-sample"));
    QVERIFY(ch1.isStory());
    QCOMPARE(ch1.order(), 1);
    QCOMPARE(ch1.points(), 100);
    QCOMPARE(ch1.hints().size(), 3);
    QCOMPARE(ch1.files(), QStringList{QStringLiteral("logs/auth.log")});
    QVERIFY(QFileInfo::exists(ch1.resolvedFilePath(QStringLiteral("logs/auth.log"))));
    QCOMPARE(ch1.resolvedFilePaths().size(), 1);

    const Challenge &pr = result.challenges.at(1);
    QCOMPARE(pr.id(), QStringLiteral("practice-sample"));
    QVERIFY(pr.isPractice());
    QVERIFY(pr.hints().isEmpty());
    QVERIFY(pr.files().isEmpty());
}

void TestChallengeLoader::rejectMissingRequiredFields_data()
{
    QTest::addColumn<QString>("fieldName");

    const QStringList fields = {
        QStringLiteral("schemaVersion"),
        QStringLiteral("id"),
        QStringLiteral("title"),
        QStringLiteral("type"),
        QStringLiteral("order"),
        QStringLiteral("story"),
        QStringLiteral("question"),
        QStringLiteral("flagFormat"),
        QStringLiteral("flagHash"),
        QStringLiteral("points"),
        QStringLiteral("hints"),
        QStringLiteral("files"),
        QStringLiteral("explanation")
    };
    for (const QString &field : fields) {
        QTest::newRow(qPrintable(field)) << field;
    }
}

void TestChallengeLoader::rejectMissingRequiredFields()
{
    QFETCH(QString, fieldName);

    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    QJsonObject obj = makeValidChallengeJson(QStringLiteral("missing-test"));
    obj.remove(fieldName);
    QVERIFY(writeChallengeDir(tempDir.path(), QStringLiteral("missing-test"), obj));

    const QString jsonPath = QDir(tempDir.path()).filePath(QStringLiteral("missing-test/challenge.json"));
    const ChallengeLoader::SingleLoadResult res = ChallengeLoader::loadChallengeFile(jsonPath);
    QVERIFY(!res.ok);
    QVERIFY(res.errorMessage.contains(QStringLiteral("challenge.json")));
    QVERIFY(res.errorMessage.contains(fieldName));
}

void TestChallengeLoader::rejectWrongTypedAndInvalidFields()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    auto expectFieldRejected = [&](const QString &name, const QString &fieldName, const QJsonValue &badValue) {
        QJsonObject obj = makeValidChallengeJson(name);
        obj.insert(fieldName, badValue);
        QVERIFY(writeChallengeDir(tempDir.path(), name, obj));

        const QString jsonPath = QDir(tempDir.path()).filePath(name + QStringLiteral("/challenge.json"));
        const auto res = ChallengeLoader::loadChallengeFile(jsonPath);
        QVERIFY2(!res.ok, qPrintable(name));
        QVERIFY2(res.errorMessage.contains(QStringLiteral("challenge.json")), qPrintable(res.errorMessage));
        QVERIFY2(res.errorMessage.contains(fieldName), qPrintable(res.errorMessage));
    };

    expectFieldRejected(QStringLiteral("bad-schema-ver"), QStringLiteral("schemaVersion"), 2);
    expectFieldRejected(QStringLiteral("bad-schema-float"), QStringLiteral("schemaVersion"), 1.5);
    expectFieldRejected(QStringLiteral("bad-schema-str"), QStringLiteral("schemaVersion"), QStringLiteral("1"));
    expectFieldRejected(QStringLiteral("bad-id-empty"), QStringLiteral("id"), QStringLiteral("   "));
    expectFieldRejected(QStringLiteral("bad-id-type"), QStringLiteral("id"), 42);
    expectFieldRejected(QStringLiteral("bad-type-val"), QStringLiteral("type"), QStringLiteral("bonus"));
    expectFieldRejected(QStringLiteral("bad-order-float"), QStringLiteral("order"), 2.25);
    expectFieldRejected(QStringLiteral("bad-order-str"), QStringLiteral("order"), QStringLiteral("1"));
    expectFieldRejected(QStringLiteral("bad-hash-short"), QStringLiteral("flagHash"), QStringLiteral("deadbeef"));
    expectFieldRejected(QStringLiteral("bad-hash-char"), QStringLiteral("flagHash"), QString(64, QLatin1Char('g')));
    expectFieldRejected(QStringLiteral("bad-points-zero"), QStringLiteral("points"), 0);
    expectFieldRejected(QStringLiteral("bad-points-neg"), QStringLiteral("points"), -50);
    expectFieldRejected(QStringLiteral("bad-points-float"), QStringLiteral("points"), 10.5);
    expectFieldRejected(QStringLiteral("bad-hints-type"), QStringLiteral("hints"), QStringLiteral("single"));
    expectFieldRejected(QStringLiteral("bad-hints-4"), QStringLiteral("hints"),
                        QJsonArray{QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c"), QStringLiteral("d")});
    expectFieldRejected(QStringLiteral("bad-hints-elem"), QStringLiteral("hints"), QJsonArray{123});
    expectFieldRejected(QStringLiteral("bad-files-type"), QStringLiteral("files"), QStringLiteral("evidence.txt"));
    expectFieldRejected(QStringLiteral("bad-files-elem"), QStringLiteral("files"), QJsonArray{99});
}

void TestChallengeLoader::rejectUnsafeAndMissingFiles()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    auto expectFileRejected = [&](const QString &name, const QString &badPath) {
        QJsonObject obj = makeValidChallengeJson(name, badPath);
        QVERIFY(writeChallengeDir(tempDir.path(), name, obj, {}));
        const QString jsonPath = QDir(tempDir.path()).filePath(name + QStringLiteral("/challenge.json"));
        const auto res = ChallengeLoader::loadChallengeFile(jsonPath);
        QVERIFY2(!res.ok, qPrintable(name));
        QVERIFY2(res.errorMessage.contains(QStringLiteral("challenge.json")), qPrintable(res.errorMessage));
        QVERIFY2(res.errorMessage.contains(QStringLiteral("files")), qPrintable(res.errorMessage));
    };

    expectFileRejected(QStringLiteral("abs-unix"), QStringLiteral("/etc/passwd"));
    expectFileRejected(QStringLiteral("abs-win"), QStringLiteral("C:/Windows/win.ini"));
    expectFileRejected(QStringLiteral("abs-unc"), QStringLiteral("\\\\server\\share\\file.txt"));
    expectFileRejected(QStringLiteral("traversal-parent"), QStringLiteral("../outside.txt"));
    expectFileRejected(QStringLiteral("traversal-nested"), QStringLiteral("sub/../../outside.txt"));
    expectFileRejected(QStringLiteral("missing-file"), QStringLiteral("does_not_exist.log"));
}

void TestChallengeLoader::rejectMalformedJsonAndNonObject()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString brokenJson = QDir(tempDir.path()).filePath(QStringLiteral("broken/challenge.json"));
    QVERIFY(writeTextFile(brokenJson, QByteArrayLiteral("{ not valid json")));
    const auto brokenRes = ChallengeLoader::loadChallengeFile(brokenJson);
    QVERIFY(!brokenRes.ok);
    QVERIFY(brokenRes.errorMessage.contains(QStringLiteral("challenge.json")));

    const QString arrayJson = QDir(tempDir.path()).filePath(QStringLiteral("arr/challenge.json"));
    QVERIFY(writeTextFile(arrayJson, QByteArrayLiteral("[1, 2, 3]")));
    const auto arrRes = ChallengeLoader::loadChallengeFile(arrayJson);
    QVERIFY(!arrRes.ok);
    QVERIFY(arrRes.errorMessage.contains(QStringLiteral("challenge.json")));
}

void TestChallengeLoader::rejectDuplicateIdsAndIsolateBadChallenges()
{
    QTemporaryDir dirA;
    QTemporaryDir dirB;
    QVERIFY(dirA.isValid());
    QVERIFY(dirB.isValid());

    QJsonObject ch1 = makeValidChallengeJson(QStringLiteral("ch1-first"));
    ch1.insert(QStringLiteral("order"), 2);
    QVERIFY(writeChallengeDir(dirA.path(), QStringLiteral("01-first"), ch1));

    QJsonObject badCh = makeValidChallengeJson(QStringLiteral("bad-one"));
    badCh.insert(QStringLiteral("points"), -5);
    QVERIFY(writeChallengeDir(dirA.path(), QStringLiteral("02-bad"), badCh));

    QVERIFY(QDir(dirA.path()).mkpath(QStringLiteral("03-no-json")));

    QJsonObject dupSameDir = makeValidChallengeJson(QStringLiteral("ch1-first"));
    QVERIFY(writeChallengeDir(dirA.path(), QStringLiteral("04-dup"), dupSameDir));

    QJsonObject ch2 = makeValidChallengeJson(QStringLiteral("ch2-second"));
    ch2.insert(QStringLiteral("order"), 1);
    QVERIFY(writeChallengeDir(dirA.path(), QStringLiteral("05-second"), ch2));

    // Duplicate across second directory (simulating built-in vs custom editor directory)
    QJsonObject dupSecondDir = makeValidChallengeJson(QStringLiteral("ch1-first"));
    dupSecondDir.insert(QStringLiteral("type"), QStringLiteral("practice"));
    QVERIFY(writeChallengeDir(dirB.path(), QStringLiteral("custom-dup"), dupSecondDir));

    QJsonObject validPractice = makeValidChallengeJson(QStringLiteral("custom-valid"));
    validPractice.insert(QStringLiteral("type"), QStringLiteral("practice"));
    QVERIFY(writeChallengeDir(dirB.path(), QStringLiteral("custom-valid"), validPractice));

    const ChallengeLoader::LoadResult res =
        ChallengeLoader::loadFromDirectories({dirA.path(), dirB.path(), QStringLiteral("C:/definitely/missing/dir")}, true);

    QCOMPARE(res.challenges.size(), 3);
    QCOMPARE(res.challenges.at(0).id(), QStringLiteral("ch2-second"));
    QCOMPARE(res.challenges.at(1).id(), QStringLiteral("ch1-first"));
    QCOMPARE(res.challenges.at(2).id(), QStringLiteral("custom-valid"));
    QCOMPARE(res.errors.size(), 4);
}

QTEST_MAIN(TestChallengeLoader)
#include "test_challenge_loader.moc"
