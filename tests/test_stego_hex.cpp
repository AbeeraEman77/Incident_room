#include <QtTest/QtTest>

#include <QDir>
#include <QFile>
#include <QImage>
#include <QLabel>
#include <QProcess>
#include <QRegularExpression>
#include <QTemporaryDir>

#include "core/ChallengeLoader.h"
#include "core/DatabaseManager.h"
#include "core/GameManager.h"
#include "core/HexInspector.h"
#include "core/StegoExtractor.h"
#include "ui/HexViewerWidget.h"
#include "ui/StegoExtractorWidget.h"
#include "ui/ToolboxPanel.h"

namespace {

void writeManualLsbUint32(QImage &rgbImage, quint32 value)
{
    for (int bitIndex = 0; bitIndex < 32; ++bitIndex) {
        const int bit = static_cast<int>((value >> (31 - bitIndex)) & 1U);
        const int pixelIndex = bitIndex / 3;
        const int channel = bitIndex % 3;
        const int y = pixelIndex / rgbImage.width();
        const int x = pixelIndex % rgbImage.width();
        uchar *row = rgbImage.scanLine(y);
        row[x * 3 + channel] = static_cast<uchar>((row[x * 3 + channel] & 0xFEU) | bit);
    }
}

void writeManualLsbBytes(QImage &rgbImage, quint32 startBitOffset, const QByteArray &bytes)
{
    quint32 bitCursor = startBitOffset;
    for (qsizetype i = 0; i < bytes.size(); ++i) {
        const unsigned char byte = static_cast<unsigned char>(bytes.at(i));
        for (int b = 7; b >= 0; --b) {
            const int bit = (byte >> b) & 1;
            const int pixelIndex = static_cast<int>(bitCursor / 3U);
            const int channel = static_cast<int>(bitCursor % 3U);
            const int y = pixelIndex / rgbImage.width();
            const int x = pixelIndex % rgbImage.width();
            uchar *row = rgbImage.scanLine(y);
            row[x * 3 + channel] = static_cast<uchar>((row[x * 3 + channel] & 0xFEU) | bit);
            ++bitCursor;
        }
    }
}

} // namespace

class TestStegoHex : public QObject
{
    Q_OBJECT

private slots:
    void stegoEmbedExtractRoundTripAndBitOrder();
    void stegoRejectsTooSmallImageAndCorruptLength();
    void stegoRejectsNonPngAndInvalidUtf8();
    void hexInspectorAndWidgetRefuseLargeFiles();
    void solveChapter3AndPractice2AndVerifyDeterminism();
};

void TestStegoHex::stegoEmbedExtractRoundTripAndBitOrder()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    QImage cover(64, 64, QImage::Format_RGB888);
    cover.fill(QColor(120, 180, 220));

    const QString message = QStringLiteral("Hello Stego! \xC3\xA9");
    const QString pngPath = QDir(tempDir.path()).filePath(QStringLiteral("roundtrip.png"));
    QString err;
    QVERIFY2(StegoExtractor::embedTextToFile(cover, message, pngPath, &err), qPrintable(err));

    const StegoExtractor::ExtractResult extracted = StegoExtractor::extractTextFromFile(pngPath);
    QVERIFY2(extracted.ok, qPrintable(extracted.errorMessage));
    QCOMPARE(extracted.text, message);
    QCOMPARE(extracted.payloadBytes, static_cast<quint32>(message.toUtf8().size()));

    // Verify exact bit order in R, G, B LSBs of the first 32 bits (big-endian length)
    QImage loaded(pngPath);
    QImage rgb = loaded.convertToFormat(QImage::Format_RGB888);
    quint32 readLen = 0;
    for (int bitIdx = 0; bitIdx < 32; ++bitIdx) {
        const int pixelIndex = bitIdx / 3;
        const int channel = bitIdx % 3;
        const int y = pixelIndex / rgb.width();
        const int x = pixelIndex % rgb.width();
        const int lsb = rgb.constScanLine(y)[x * 3 + channel] & 1;
        readLen = (readLen << 1) | static_cast<quint32>(lsb);
    }
    QCOMPARE(readLen, static_cast<quint32>(message.toUtf8().size()));
}

