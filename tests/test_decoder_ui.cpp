#include <QtTest/QtTest>

#include <QDir>
#include <QFile>
#include <QLabel>
#include <QPlainTextEdit>
#include <QProcess>
#include <QTemporaryDir>

#include "core/ChallengeLoader.h"
#include "core/DatabaseManager.h"
#include "core/Decoder.h"
#include "core/GameManager.h"
#include "ui/DecoderWidget.h"
#include "ui/ToolboxPanel.h"

namespace {

QByteArray readAllBytes(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}

} // namespace

class TestDecoderUi : public QObject
{
    Q_OBJECT

private slots:
    void solveChapter2AndPractice1UsingCoreFunctions();
    void decoderWidgetPipelinePreservesNonPrintableBytes();
    void decoderWidgetRejectsBadInputsCleanly();
};

void TestDecoderUi::solveChapter2AndPractice1UsingCoreFunctions()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString challengesDir = QDir(tempDir.path()).filePath(QStringLiteral("challenges"));

    const QString generatorExe = QDir(QCoreApplication::applicationDirPath())
                                     .filePath(QStringLiteral("asset_generator"));
    QProcess genProc;
    genProc.start(generatorExe, {QStringLiteral("--out"), challengesDir});
    QVERIFY2(genProc.waitForFinished(10000), qPrintable(genProc.errorString()));
    QCOMPARE(genProc.exitCode(), 0);

    DatabaseManager db;
    QVERIFY(db.open(QDir(tempDir.path()).filePath(QStringLiteral("mod7.db"))));
    GameManager game(&db);
    QStringList loadErrors;
    QVERIFY2(game.loadDefaultChallenges(challengesDir, &loadErrors),
             qPrintable(loadErrors.join(QLatin1Char('\n'))));
    QVERIFY(loadErrors.isEmpty());
    QVERIFY(game.createAndSelectPlayer(QStringLiteral("Analyst")).ok);

    // Solve practice-1 using only core Decoder::base64Decode
    const Challenge *pr1 = game.findChallenge(QStringLiteral("practice-1"));
    QVERIFY(pr1 != nullptr);
    const QByteArray pr1Raw = readAllBytes(pr1->resolvedFilePath(QStringLiteral("encoded.txt")));
    QVERIFY(!pr1Raw.isEmpty());
    const Decoder::Result pr1Decoded = Decoder::base64Decode(pr1Raw);
    QVERIFY2(pr1Decoded.ok, qPrintable(pr1Decoded.errorMessage));

    const auto pr1Submit = game.submitFlag(QStringLiteral("practice-1"),
                                           QString::fromUtf8(pr1Decoded.output));
    QVERIFY(pr1Submit.ok);
    QVERIFY(pr1Submit.correct);
    QCOMPARE(pr1Submit.pointsAwarded, 50);

    // Chapter 2 must still be locked until Chapter 1 is solved
    QCOMPARE(game.challengeStatus(QStringLiteral("ch2-decode")), GameManager::ChallengeStatus::Locked);
    QVERIFY(game.submitFlag(QStringLiteral("ch1-recon"), QStringLiteral("FLAG{203.0.113.45}")).correct);
    QCOMPARE(game.challengeStatus(QStringLiteral("ch2-decode")), GameManager::ChallengeStatus::Unlocked);

    // Solve ch2-decode using only core Decoder functions
    const Challenge *ch2 = game.findChallenge(QStringLiteral("ch2-decode"));
    QVERIFY(ch2 != nullptr);
    const QByteArray noteBytes = readAllBytes(ch2->resolvedFilePath(QStringLiteral("note.txt")));
    QVERIFY(noteBytes.contains("nightowl"));
    const QByteArray interceptedRaw = readAllBytes(ch2->resolvedFilePath(QStringLiteral("intercepted.txt")));
    QVERIFY(!interceptedRaw.isEmpty());

    const Decoder::Result step1 = Decoder::base64Decode(interceptedRaw);
    QVERIFY2(step1.ok, qPrintable(step1.errorMessage));
    const Decoder::Result step2 = Decoder::xorWithKey(step1.output, QStringLiteral("nightowl"));
    QVERIFY2(step2.ok, qPrintable(step2.errorMessage));
    const Decoder::Result step3 = Decoder::caesarDecode(step2.output, 3);
    QVERIFY2(step3.ok, qPrintable(step3.errorMessage));

    const auto ch2Submit = game.submitFlag(QStringLiteral("ch2-decode"),
                                           QString::fromUtf8(step3.output));
    QVERIFY(ch2Submit.ok);
    QVERIFY(ch2Submit.correct);
    QCOMPARE(ch2Submit.pointsAwarded, 150);
}

void TestDecoderUi::decoderWidgetPipelinePreservesNonPrintableBytes()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString challengesDir = QDir(tempDir.path()).filePath(QStringLiteral("challenges"));

    const QString generatorExe = QDir(QCoreApplication::applicationDirPath())
                                     .filePath(QStringLiteral("asset_generator"));
    QProcess genProc;
    genProc.start(generatorExe, {QStringLiteral("--out"), challengesDir});
    QVERIFY2(genProc.waitForFinished(10000), qPrintable(genProc.errorString()));
    QCOMPARE(genProc.exitCode(), 0);

    const QString interceptedPath = QDir(challengesDir).filePath(QStringLiteral("ch2-decode/intercepted.txt"));

    ToolboxPanel panel;
    QString err;
    QVERIFY2(panel.openFileInAppropriateTool(interceptedPath, &err), qPrintable(err));

    DecoderWidget *widget = panel.decoderWidget();
    QVERIFY(widget != nullptr);

    widget->selectOperation(DecoderWidget::Operation::Base64Decode);
    QVERIFY(widget->runStep());
    QVERIFY(!widget->outputBytes().isEmpty());

    // Passing non-printable bytes to the next step must preserve exact raw bytes
    const QByteArray rawAfterB64 = widget->outputBytes();
    widget->useOutputAsInput();
    QCOMPARE(widget->inputBytes(), rawAfterB64);

    widget->selectOperation(DecoderWidget::Operation::XorWithKey);
    widget->setXorKey(QStringLiteral("nightowl"));
    QVERIFY(widget->runStep());
    widget->useOutputAsInput();

    widget->selectOperation(DecoderWidget::Operation::CaesarDecode);
    widget->setCaesarShift(3);
    QVERIFY(widget->runStep());

    const QString recovered = QString::fromUtf8(widget->outputBytes());
    QCOMPARE(recovered, QStringLiteral("FLAG{photo_holds_the_secret}"));
    QCOMPARE(widget->outputEdit()->toPlainText(), recovered);
}

void TestDecoderUi::decoderWidgetRejectsBadInputsCleanly()
{
    DecoderWidget widget;
    widget.show();
    QString err;
    QVERIFY(!widget.openFile(QStringLiteral("C:/definitely/missing/file.txt"), &err));
    QVERIFY(!err.isEmpty());
    QVERIFY(widget.errorLabel()->isVisible());

    widget.setInputBytes(QByteArrayLiteral("not!valid!b64"));
    widget.selectOperation(DecoderWidget::Operation::Base64Decode);
    QVERIFY(!widget.runStep());
    QVERIFY(widget.errorLabel()->isVisible());

    widget.setInputBytes(QByteArrayLiteral("hello"));
    widget.selectOperation(DecoderWidget::Operation::XorWithKey);
    widget.setXorKey(QString());
    QVERIFY(!widget.runStep());
    QVERIFY(widget.errorLabel()->isVisible());
}

QTEST_MAIN(TestDecoderUi)
#include "test_decoder_ui.moc"
