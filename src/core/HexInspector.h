#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

class HexInspector
{
public:
    static constexpr qint64 kMaxFileSizeBytes = 5LL * 1024LL * 1024LL;

    struct LoadResult
    {
        bool ok = false;
        QByteArray data;
        QString errorMessage;
    };

    struct Line
    {
        qint64 offset = 0;
        QString offsetHex;
        QString hexColumns;
        QString asciiColumn;
    };

    static LoadResult loadFile(const QString &filePath);
    static QList<Line> formatLines(const QByteArray &data, int bytesPerLine = 16);
    static QString formatDump(const QByteArray &data, int bytesPerLine = 16);
};
