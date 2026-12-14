#include "core/FlagChecker.h"

#include <QCryptographicHash>

QString FlagChecker::normalizeFlag(const QString &input)
{
    return input.trimmed();
}

bool FlagChecker::isValidFlagFormat(const QString &input)
{
    const QString trimmed = normalizeFlag(input);
    return trimmed.startsWith(QStringLiteral("FLAG{"))
        && trimmed.endsWith(QLatin1Char('}'))
        && trimmed.size() > 6;
}

bool FlagChecker::isValidSha256Hex(const QString &hashHex)
{
    if (hashHex.size() != 64) {
        return false;
    }
    for (const QChar ch : hashHex) {
        const ushort u = ch.unicode();
        const bool isHex = (u >= '0' && u <= '9')
            || (u >= 'a' && u <= 'f')
            || (u >= 'A' && u <= 'F');
        if (!isHex) {
            return false;
        }
    }
    return true;
}

QString FlagChecker::sha256Hex(const QByteArray &data)
{
    // Lowercase hex matches the stored challenge flagHash format.
    const QByteArray digest = QCryptographicHash::hash(data, QCryptographicHash::Sha256);
    return QString::fromLatin1(digest.toHex());
}

QString FlagChecker::hashFlag(const QString &flag)
{
    return sha256Hex(normalizeFlag(flag).toUtf8());
}

FlagChecker::CheckResult FlagChecker::verifyFlag(const QString &submittedFlag,
                                                   const QString &expectedHashHex)
{
    if (!isValidSha256Hex(expectedHashHex)) {
        return {false, false, QStringLiteral("Expected flag hash is not a valid 64-character SHA-256 hex digest.")};
    }

    const QString trimmed = normalizeFlag(submittedFlag);
    if (trimmed.isEmpty()) {
        return {false, false, QStringLiteral("Please enter a flag.")};
    }

    if (!isValidFlagFormat(trimmed)) {
        return {false, false, QStringLiteral("Flag must follow the format FLAG{...}.")};
    }

    // Compare SHA-256 of the case-sensitive trimmed UTF-8 flag against the stored lowercase digest.
    const QString actualHash = sha256Hex(trimmed.toUtf8());
    const bool matched = (actualHash == expectedHashHex.toLower());
    return {matched, true, QString()};
}

bool FlagChecker::checkFlag(const QString &submittedFlag, const QString &expectedHashHex)
{
    return verifyFlag(submittedFlag, expectedHashHex).matched;
}
