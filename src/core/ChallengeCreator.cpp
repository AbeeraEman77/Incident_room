#include "core/ChallengeCreator.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QStandardPaths>

#include "core/AppInfo.h"
#include "core/ChallengeLoader.h"
#include "core/FlagChecker.h"

QString ChallengeCreator::defaultCustomChallengesDir()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
        .filePath(AppInfo::challengesDirName());
}

bool ChallengeCreator::isValidChallengeId(const QString &id)
{
    static const QRegularExpression idRe(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9_-]{0,63}$"));
    return idRe.match(id).hasMatch();
}

ChallengeCreator::ValidationResult ChallengeCreator::validateAndBuildPreview(
    const Draft &draft, const QSet<QString> &existingIds)
{
    const QString id = draft.id.trimmed();
    if (id.isEmpty()) {
        return {false, QStringLiteral("Challenge ID cannot be empty."), {}, {}};
    }
    if (!isValidChallengeId(id)) {
        return {false,
                QStringLiteral("Challenge ID must start with a letter or digit and use only letters, digits, '-' or '_'."),
                {}, {}};
    }
    if (existingIds.contains(id)) {
        return {false,
                QStringLiteral("A challenge with ID '%1' already exists.").arg(id),
                {}, {}};
    }

    if (draft.title.trimmed().isEmpty()) {
        return {false, QStringLiteral("Title cannot be empty."), {}, {}};
    }
    if (draft.story.trimmed().isEmpty()) {
        return {false, QStringLiteral("Story briefing cannot be empty."), {}, {}};
    }
    if (draft.question.trimmed().isEmpty()) {
        return {false, QStringLiteral("Question cannot be empty."), {}, {}};
    }
    if (draft.flagFormat.trimmed().isEmpty()) {
        return {false, QStringLiteral("Flag format cannot be empty."), {}, {}};
    }
    if (draft.points <= 0) {
        return {false, QStringLiteral("Points must be a positive integer."), {}, {}};
    }

    const QString trimmedFlag = FlagChecker::normalizeFlag(draft.plainFlag);
    if (!FlagChecker::isValidFlagFormat(trimmedFlag)) {
        return {false,
                QStringLiteral("Plain flag must follow the format FLAG{...} with non-empty content."),
                {}, {}};
    }

    if (draft.hints.size() > 3) {
        return {false, QStringLiteral("At most 3 hints are allowed."), {}, {}};
    }
    QJsonArray hintsArray;
    for (int i = 0; i < draft.hints.size(); ++i) {
        const QString hint = draft.hints.at(i).trimmed();
        if (hint.isEmpty()) {
            return {false, QStringLiteral("Hint %1 cannot be empty.").arg(i + 1), {}, {}};
        }
        hintsArray.append(hint);
    }

    QSet<QString> usedFileNames;
    QJsonArray filesArray;
    for (const QString &srcPath : draft.sourceFilePaths) {
        const QFileInfo info(srcPath);
        if (!info.exists() || !info.isFile()) {
            return {false,
                    QStringLiteral("Attached evidence file '%1' does not exist.").arg(srcPath),
                    {}, {}};
        }
        const QString fileName = info.fileName();
        if (fileName.contains(QStringLiteral("..")) || fileName.isEmpty()) {
            return {false,
                    QStringLiteral("Invalid evidence filename '%1'.").arg(fileName),
                    {}, {}};
        }
        if (usedFileNames.contains(fileName)) {
            return {false,
                    QStringLiteral("Duplicate attached filename '%1'.").arg(fileName),
                    {}, {}};
        }
        usedFileNames.insert(fileName);
        filesArray.append(fileName);
    }

    if (draft.explanation.trimmed().isEmpty()) {
        return {false, QStringLiteral("Explanation cannot be empty."), {}, {}};
    }

    // Store only the SHA-256 hash of the trimmed flag; never persist plain text.
    const QString flagHash = FlagChecker::hashFlag(trimmedFlag);

    QJsonObject obj;
    obj.insert(QStringLiteral("schemaVersion"), 1);
    obj.insert(QStringLiteral("id"), id);
    obj.insert(QStringLiteral("title"), draft.title.trimmed());
    obj.insert(QStringLiteral("type"), QStringLiteral("practice"));
    obj.insert(QStringLiteral("order"), draft.order);
    obj.insert(QStringLiteral("story"), draft.story.trimmed());
    obj.insert(QStringLiteral("question"), draft.question.trimmed());
    obj.insert(QStringLiteral("flagFormat"), draft.flagFormat.trimmed());
    obj.insert(QStringLiteral("flagHash"), flagHash);
    obj.insert(QStringLiteral("points"), draft.points);
    obj.insert(QStringLiteral("hints"), hintsArray);
    obj.insert(QStringLiteral("files"), filesArray);
    obj.insert(QStringLiteral("explanation"), draft.explanation.trimmed());

    const QString jsonPreview = QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    const QString preview = QStringLiteral(
        "Title: %1 (type: practice, order: %2, points: %3)\n"
        "Flag SHA-256: %4\n\n"
        "--- challenge.json ---\n%5")
        .arg(draft.title.trimmed())
        .arg(draft.order)
        .arg(draft.points)
        .arg(flagHash, jsonPreview);

    return {true, QString(), obj, preview};
}

