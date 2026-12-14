#include "core/ChallengeLoader.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QSet>
#include <QStandardPaths>

#include "core/AppInfo.h"
#include "core/FlagChecker.h"

namespace {

QString fieldError(const QString &filePath, const QString &fieldName, const QString &reason)
{
    return QStringLiteral("%1 (field '%2'): %3").arg(filePath, fieldName, reason);
}

bool readStrictInt(const QJsonObject &obj,
                   const QString &filePath,
                   const QString &fieldName,
                   int &outValue,
                   QString &outError)
{
    if (!obj.contains(fieldName)) {
        outError = fieldError(filePath, fieldName, QStringLiteral("missing required field."));
        return false;
    }
    const QJsonValue val = obj.value(fieldName);
    if (!val.isDouble()) {
        outError = fieldError(filePath, fieldName, QStringLiteral("must be an integer."));
        return false;
    }
    const double d = val.toDouble();
    if (!std::isfinite(d) || std::floor(d) != d
        || d < static_cast<double>(std::numeric_limits<int>::min())
        || d > static_cast<double>(std::numeric_limits<int>::max())) {
        outError = fieldError(filePath, fieldName, QStringLiteral("must be a valid 32-bit integer."));
        return false;
    }
    outValue = static_cast<int>(d);
    return true;
}

bool readRequiredString(const QJsonObject &obj,
                        const QString &filePath,
                        const QString &fieldName,
                        QString &outValue,
                        QString &outError)
{
    if (!obj.contains(fieldName)) {
        outError = fieldError(filePath, fieldName, QStringLiteral("missing required field."));
        return false;
    }
    const QJsonValue val = obj.value(fieldName);
    if (!val.isString()) {
        outError = fieldError(filePath, fieldName, QStringLiteral("must be a string."));
        return false;
    }
    const QString text = val.toString();
    if (text.trimmed().isEmpty()) {
        outError = fieldError(filePath, fieldName, QStringLiteral("must not be empty."));
        return false;
    }
    outValue = text;
    return true;
}

bool isAbsoluteOrUnsafePath(const QString &path)
{
    if (QDir::isAbsolutePath(path)) {
        return true;
    }
    if (path.startsWith(QLatin1Char('/')) || path.startsWith(QLatin1Char('\\'))) {
        return true;
    }
    if (path.size() >= 2 && path.at(1) == QLatin1Char(':')) {
        return true;
    }
    return false;
}

void sortChallenges(QList<Challenge> &challenges)
{
    std::sort(challenges.begin(), challenges.end(), [](const Challenge &a, const Challenge &b) {
        if (a.type() != b.type()) {
            return a.isStory();
        }
        if (a.order() != b.order()) {
            return a.order() < b.order();
        }
        return a.id() < b.id();
    });
}

void loadDirectoryInto(const QString &directoryPath,
                       bool ignoreMissingDir,
                       QSet<QString> &seenIds,
                       ChallengeLoader::LoadResult &result)
{
    const QDir rootDir(directoryPath);
    if (!rootDir.exists()) {
        if (!ignoreMissingDir) {
            result.errors.append(
                QStringLiteral("%1: challenge directory does not exist.").arg(directoryPath));
        }
        return;
    }

    const QStringList subdirs = rootDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString &subdir : subdirs) {
        const QString jsonPath = rootDir.filePath(subdir + QStringLiteral("/challenge.json"));
        const ChallengeLoader::SingleLoadResult loaded = ChallengeLoader::loadChallengeFile(jsonPath);
        if (!loaded.ok) {
            result.errors.append(loaded.errorMessage);
            continue;
        }
        if (seenIds.contains(loaded.challenge.id())) {
            result.errors.append(fieldError(
                jsonPath,
                QStringLiteral("id"),
                QStringLiteral("duplicate challenge id '%1'.").arg(loaded.challenge.id())));
            continue;
        }
        seenIds.insert(loaded.challenge.id());
        result.challenges.append(loaded.challenge);
    }
}

} // namespace

