#pragma once

#include <QList>
#include <QMap>
#include <QString>

class LogAnalyzer
{
public:
    enum class AuthStatus
    {
        All,
        Success,
        Failure,
        Other
    };

    struct Entry
    {
        int lineNumber = 0;
        QString rawLine;
        QString timestamp;
        QString host;
        QString service;
        QString username;
        QString ipAddress;
        AuthStatus status = AuthStatus::Other;
        bool parsed = false;
    };

    struct FilterOptions
    {
        QString textQuery;
        QString ipAddress;
        AuthStatus status = AuthStatus::All;
    };

    struct IpFailureCount
    {
        QString ipAddress;
        int failureCount = 0;
        int successCount = 0;
    };

    bool loadFromFile(const QString &filePath, QString *errorMessage = nullptr);
    void loadFromText(const QString &text);
    void clear();

    QList<Entry> entries() const;
    int lineCount() const;
    int malformedLineCount() const;

    QList<Entry> filter(const FilterOptions &options) const;
    QList<IpFailureCount> failedLoginCounts() const;
    QMap<QString, int> failureCountMap() const;
    QStringList distinctIpAddresses() const;

    static bool isValidIpv4(const QString &ip);
    static QString statusToString(AuthStatus status);

private:
    static Entry parseLine(const QString &line, int lineNumber);

    QList<Entry> m_entries;
    int m_malformedCount = 0;
};
