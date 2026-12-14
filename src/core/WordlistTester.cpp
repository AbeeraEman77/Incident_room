#include "core/WordlistTester.h"

#include <QFile>
#include <QFileInfo>
#include <QMetaObject>
#include <QPointer>
#include <QStringList>
#include <QTextStream>
#include <QtConcurrent/QtConcurrentRun>

#include "core/FlagChecker.h"

WordlistTester::WordlistTester(QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<WordlistTester::Result>("WordlistTester::Result");
    connect(&m_watcher, &QFutureWatcher<Result>::finished,
            this, &WordlistTester::onWatcherFinished);
}

WordlistTester::~WordlistTester()
{
    if (m_watcher.isRunning()) {
        cancel();
        m_watcher.waitForFinished();
    }
}

WordlistTester::Result WordlistTester::searchWordlistSync(
    const QString &wordlistPath,
    const QString &targetHashHex,
    const std::atomic<bool> *cancelFlag,
    const std::function<void(int, int)> &progressCallback)
{
    const QString normalizedTarget = targetHashHex.trimmed().toLower();
    if (!FlagChecker::isValidSha256Hex(normalizedTarget)) {
        return {Status::Error, {}, 0, 0,
                QStringLiteral("Target hash must be a 64-character SHA-256 hex digest.")};
    }

    const QFileInfo info(wordlistPath);
    if (!info.exists() || !info.isFile()) {
        return {Status::Error, {}, 0, 0,
                QStringLiteral("Wordlist file '%1' does not exist.").arg(wordlistPath)};
    }

    QFile file(wordlistPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {Status::Error, {}, 0, 0,
                QStringLiteral("Failed to open wordlist '%1': %2").arg(wordlistPath, file.errorString())};
    }

    QStringList candidates;
    QTextStream stream(&file);
    while (!stream.atEnd()) {
        if (cancelFlag != nullptr && cancelFlag->load()) {
            return {Status::Cancelled, {}, 0, 0, QStringLiteral("Wordlist search cancelled.")};
        }
        QString line = stream.readLine();
        if (line.endsWith(QLatin1Char('\r'))) {
            line.chop(1);
        }
        if (!line.isEmpty()) {
            candidates.append(line);
        }
    }

    if (candidates.isEmpty()) {
        return {Status::EmptyFile, {}, 0, 0, QStringLiteral("Wordlist file is empty.")};
    }

    const int total = static_cast<int>(candidates.size());
    // Throttle UI progress signals on large wordlists so the event loop is not flooded.
    const int progressStep = (total > 1000) ? qMax(1, total / 100) : 1;

    for (int i = 0; i < total; ++i) {
        if (cancelFlag != nullptr && cancelFlag->load()) {
            if (progressCallback) {
                progressCallback(i, total);
            }
            return {Status::Cancelled, {}, i, total, QStringLiteral("Wordlist search cancelled.")};
        }

        const QString &candidate = candidates.at(i);
        const QString candidateHash = FlagChecker::sha256Hex(candidate.toUtf8());
        if (candidateHash == normalizedTarget) {
            if (progressCallback) {
                progressCallback(i + 1, total);
            }
            return {Status::Found, candidate, i + 1, total, QString()};
        }

        if (progressCallback && (((i + 1) % progressStep) == 0 || (i + 1) == total)) {
            progressCallback(i + 1, total);
        }
    }

    return {Status::NotFound, {}, total, total,
            QStringLiteral("No password in the wordlist matched the target hash.")};
}

bool WordlistTester::startSearch(const QString &wordlistPath, const QString &targetHashHex)
{
    if (isRunning()) {
        return false;
    }

    m_cancelRequested = std::make_shared<std::atomic<bool>>(false);
    const std::shared_ptr<std::atomic<bool>> cancelPtr = m_cancelRequested;
    QPointer<WordlistTester> guard(this);

    auto future = QtConcurrent::run([wordlistPath, targetHashHex, cancelPtr, guard]() -> Result {
        return searchWordlistSync(
            wordlistPath,
            targetHashHex,
            cancelPtr.get(),
            [guard](int processed, int total) {
                if (guard != nullptr) {
                    QMetaObject::invokeMethod(
                        guard,
                        [guard, processed, total]() {
                            if (guard != nullptr) {
                                emit guard->progressChanged(processed, total);
                            }
                        },
                        Qt::QueuedConnection);
                }
            });
    });

    m_watcher.setFuture(future);
    return true;
}

void WordlistTester::cancel()
{
    if (m_cancelRequested) {
        m_cancelRequested->store(true);
    }
}

bool WordlistTester::isRunning() const
{
    return m_watcher.isRunning();
}

void WordlistTester::onWatcherFinished()
{
    emit searchFinished(m_watcher.result());
}
