#pragma once

#include <QByteArray>
#include <QString>

class FlagChecker
{
public:
    struct CheckResult
    {
        bool matched = false;
        bool validInput = false;
        QString errorMessage;
    };

    static QString normalizeFlag(const QString &input);
    static bool isValidFlagFormat(const QString &input);
    static bool isValidSha256Hex(const QString &hashHex);

    static QString sha256Hex(const QByteArray &data);
    static QString hashFlag(const QString &flag);

    static CheckResult verifyFlag(const QString &submittedFlag, const QString &expectedHashHex);
    static bool checkFlag(const QString &submittedFlag, const QString &expectedHashHex);
};