ChallengeLoader::SingleLoadResult ChallengeLoader::loadChallengeFile(const QString &jsonFilePath)
{
    const QFileInfo jsonInfo(jsonFilePath);
    const QString displayPath = QDir::cleanPath(jsonFilePath);
    if (!jsonInfo.exists() || !jsonInfo.isFile()) {
        return {false, {}, QStringLiteral("%1: challenge file does not exist.").arg(displayPath)};
    }

    QFile file(jsonFilePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return {false, {}, QStringLiteral("%1: cannot open file: %2").arg(displayPath, file.errorString())};
    }

    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        return {false, {}, QStringLiteral("%1: JSON parse error at offset %2: %3")
                               .arg(displayPath)
                               .arg(parseError.offset)
                               .arg(parseError.errorString())};
    }
    if (!doc.isObject()) {
        return {false, {}, QStringLiteral("%1: root JSON value must be an object.").arg(displayPath)};
    }

    const QJsonObject obj = doc.object();
    QString err;

    int schemaVersion = 0;
    if (!readStrictInt(obj, displayPath, QStringLiteral("schemaVersion"), schemaVersion, err)) {
        return {false, {}, err};
    }
    if (schemaVersion != 1) {
        return {false, {}, fieldError(displayPath, QStringLiteral("schemaVersion"),
                                      QStringLiteral("unsupported schemaVersion %1 (expected 1).").arg(schemaVersion))};
    }

    QString id;
    if (!readRequiredString(obj, displayPath, QStringLiteral("id"), id, err)) {
        return {false, {}, err};
    }

    QString title;
    if (!readRequiredString(obj, displayPath, QStringLiteral("title"), title, err)) {
        return {false, {}, err};
    }

    QString typeStr;
    if (!readRequiredString(obj, displayPath, QStringLiteral("type"), typeStr, err)) {
        return {false, {}, err};
    }
    Challenge::Type type = Challenge::Type::Practice;
    if (typeStr == QStringLiteral("story")) {
        type = Challenge::Type::Story;
    } else if (typeStr == QStringLiteral("practice")) {
        type = Challenge::Type::Practice;
    } else {
        return {false, {}, fieldError(displayPath, QStringLiteral("type"),
                                      QStringLiteral("must be 'story' or 'practice', got '%1'.").arg(typeStr))};
    }

    int order = 0;
    if (!readStrictInt(obj, displayPath, QStringLiteral("order"), order, err)) {
        return {false, {}, err};
    }

    QString story;
    if (!readRequiredString(obj, displayPath, QStringLiteral("story"), story, err)) {
        return {false, {}, err};
    }

    QString question;
    if (!readRequiredString(obj, displayPath, QStringLiteral("question"), question, err)) {
        return {false, {}, err};
    }

    QString flagFormat;
    if (!readRequiredString(obj, displayPath, QStringLiteral("flagFormat"), flagFormat, err)) {
        return {false, {}, err};
    }

    QString flagHash;
    if (!readRequiredString(obj, displayPath, QStringLiteral("flagHash"), flagHash, err)) {
        return {false, {}, err};
    }
    if (!FlagChecker::isValidSha256Hex(flagHash)) {
        return {false, {}, fieldError(displayPath, QStringLiteral("flagHash"),
                                      QStringLiteral("must be 64 hexadecimal characters."))};
    }

    int points = 0;
    if (!readStrictInt(obj, displayPath, QStringLiteral("points"), points, err)) {
        return {false, {}, err};
    }
    if (points <= 0) {
        return {false, {}, fieldError(displayPath, QStringLiteral("points"),
                                      QStringLiteral("must be a positive integer."))};
    }

    if (!obj.contains(QStringLiteral("hints"))) {
        return {false, {}, fieldError(displayPath, QStringLiteral("hints"),
                                      QStringLiteral("missing required field."))};
    }
    const QJsonValue hintsVal = obj.value(QStringLiteral("hints"));
    if (!hintsVal.isArray()) {
        return {false, {}, fieldError(displayPath, QStringLiteral("hints"),
                                      QStringLiteral("must be an array of strings."))};
    }
    const QJsonArray hintsArr = hintsVal.toArray();
    if (hintsArr.size() > 3) {
        return {false, {}, fieldError(displayPath, QStringLiteral("hints"),
                                      QStringLiteral("must contain at most 3 hints."))};
    }
    QStringList hints;
    hints.reserve(hintsArr.size());
    for (qsizetype i = 0; i < hintsArr.size(); ++i) {
        const QJsonValue item = hintsArr.at(i);
        if (!item.isString() || item.toString().trimmed().isEmpty()) {
            return {false, {}, fieldError(displayPath, QStringLiteral("hints"),
                                          QStringLiteral("entry %1 must be a non-empty string.").arg(i))};
        }
        hints.append(item.toString());
    }

    if (!obj.contains(QStringLiteral("files"))) {
        return {false, {}, fieldError(displayPath, QStringLiteral("files"),
                                      QStringLiteral("missing required field."))};
    }
    const QJsonValue filesVal = obj.value(QStringLiteral("files"));
    if (!filesVal.isArray()) {
        return {false, {}, fieldError(displayPath, QStringLiteral("files"),
                                      QStringLiteral("must be an array of relative file paths."))};
    }
    const QJsonArray filesArr = filesVal.toArray();
    const QDir challengeDir = jsonInfo.absoluteDir();
    const QString challengeRootCanonical = QFileInfo(challengeDir.absolutePath()).canonicalFilePath();

    QStringList files;
    files.reserve(filesArr.size());
    for (qsizetype i = 0; i < filesArr.size(); ++i) {
        const QJsonValue item = filesArr.at(i);
        if (!item.isString()) {
            return {false, {}, fieldError(displayPath, QStringLiteral("files"),
                                          QStringLiteral("entry %1 must be a string.").arg(i))};
        }
        const QString relPath = item.toString();
        if (relPath.trimmed().isEmpty()) {
            return {false, {}, fieldError(displayPath, QStringLiteral("files"),
                                          QStringLiteral("entry %1 must not be empty.").arg(i))};
        }
        if (relPath.contains(QStringLiteral(".."))) {
            return {false, {}, fieldError(displayPath, QStringLiteral("files"),
                                          QStringLiteral("path '%1' must not contain '..'.").arg(relPath))};
        }
        if (isAbsoluteOrUnsafePath(relPath)) {
            return {false, {}, fieldError(displayPath, QStringLiteral("files"),
                                          QStringLiteral("absolute path is not allowed: '%1'.").arg(relPath))};
        }

        const QString fullPath = challengeDir.filePath(relPath);
        const QFileInfo targetInfo(fullPath);
        if (!targetInfo.exists() || !targetInfo.isFile()) {
            return {false, {}, fieldError(displayPath, QStringLiteral("files"),
                                          QStringLiteral("missing file '%1'.").arg(relPath))};
        }

        const QString targetCanonical = targetInfo.canonicalFilePath();
        if (!challengeRootCanonical.isEmpty() && !targetCanonical.isEmpty()
            && !targetCanonical.startsWith(challengeRootCanonical + QLatin1Char('/'))) {
            return {false, {}, fieldError(displayPath, QStringLiteral("files"),
                                          QStringLiteral("path '%1' escapes the challenge directory.").arg(relPath))};
        }

        files.append(relPath);
    }

    QString explanation;
    if (!readRequiredString(obj, displayPath, QStringLiteral("explanation"), explanation, err)) {
        return {false, {}, err};
    }

    Challenge challenge;
    challenge.setSchemaVersion(schemaVersion);
    challenge.setId(id);
    challenge.setTitle(title);
    challenge.setType(type);
    challenge.setOrder(order);
    challenge.setStory(story);
    challenge.setQuestion(question);
    challenge.setFlagFormat(flagFormat);
    challenge.setFlagHash(flagHash.toLower());
    challenge.setPoints(points);
    challenge.setHints(hints);
    challenge.setFiles(files);
    challenge.setExplanation(explanation);
    challenge.setDirectoryPath(challengeDir.absolutePath());

    return {true, challenge, QString()};
}

ChallengeLoader::LoadResult ChallengeLoader::loadFromDirectory(const QString &directoryPath)
{
    LoadResult result;
    QSet<QString> seenIds;
    loadDirectoryInto(directoryPath, false, seenIds, result);
    sortChallenges(result.challenges);
    return result;
}

ChallengeLoader::LoadResult ChallengeLoader::loadFromDirectories(const QStringList &directoryPaths,
                                                                   bool ignoreMissingDirs)
{
    LoadResult result;
    QSet<QString> seenIds;
    for (const QString &dirPath : directoryPaths) {
        loadDirectoryInto(dirPath, ignoreMissingDirs, seenIds, result);
    }
    sortChallenges(result.challenges);
    return result;
}

QStringList ChallengeLoader::defaultDirectories()
{
    const QString builtinDir =
        QDir(QCoreApplication::applicationDirPath()).filePath(AppInfo::challengesDirName());
    const QString customDir =
        QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
            .filePath(AppInfo::challengesDirName());
    return {builtinDir, customDir};
}