void TestStegoHex::stegoRejectsTooSmallImageAndCorruptLength()
{
    // 3x3 = 27 bits (< 32-bit header)
    QImage tiny(3, 3, QImage::Format_RGB888);
    tiny.fill(Qt::black);
    const auto tinyEmbed = StegoExtractor::embedText(tiny, QStringLiteral("a"));
    QVERIFY(!tinyEmbed.ok);
    QVERIFY(!tinyEmbed.errorMessage.isEmpty());

    const auto tinyExtract = StegoExtractor::extractText(tiny);
    QVERIFY(!tinyExtract.ok);
    QVERIFY(!tinyExtract.errorMessage.isEmpty());

    // 4x4 = 48 bits -> max 2 payload bytes
    QImage small(4, 4, QImage::Format_RGB888);
    small.fill(Qt::white);
    QCOMPARE(StegoExtractor::maxPayloadBytes(small), static_cast<quint64>(2));
    const auto overCap = StegoExtractor::embedText(small, QStringLiteral("abc"));
    QVERIFY(!overCap.ok);
    QVERIFY(!overCap.errorMessage.isEmpty());

    // Corrupt length header exceeding capacity
    QImage corrupt(16, 16, QImage::Format_RGB888);
    corrupt.fill(QColor(100, 100, 100));
    writeManualLsbUint32(corrupt, 999999U);
    const auto corruptRes = StegoExtractor::extractText(corrupt);
    QVERIFY(!corruptRes.ok);
    QVERIFY(corruptRes.errorMessage.contains(QStringLiteral("capacity")));
}

void TestStegoHex::stegoRejectsNonPngAndInvalidUtf8()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    // Non-PNG file (BMP renamed as .png must still be rejected by magic/format check)
    QImage img(32, 32, QImage::Format_RGB888);
    img.fill(Qt::blue);
    const QString disguisedBmp = QDir(tempDir.path()).filePath(QStringLiteral("fake.png"));
    QVERIFY(img.save(disguisedBmp, "BMP"));

    const auto nonPngRes = StegoExtractor::extractTextFromFile(disguisedBmp);
    QVERIFY(!nonPngRes.ok);
    QVERIFY(nonPngRes.errorMessage.contains(QStringLiteral("PNG")));

    // Valid PNG containing invalid UTF-8 bytes
    QImage badUtf8(16, 16, QImage::Format_RGB888);
    badUtf8.fill(Qt::gray);
    writeManualLsbUint32(badUtf8, 4U);
    writeManualLsbBytes(badUtf8, 32U, QByteArrayLiteral("\xff\xfe\x80\x81"));
    const auto badUtf8Res = StegoExtractor::extractText(badUtf8);
    QVERIFY(!badUtf8Res.ok);
    QVERIFY(badUtf8Res.errorMessage.contains(QStringLiteral("UTF-8")));
}

void TestStegoHex::hexInspectorAndWidgetRefuseLargeFiles()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    // Small binary file formatting check
    const QString smallPath = QDir(tempDir.path()).filePath(QStringLiteral("small.bin"));
    {
        QFile f(smallPath);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QByteArrayLiteral("\x00\x01\x7f" "TestData"));
    }
    const auto smallLoad = HexInspector::loadFile(smallPath);
    QVERIFY2(smallLoad.ok, qPrintable(smallLoad.errorMessage));
    const QString dump = HexInspector::formatDump(smallLoad.data);
    QVERIFY(dump.contains(QStringLiteral("00000000")));
    QVERIFY(dump.contains(QStringLiteral("00 01 7f")));
    QVERIFY(dump.contains(QStringLiteral("|...TestData")));

    // File > 5 MB must be refused by both core and UI widget
    const QString largePath = QDir(tempDir.path()).filePath(QStringLiteral("too_big.bin"));
    {
        QFile f(largePath);
        QVERIFY(f.open(QIODevice::WriteOnly));
        QVERIFY(f.resize(HexInspector::kMaxFileSizeBytes + 1));
    }

    const auto largeLoad = HexInspector::loadFile(largePath);
    QVERIFY(!largeLoad.ok);
    QVERIFY(largeLoad.errorMessage.contains(QStringLiteral("5 MB")));

    HexViewerWidget hexWidget;
    hexWidget.show();
    QString err;
    QVERIFY(!hexWidget.openFile(largePath, &err));
    QVERIFY(err.contains(QStringLiteral("5 MB")));
    QVERIFY(hexWidget.errorLabel()->isVisible());
}

