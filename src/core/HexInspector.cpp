#include "core/HexInspector.h"

#include <QFile>
#include <QFileInfo>

HexInspector::LoadResult HexInspector::loadFile(const QString &filePath)
{
    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile()) {
        return {false, {}, QStringLiteral("File '%1' does not exist.").arg(filePath)};
    }

    if (info.size() > kMaxFileSizeBytes) {
        return {false, {},
                QStringLiteral("File '%1' (%2 bytes) exceeds the 5 MB (%3 bytes) hex viewer limit.")
                    .arg(info.fileName())
                    .arg(info.size())
                    .arg(kMaxFileSizeBytes)};
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return {false, {}, QStringLiteral("Failed to open '%1': %2").arg(filePath, file.errorString())};
    }

    return {true, file.readAll(), QString()};
}

QList<HexInspector::Line> HexInspector::formatLines(const QByteArray &data, int bytesPerLine)
{
    QList<Line> lines;
    if (bytesPerLine <= 0 || data.isEmpty()) {
        return lines;
    }

    const qsizetype total = data.size();
    lines.reserve((total + bytesPerLine - 1) / bytesPerLine);

    for (qsizetype offset = 0; offset < total; offset += bytesPerLine) {
        Line line;
        line.offset = static_cast<qint64>(offset);
        line.offsetHex = QStringLiteral("%1").arg(offset, 8, 16, QLatin1Char('0'));

        QString hex;
        QString ascii;
        hex.reserve(bytesPerLine * 3);
        ascii.reserve(bytesPerLine);

        for (int col = 0; col < bytesPerLine; ++col) {
            if (col > 0) {
                hex.append(QLatin1Char(' '));
            }
            if (offset + col < total) {
                const unsigned char byte = static_cast<unsigned char>(data.at(offset + col));
                hex.append(QStringLiteral("%1").arg(byte, 2, 16, QLatin1Char('0')));
                ascii.append((byte >= 0x20 && byte <= 0x7E) ? QChar::fromLatin1(static_cast<char>(byte))
                                                            : QLatin1Char('.'));
            } else {
                hex.append(QStringLiteral("  "));
            }
        }

        line.hexColumns = hex;
        line.asciiColumn = ascii;
        lines.append(line);
    }

    return lines;
}

QString HexInspector::formatDump(const QByteArray &data, int bytesPerLine)
{
    const QList<Line> lines = formatLines(data, bytesPerLine);
    if (lines.isEmpty()) {
        return QString();
    }

    QStringList out;
    out.reserve(lines.size());
    for (const Line &line : lines) {
        out.append(QStringLiteral("%1  %2  |%3|")
                       .arg(line.offsetHex, line.hexColumns, line.asciiColumn));
    }
    return out.join(QLatin1Char('\n'));
}