ChallengeCreator::SaveResult ChallengeCreator::saveChallenge(const Draft &draft,
                                                             const QSet<QString> &existingIds,
                                                             const QString &saveRootDir)
{
    const ValidationResult val = validateAndBuildPreview(draft, existingIds);
    if (!val.ok) {
        return {false, {}, {}, val.errorMessage, {}};
    }

    if (saveRootDir.trimmed().isEmpty()) {
        return {false, {}, {}, QStringLiteral("Save root directory cannot be empty."), {}};
    }

    const QString id = draft.id.trimmed();
    const QString challengeDir = QDir(saveRootDir).filePath(id);
    if (QFileInfo::exists(challengeDir)) {
        return {false, {}, {},
                QStringLiteral("Challenge folder '%1' already exists.").arg(challengeDir), {}};
    }

    if (!QDir().mkpath(challengeDir)) {
        return {false, {}, {},
                QStringLiteral("Failed to create challenge directory '%1'.").arg(challengeDir), {}};
    }

    for (const QString &srcPath : draft.sourceFilePaths) {
        const QFileInfo srcInfo(srcPath);
        const QString destPath = QDir(challengeDir).filePath(srcInfo.fileName());
        if (!QFile::copy(srcPath, destPath)) {
            QDir(challengeDir).removeRecursively();
            return {false, {}, {},
                    QStringLiteral("Failed to copy evidence file '%1' into challenge folder.").arg(srcPath),
                    {}};
        }
    }

    const QString jsonPath = QDir(challengeDir).filePath(QStringLiteral("challenge.json"));
    QFile jsonFile(jsonPath);
    if (!jsonFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QDir(challengeDir).removeRecursively();
        return {false, {}, {},
                QStringLiteral("Failed to write '%1': %2").arg(jsonPath, jsonFile.errorString()), {}};
    }

    const QByteArray bytes = QJsonDocument(val.jsonObject).toJson(QJsonDocument::Indented);
    if (jsonFile.write(bytes) != bytes.size()) {
        jsonFile.close();
        QDir(challengeDir).removeRecursively();
        return {false, {}, {},
                QStringLiteral("Failed to finish writing '%1'.").arg(jsonPath), {}};
    }
    jsonFile.close();

    const ChallengeLoader::SingleLoadResult verified = ChallengeLoader::loadChallengeFile(jsonPath);
    if (!verified.ok) {
        QDir(challengeDir).removeRecursively();
        return {false, {}, {}, verified.errorMessage, {}};
    }

    return {true, challengeDir, jsonPath, QString(), verified.challenge};
}