void TestStegoHex::solveChapter3AndPractice2AndVerifyDeterminism()
{
    QTemporaryDir tempDirA;
    QTemporaryDir tempDirB;
    QVERIFY(tempDirA.isValid() && tempDirB.isValid());

    const QString dirA = QDir(tempDirA.path()).filePath(QStringLiteral("challenges"));
    const QString dirB = QDir(tempDirB.path()).filePath(QStringLiteral("challenges"));
    const QString generatorExe = QDir(QCoreApplication::applicationDirPath())
                                     .filePath(QStringLiteral("asset_generator"));

    auto runGen = [&](const QString &outDir) {
        QProcess proc;
        proc.start(generatorExe, {QStringLiteral("--out"), outDir});
        QVERIFY2(proc.waitForFinished(10000), qPrintable(proc.errorString()));
        QCOMPARE(proc.exitCode(), 0);
    };
    runGen(dirA);
    runGen(dirB);

    // Determinism check for Chapter 3 and Practice 2 outputs
    for (const QString &rel : {QStringLiteral("ch3-hidden/office.png"),
                               QStringLiteral("ch3-hidden/challenge.json"),
                               QStringLiteral("practice-2/dump.bin"),
                               QStringLiteral("practice-2/challenge.json")}) {
        QFile f1(QDir(dirA).filePath(rel));
        QFile f2(QDir(dirB).filePath(rel));
        QVERIFY(f1.open(QIODevice::ReadOnly));
        QVERIFY(f2.open(QIODevice::ReadOnly));
        QCOMPARE(f1.readAll(), f2.readAll());
    }

    DatabaseManager db;
    QVERIFY(db.open(QDir(tempDirA.path()).filePath(QStringLiteral("mod8.db"))));
    GameManager game(&db);
    QStringList loadErrors;
    QVERIFY2(game.loadDefaultChallenges(dirA, &loadErrors),
             qPrintable(loadErrors.join(QLatin1Char('\n'))));
    QVERIFY(loadErrors.isEmpty());
    QVERIFY(game.createAndSelectPlayer(QStringLiteral("Analyst")).ok);

    // Solve practice-2 via HexInspector + HexViewerWidget
    const Challenge *pr2 = game.findChallenge(QStringLiteral("practice-2"));
    QVERIFY(pr2 != nullptr);
    const QString dumpPath = pr2->resolvedFilePath(QStringLiteral("dump.bin"));

    ToolboxPanel panel;
    QString err;
    QVERIFY2(panel.openFileInAppropriateTool(dumpPath, &err), qPrintable(err));
    QVERIFY(panel.hexViewerWidget()->dumpText().contains(QStringLiteral("FLAG{")));

    const auto binLoad = HexInspector::loadFile(dumpPath);
    QVERIFY(binLoad.ok);
    const QRegularExpression flagRe(QStringLiteral("FLAG\\{[^}]+\\}"));
    const QRegularExpressionMatch m = flagRe.match(QString::fromLatin1(binLoad.data));
    QVERIFY(m.hasMatch());
    const auto pr2Submit = game.submitFlag(QStringLiteral("practice-2"), m.captured(0));
    QVERIFY(pr2Submit.ok && pr2Submit.correct);
    QCOMPARE(pr2Submit.pointsAwarded, 50);

    // Solve Chapter 1 & Chapter 2 to unlock Chapter 3
    QVERIFY(game.submitFlag(QStringLiteral("ch1-recon"), QStringLiteral("FLAG{203.0.113.45}")).correct);
    QVERIFY(game.submitFlag(QStringLiteral("ch2-decode"), QStringLiteral("FLAG{photo_holds_the_secret}")).correct);
    QCOMPARE(game.challengeStatus(QStringLiteral("ch3-hidden")), GameManager::ChallengeStatus::Unlocked);

    // Solve ch3-hidden via StegoExtractorWidget & StegoExtractor
    const Challenge *ch3 = game.findChallenge(QStringLiteral("ch3-hidden"));
    QVERIFY(ch3 != nullptr);
    const QString pngPath = ch3->resolvedFilePath(QStringLiteral("office.png"));

    QVERIFY2(panel.openFileInAppropriateTool(pngPath, &err), qPrintable(err));
    QVERIFY(panel.stegoExtractorWidget()->extractFromLoadedImage());
    const QString uiExtracted = panel.stegoExtractorWidget()->extractedText();
    QVERIFY(uiExtracted.startsWith(QStringLiteral("FLAG{")));

    const auto coreExtracted = StegoExtractor::extractTextFromFile(pngPath);
    QVERIFY(coreExtracted.ok);
    QCOMPARE(coreExtracted.text, uiExtracted);

    const auto ch3Submit = game.submitFlag(QStringLiteral("ch3-hidden"), coreExtracted.text);
    QVERIFY(ch3Submit.ok && ch3Submit.correct);
    QCOMPARE(ch3Submit.pointsAwarded, 200);
}

QTEST_MAIN(TestStegoHex)
#include "test_stego_hex.moc"
