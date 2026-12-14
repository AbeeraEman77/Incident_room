#include <QtTest/QtTest>

#include <QDir>
#include <QFile>
#include <QGroupBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>

#include "core/ChallengeCreator.h"
#include "core/FlagChecker.h"
#include "ui/CaseMapScreen.h"
#include "ui/ChallengeEditorScreen.h"
#include "ui/ChallengeScreen.h"
#include "ui/MainWindow.h"
#include "ui/StartScreen.h"

namespace {

ChallengeCreator::Draft makeValidDraft(const QString &evidenceFilePath)
{
    ChallengeCreator::Draft d;
    d.id = QStringLiteral("custom-practice-1");
    d.title = QStringLiteral("Custom Practice Case");
    d.order = 3;
    d.story = QStringLiteral("An instructor added a custom training puzzle.");
    d.question = QStringLiteral("Inspect the note and submit the flag.");
    d.flagFormat = QStringLiteral("FLAG{...}");
    d.plainFlag = QStringLiteral("  FLAG{editor_custom_secret}  ");
    d.points = 75;
    d.hints = {QStringLiteral("Check the attached note.")};
    if (!evidenceFilePath.isEmpty()) {
        d.sourceFilePaths = {evidenceFilePath};
    }
    d.explanation = QStringLiteral("Custom challenge explanation.");
    return d;
}

} // namespace

class TestChallengeEditor : public QObject
{
    Q_OBJECT

private slots:
    void rejectInvalidInputsInCore();
    void editorCreateValidatePreviewSaveAndPlayWithoutRebuilding();
};

void TestChallengeEditor::rejectInvalidInputsInCore()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString evidencePath = QDir(tempDir.path()).filePath(QStringLiteral("clue.txt"));
    {
        QFile f(evidencePath);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("Clue text\n");
    }

    const QSet<QString> existing = {QStringLiteral("ch1-recon"), QStringLiteral("practice-1")};

    auto expectInvalid = [&](ChallengeCreator::Draft draft) {
        const auto val = ChallengeCreator::validateAndBuildPreview(draft, existing);
        QVERIFY(!val.ok);
        QVERIFY(!val.errorMessage.isEmpty());
        const auto saved = ChallengeCreator::saveChallenge(draft, existing, tempDir.path());
        QVERIFY(!saved.ok);
    };

    {
        auto d = makeValidDraft(evidencePath);
        d.id = QString();
        expectInvalid(d);
    }
    {
        auto d = makeValidDraft(evidencePath);
        d.id = QStringLiteral("../escape");
        expectInvalid(d);
    }
    {
        auto d = makeValidDraft(evidencePath);
        d.id = QStringLiteral("has space");
        expectInvalid(d);
    }
    {
        auto d = makeValidDraft(evidencePath);
        d.id = QStringLiteral("ch1-recon");
        expectInvalid(d);
    }
    {
        auto d = makeValidDraft(evidencePath);
        d.title = QStringLiteral("   ");
        expectInvalid(d);
    }
    {
        auto d = makeValidDraft(evidencePath);
        d.points = 0;
        expectInvalid(d);
    }
    {
        auto d = makeValidDraft(evidencePath);
        d.plainFlag = QStringLiteral("not_wrapped");
        expectInvalid(d);
    }
    {
        auto d = makeValidDraft(evidencePath);
        d.plainFlag = QStringLiteral("FLAG{}");
        expectInvalid(d);
    }
    {
        auto d = makeValidDraft(evidencePath);
        d.hints = {QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("3"), QStringLiteral("4")};
        expectInvalid(d);
    }
    {
        auto d = makeValidDraft(evidencePath);
        d.sourceFilePaths = {QDir(tempDir.path()).filePath(QStringLiteral("missing.txt"))};
        expectInvalid(d);
    }
}

