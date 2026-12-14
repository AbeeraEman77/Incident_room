#include "core/LogAnalyzer.h"

#include <algorithm>

#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QTextStream>

namespace {

constexpr qint64 kMaxLogFileBytes = 20 * 1024 * 1024;

QString extractFirstValidIpv4(const QString &text)
{
    static const QRegularExpression fromIpRe(
        QStringLiteral("\\bfrom\\s+(\\d{1,3}(?:\\.\\d{1,3}){3})\\b"));
    const QRegularExpressionMatch fromMatch = fromIpRe.match(text);
    if (fromMatch.hasMatch() && LogAnalyzer::isValidIpv4(fromMatch.captured(1))) {
        return fromMatch.captured(1);
    }

    static const QRegularExpression anyIpRe(
        QStringLiteral("\\b(\\d{1,3}(?:\\.\\d{1,3}){3})\\b"));
    QRegularExpressionMatchIterator it = anyIpRe.globalMatch(text);
    while (it.hasNext()) {
        const QString candidate = it.next().captured(1);
        if (LogAnalyzer::isValidIpv4(candidate)) {
            return candidate;
        }
    }
    return QString();
}

} // namespace

bool LogAnalyzer::loadFromFile(const QString &filePath, QString *errorMessage)
{
    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile()) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Log file '%1' does not exist.").arg(filePath);
        }
        return false;
    }

    if (info.size() > kMaxLogFileBytes) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Log file '%1' exceeds the 20 MB limit.").arg(filePath);
        }
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (errorMessage != nullptr) {
            *errorMessage =
                QStringLiteral("Failed to open log file '%1': %2").arg(filePath, file.errorString());
        }
        return false;
    }

    QTextStream stream(&file);
    loadFromText(stream.readAll());
    return true;
}

void LogAnalyzer::loadFromText(const QString &text)
{
    clear();

    const QStringList lines = text.split(QLatin1Char('\n'));
    // Strip trailing empty element caused by a final newline at EOF.
    const int count = (!lines.isEmpty() && lines.last().isEmpty())
        ? static_cast<int>(lines.size() - 1)
        : static_cast<int>(lines.size());

    m_entries.reserve(count);
    for (int i = 0; i < count; ++i) {
        QString line = lines.at(i);
        if (line.endsWith(QLatin1Char('\r'))) {
            line.chop(1);
        }
        const Entry entry = parseLine(line, i + 1);
        if (!entry.parsed && !line.trimmed().isEmpty()) {
            ++m_malformedCount;
        }
        m_entries.append(entry);
    }
}

void LogAnalyzer::clear()
{
    m_entries.clear();
    m_malformedCount = 0;
}

QList<LogAnalyzer::Entry> LogAnalyzer::entries() const
{
    return m_entries;
}

int LogAnalyzer::lineCount() const
{
    return static_cast<int>(m_entries.size());
}

int LogAnalyzer::malformedLineCount() const
{
    return m_malformedCount;
}

QList<LogAnalyzer::Entry> LogAnalyzer::filter(const FilterOptions &options) const
{
    const QString textQuery = options.textQuery.trimmed();
    const QString ipFilter = options.ipAddress.trimmed();
    const bool exactIpMatch = !ipFilter.isEmpty() && isValidIpv4(ipFilter);

    QList<Entry> matched;
    for (const Entry &entry : m_entries) {
        if (options.status != AuthStatus::All && entry.status != options.status) {
            continue;
        }
        if (!ipFilter.isEmpty()) {
            if (exactIpMatch) {
                if (entry.ipAddress != ipFilter) {
                    continue;
                }
            } else if (!entry.ipAddress.contains(ipFilter, Qt::CaseInsensitive)) {
                continue;
            }
        }
        if (!textQuery.isEmpty()
            && !entry.rawLine.contains(textQuery, Qt::CaseInsensitive)) {
            continue;
        }
        matched.append(entry);
    }
    return matched;
}

