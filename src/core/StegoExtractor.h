#pragma once

#include <QImage>
#include <QString>

class StegoExtractor
{
public:
    struct EmbedResult
    {
        bool ok = false;
        QImage image;
        QString errorMessage;
    };

    struct ExtractResult
    {
        bool ok = false;
        QString text;
        quint32 payloadBytes = 0;
        QString errorMessage;
    };

    static quint64 maxPayloadBytes(const QImage &image);

    static EmbedResult embedText(const QImage &coverImage, const QString &text);
    static bool embedTextToFile(const QImage &coverImage,
                                const QString &text,
                                const QString &outputPngPath,
                                QString *errorMessage = nullptr);

    static ExtractResult extractText(const QImage &image);
    static ExtractResult extractTextFromFile(const QString &pngFilePath);
};
