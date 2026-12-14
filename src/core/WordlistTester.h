#pragma once

#include <atomic>
#include <functional>
#include <memory>

#include <QFutureWatcher>
#include <QObject>
#include <QString>

class WordlistTester : public QObject
{
    Q_OBJECT

public:
    enum class Status
    {
        Found,
        NotFound,
        Cancelled,
        EmptyFile,
        Error
    };

    struct Result
    {
        Status status = Status::Error;
        QString matchedPassword;
        int testedCount = 0;
        int totalCount = 0;
        QString errorMessage;
    };

    explicit WordlistTester(QObject *parent = nullptr);
    ~WordlistTester() override;

    static Result searchWordlistSync(const QString &wordlistPath,
                                     const QString &targetHashHex,
                                     const std::atomic<bool> *cancelFlag = nullptr,
                                     const std::function<void(int, int)> &progressCallback = nullptr);

    bool startSearch(const QString &wordlistPath, const QString &targetHashHex);
    void cancel();
    bool isRunning() const;

signals:
    void progressChanged(int processed, int total);
    void searchFinished(const WordlistTester::Result &result);

private slots:
    void onWatcherFinished();

private:
    QFutureWatcher<Result> m_watcher;
    std::shared_ptr<std::atomic<bool>> m_cancelRequested;
};

Q_DECLARE_METATYPE(WordlistTester::Result)