void TestChallengeEditor::editorCreateValidatePreviewSaveAndPlayWithoutRebuilding()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString challengesDir = QDir(tempDir.path()).filePath(QStringLiteral("challenges"));
    const QString dbPath = QDir(tempDir.path()).filePath(QStringLiteral("editor.db"));

    const QString generatorExe = QDir(QCoreApplication::applicationDirPath())
                                     .filePath(QStringLiteral("asset_generator"));
    QProcess genProc;
    genProc.start(generatorExe, {QStringLiteral("--out"), challengesDir});
    QVERIFY2(genProc.waitForFinished(10000), qPrintable(genProc.errorString()));
    QCOMPARE(genProc.exitCode(), 0);

    // Create a local evidence file outside challengesDir for the instructor to attach
    const QString sourceEvidence = QDir(tempDir.path()).filePath(QStringLiteral("custom_note.txt"));
    {
        QFile f(sourceEvidence);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("Instructor attachment.\n");
    }

    MainWindow window(dbPath, challengesDir);
    QVERIFY2(window.isInitialized(), qPrintable(window.initError()));
    window.show();

    window.startScreen()->nameInput()->setText(QStringLiteral("Instructor"));
    QTest::mouseClick(window.startScreen()->createButton(), Qt::LeftButton);
    QCOMPARE(window.activeScreen(), static_cast<QWidget *>(window.caseMapScreen()));

    QTest::mouseClick(window.caseMapScreen()->editorButton(), Qt::LeftButton);
    QCOMPARE(window.activeScreen(), static_cast<QWidget *>(window.challengeEditorScreen()));

    ChallengeEditorScreen *editor = window.challengeEditorScreen();

    // Refuse invalid input in UI
    editor->idInput()->setText(QStringLiteral("ch1-recon")); // duplicate built-in id
    editor->titleInput()->setText(QStringLiteral("Dup"));
    editor->plainFlagInput()->setText(QStringLiteral("FLAG{abc}"));
    editor->storyInput()->setPlainText(QStringLiteral("Story"));
    editor->questionInput()->setPlainText(QStringLiteral("Question"));
    editor->explanationInput()->setPlainText(QStringLiteral("Explanation"));
    QTest::mouseClick(editor->saveButton(), Qt::LeftButton);
    QVERIFY(editor->statusLabel()->text().contains(QStringLiteral("already exists")));
    QVERIFY(editor->previewOutput()->toPlainText().isEmpty());

    // Fill valid practice challenge
    const QString plainSecret = QStringLiteral("FLAG{never_stored_in_plain_text}");
    editor->idInput()->setText(QStringLiteral("practice-custom-99"));
    editor->titleInput()->setText(QStringLiteral("Practice 99: Custom Lab"));
    editor->orderInput()->setValue(99);
    editor->pointsInput()->setValue(80);
    editor->flagFormatInput()->setText(QStringLiteral("FLAG{...}"));
    editor->plainFlagInput()->setText(plainSecret);
    editor->storyInput()->setPlainText(QStringLiteral("A custom exercise created in the editor."));
    editor->questionInput()->setPlainText(QStringLiteral("Solve the custom exercise."));
    editor->hintInput(0)->setText(QStringLiteral("Read custom_note.txt."));
    editor->addEvidenceFile(sourceEvidence);
    editor->explanationInput()->setPlainText(QStringLiteral("Hashes protect the answer on disk."));

    // Preview must succeed, show "practice", show SHA-256, and never contain the plain flag
    QTest::mouseClick(editor->previewButton(), Qt::LeftButton);
    const QString previewText = editor->previewOutput()->toPlainText();
    QVERIFY(!previewText.isEmpty());
    QVERIFY(previewText.contains(QStringLiteral("\"type\": \"practice\"")));
    QVERIFY(previewText.contains(FlagChecker::hashFlag(plainSecret)));
    QVERIFY(!previewText.contains(plainSecret));

    // Save challenge
    QTest::mouseClick(editor->saveButton(), Qt::LeftButton);
    const QString savedJsonPath =
        QDir(challengesDir).filePath(QStringLiteral("practice-custom-99/challenge.json"));
    const QString savedEvidencePath =
        QDir(challengesDir).filePath(QStringLiteral("practice-custom-99/custom_note.txt"));
    QVERIFY(QFile::exists(savedJsonPath));
    QVERIFY(QFile::exists(savedEvidencePath));

    // Verify saved JSON file never contains plain flag text
    {
        QFile jf(savedJsonPath);
        QVERIFY(jf.open(QIODevice::ReadOnly));
        const QByteArray rawJson = jf.readAll();
        QVERIFY(!rawJson.contains("never_stored_in_plain_text"));
        const QJsonObject obj = QJsonDocument::fromJson(rawJson).object();
        QCOMPARE(obj.value(QStringLiteral("type")).toString(), QStringLiteral("practice"));
        QCOMPARE(obj.value(QStringLiteral("flagHash")).toString(), FlagChecker::hashFlag(plainSecret));
    }

    // Duplicate save of the newly created id must also be refused
    QTest::mouseClick(editor->saveButton(), Qt::LeftButton);
    QVERIFY(editor->statusLabel()->text().contains(QStringLiteral("already exists")));

    // Return to Case Map and verify the challenge loaded without rebuilding and is playable
    QTest::mouseClick(editor->backButton(), Qt::LeftButton);
    QCOMPARE(window.activeScreen(), static_cast<QWidget *>(window.caseMapScreen()));
    QCOMPARE(window.caseMapScreen()->statusTextForChallenge(QStringLiteral("practice-custom-99")),
             QStringLiteral("Unlocked"));

    QPushButton *openCustom =
        window.caseMapScreen()->openButtonForChallenge(QStringLiteral("practice-custom-99"));
    QVERIFY(openCustom != nullptr && openCustom->isEnabled());
    QTest::mouseClick(openCustom, Qt::LeftButton);
    QCOMPARE(window.activeScreen(), static_cast<QWidget *>(window.challengeScreen()));

    window.challengeScreen()->flagInput()->setText(plainSecret);
    QTest::mouseClick(window.challengeScreen()->submitButton(), Qt::LeftButton);
    QVERIFY(window.challengeScreen()->explanationGroup()->isVisible());
    QVERIFY(window.challengeScreen()->feedbackLabel()->text().contains(QStringLiteral("80")));
}

QTEST_MAIN(TestChallengeEditor)
#include "test_challenge_editor.moc"