QList<LogAnalyzer::IpFailureCount> LogAnalyzer::failedLoginCounts() const
{
    QMap<QString, IpFailureCount> counts;
    for (const Entry &entry : m_entries) {
        if (entry.ipAddress.isEmpty()) {
            continue;
        }
        if (entry.status == AuthStatus::Failure) {
            IpFailureCount &item = counts[entry.ipAddress];
            item.ipAddress = entry.ipAddress;
            item.failureCount += 1;
        } else if (entry.status == AuthStatus::Success && counts.contains(entry.ipAddress)) {
            counts[entry.ipAddress].successCount += 1;
        }
    }

    // Re-scan successes for IPs whose success appeared in counts or to keep successCount exact.
    for (auto it = counts.begin(); it != counts.end(); ++it) {
        it->successCount = 0;
    }
    for (const Entry &entry : m_entries) {
        if (!entry.ipAddress.isEmpty() && entry.status == AuthStatus::Success
            && counts.contains(entry.ipAddress)) {
            counts[entry.ipAddress].successCount += 1;
        }
    }

    QList<IpFailureCount> list = counts.values();
    std::sort(list.begin(), list.end(),
              [](const IpFailureCount &a, const IpFailureCount &b) {
                  if (a.failureCount != b.failureCount) {
                      return a.failureCount > b.failureCount;
                  }
                  return a.ipAddress < b.ipAddress;
              });
    return list;
}

QMap<QString, int> LogAnalyzer::failureCountMap() const
{
    QMap<QString, int> map;
    for (const Entry &entry : m_entries) {
        if (!entry.ipAddress.isEmpty() && entry.status == AuthStatus::Failure) {
            map[entry.ipAddress] = map.value(entry.ipAddress, 0) + 1;
        }
    }
    return map;
}

QStringList LogAnalyzer::distinctIpAddresses() const
{
    QSet<QString> unique;
    for (const Entry &entry : m_entries) {
        if (!entry.ipAddress.isEmpty()) {
            unique.insert(entry.ipAddress);
        }
    }
    QStringList list = unique.values();
    std::sort(list.begin(), list.end());
    return list;
}

bool LogAnalyzer::isValidIpv4(const QString &ip)
{
    const QStringList parts = ip.split(QLatin1Char('.'));
    if (parts.size() != 4) {
        return false;
    }
    for (const QString &part : parts) {
        if (part.isEmpty() || part.size() > 3) {
            return false;
        }
        bool ok = false;
        const int octet = part.toInt(&ok);
        if (!ok || octet < 0 || octet > 255) {
            return false;
        }
    }
    return true;
}

QString LogAnalyzer::statusToString(AuthStatus status)
{
    switch (status) {
    case AuthStatus::All:
        return QStringLiteral("All");
    case AuthStatus::Success:
        return QStringLiteral("Success");
    case AuthStatus::Failure:
        return QStringLiteral("Failure");
    case AuthStatus::Other:
        return QStringLiteral("Other");
    }
    return QStringLiteral("Other");
}

LogAnalyzer::Entry LogAnalyzer::parseLine(const QString &line, int lineNumber)
{
    Entry entry;
    entry.lineNumber = lineNumber;
    entry.rawLine = line;

    static const QRegularExpression syslogRe(
        QStringLiteral("^([A-Z][a-z]{2}\\s+\\d{1,2}\\s+\\d{2}:\\d{2}:\\d{2})\\s+(\\S+)\\s+([^:\\[\\s]+)(?:\\[\\d+\\])?:\\s+(.*)$"));
    const QRegularExpressionMatch syslogMatch = syslogRe.match(line);

    QString message = line;
    if (syslogMatch.hasMatch()) {
        entry.parsed = true;
        entry.timestamp = syslogMatch.captured(1);
        entry.host = syslogMatch.captured(2);
        entry.service = syslogMatch.captured(3);
        message = syslogMatch.captured(4);
    }

    const QString lowerMsg = message.toLower();
    if (lowerMsg.contains(QStringLiteral("failed password"))
        || lowerMsg.contains(QStringLiteral("failed publickey"))
        || lowerMsg.contains(QStringLiteral("authentication failure"))) {
        entry.status = AuthStatus::Failure;
    } else if (lowerMsg.contains(QStringLiteral("accepted password"))
               || lowerMsg.contains(QStringLiteral("accepted publickey"))
               || lowerMsg.contains(QStringLiteral("accepted keyboard-interactive"))) {
        entry.status = AuthStatus::Success;
    } else {
        entry.status = AuthStatus::Other;
    }

    entry.ipAddress = extractFirstValidIpv4(message);

    static const QRegularExpression userRe(
        QStringLiteral("\\bfor\\s+(?:invalid\\s+user\\s+)?(\\S+)\\s+from\\s+\\d{1,3}(?:\\.\\d{1,3}){3}\\b"));
    const QRegularExpressionMatch userMatch = userRe.match(message);
    if (userMatch.hasMatch()) {
        entry.username = userMatch.captured(1);
    }

    return entry;
}
