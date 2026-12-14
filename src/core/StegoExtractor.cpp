#include "core/StegoExtractor.h"

#include <QByteArray>
#include <QDir>
#include <QFileInfo>
#include <QImageReader>
#include <QStringConverter>

namespace {

constexpr quint64 kHeaderBits = 32ULL;

void writeBitAtIndex(QImage &rgbImage, quint64 bitIndex, int bit)
{
    const quint64 pixelIndex = bitIndex / 3ULL;
    const int channel = static_cast<int>(bitIndex % 3ULL);
    const int y = static_cast<int>(pixelIndex / static_cast<quint64>(rgbImage.width()));
    const int x = static_cast<int>(pixelIndex % static_cast<quint64>(rgbImage.width()));

    uchar *row = rgbImage.scanLine(y);
    uchar &component = row[x * 3 + channel];
    component = static_cast<uchar>((component & 0xFEU) | (bit & 1));
}

int readBitAtIndex(const QImage &rgbImage, quint64 bitIndex)
{
    const quint64 pixelIndex = bitIndex / 3ULL;
    const int channel = static_cast<int>(bitIndex % 3ULL);
    const int y = static_cast<int>(pixelIndex / static_cast<quint64>(rgbImage.width()));
    const int x = static_cast<int>(pixelIndex % static_cast<quint64>(rgbImage.width()));

    const uchar *row = rgbImage.constScanLine(y);
    return row[x * 3 + channel] & 1;
}

quint64 totalCapacityBits(const QImage &image)
{
    if (image.isNull() || image.width() <= 0 || image.height() <= 0) {
        return 0;
    }
    return static_cast<quint64>(image.width()) * static_cast<quint64>(image.height()) * 3ULL;
}

} // namespace

quint64 StegoExtractor::maxPayloadBytes(const QImage &image)
{
    const quint64 bits = totalCapacityBits(image);
    if (bits <= kHeaderBits) {
        return 0;
    }
    return (bits - kHeaderBits) / 8ULL;
}

StegoExtractor::EmbedResult StegoExtractor::embedText(const QImage &coverImage, const QString &text)
{
    if (coverImage.isNull() || coverImage.width() <= 0 || coverImage.height() <= 0) {
        return {false, {}, QStringLiteral("Cover image is empty or invalid.")};
    }

    const QByteArray utf8 = text.toUtf8();
    const quint64 capacity = maxPayloadBytes(coverImage);
    if (totalCapacityBits(coverImage) < kHeaderBits) {
        return {false, {}, QStringLiteral("Cover image is too small to store the 32-bit steganography header.")};
    }
    if (static_cast<quint64>(utf8.size()) > capacity) {
        return {false, {},
                QStringLiteral("Payload (%1 bytes) exceeds image capacity (%2 bytes).")
                    .arg(utf8.size())
                    .arg(capacity)};
    }

    // Convert to 24-bit RGB888 so R, G, B LSBs are stored directly without alpha premultiplication.
    QImage stego = coverImage.convertToFormat(QImage::Format_RGB888);
    if (stego.isNull()) {
        return {false, {}, QStringLiteral("Failed to convert cover image to RGB888 format.")};
    }

    const quint32 len = static_cast<quint32>(utf8.size());
    QByteArray fullPayload;
    fullPayload.reserve(4 + utf8.size());
    // Big-endian 32-bit byte length header followed by UTF-8 payload bytes.
    fullPayload.append(static_cast<char>((len >> 24) & 0xFFU));
    fullPayload.append(static_cast<char>((len >> 16) & 0xFFU));
    fullPayload.append(static_cast<char>((len >> 8) & 0xFFU));
    fullPayload.append(static_cast<char>(len & 0xFFU));
    fullPayload.append(utf8);

    quint64 bitCursor = 0;
    for (qsizetype i = 0; i < fullPayload.size(); ++i) {
        const unsigned char byte = static_cast<unsigned char>(fullPayload.at(i));
        for (int b = 7; b >= 0; --b) {
            const int bit = (byte >> b) & 1;
            writeBitAtIndex(stego, bitCursor++, bit);
        }
    }

    return {true, stego, QString()};
}

bool StegoExtractor::embedTextToFile(const QImage &coverImage,
                                     const QString &text,
                                     const QString &outputPngPath,
                                     QString *errorMessage)
{
    if (QFileInfo(outputPngPath).suffix().compare(QStringLiteral("png"), Qt::CaseInsensitive) != 0) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Stego output must be a .png file.");
        }
        return false;
    }

    const EmbedResult res = embedText(coverImage, text);
    if (!res.ok) {
        if (errorMessage != nullptr) {
            *errorMessage = res.errorMessage;
        }
        return false;
    }

    const QFileInfo outInfo(outputPngPath);
    if (!QDir().mkpath(outInfo.absolutePath())) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Failed to create output directory '%1'.").arg(outInfo.absolutePath());
        }
        return false;
    }

    if (!res.image.save(outputPngPath, "PNG")) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Failed to save PNG image '%1'.").arg(outputPngPath);
        }
        return false;
    }

    return true;
}

StegoExtractor::ExtractResult StegoExtractor::extractText(const QImage &image)
{
    if (image.isNull() || image.width() <= 0 || image.height() <= 0) {
        return {false, {}, 0, QStringLiteral("Image is empty or invalid.")};
    }

    const quint64 bitsAvailable = totalCapacityBits(image);
    if (bitsAvailable < kHeaderBits) {
        return {false, {}, 0, QStringLiteral("Image is too small to hold a 32-bit length header.")};
    }

    const QImage rgb = image.convertToFormat(QImage::Format_RGB888);
    if (rgb.isNull()) {
        return {false, {}, 0, QStringLiteral("Failed to convert image to RGB888 format.")};
    }

    // Read 32-bit big-endian payload byte count, most significant bit first across R, G, B LSBs.
    quint32 payloadLen = 0;
    for (quint64 bitIdx = 0; bitIdx < kHeaderBits; ++bitIdx) {
        payloadLen = (payloadLen << 1) | static_cast<quint32>(readBitAtIndex(rgb, bitIdx));
    }

    const quint64 capacityBytes = (bitsAvailable - kHeaderBits) / 8ULL;
    if (static_cast<quint64>(payloadLen) > capacityBytes) {
        return {false, {}, payloadLen,
                QStringLiteral("Declared stego payload length (%1 bytes) exceeds image capacity (%2 bytes).")
                    .arg(payloadLen)
                    .arg(capacityBytes)};
    }

    QByteArray payload(static_cast<qsizetype>(payloadLen), Qt::Uninitialized);
    quint64 bitCursor = kHeaderBits;
    for (quint32 i = 0; i < payloadLen; ++i) {
        unsigned char byte = 0;
        for (int b = 0; b < 8; ++b) {
            byte = static_cast<unsigned char>((byte << 1) | readBitAtIndex(rgb, bitCursor++));
        }
        payload[static_cast<qsizetype>(i)] = static_cast<char>(byte);
    }

    QStringDecoder utf8Decoder(QStringConverter::Utf8, QStringConverter::Flag::Stateless);
    const QString decodedText = utf8Decoder(payload);
    if (utf8Decoder.hasError()) {
        return {false, {}, payloadLen,
                QStringLiteral("Extracted payload is not valid UTF-8 text (image may not contain hidden UTF-8 text).")};
    }

    return {true, decodedText, payloadLen, QString()};
}

StegoExtractor::ExtractResult StegoExtractor::extractTextFromFile(const QString &pngFilePath)
{
    const QFileInfo info(pngFilePath);
    if (!info.exists() || !info.isFile()) {
        return {false, {}, 0, QStringLiteral("PNG file '%1' does not exist.").arg(pngFilePath)};
    }

    QImageReader reader(pngFilePath);
    const QByteArray format = reader.format().toLower();
    if (format != QByteArrayLiteral("png")) {
        return {false, {}, 0, QStringLiteral("Stego extractor supports PNG images only (got '%1').")
                                  .arg(QString::fromLatin1(format.isEmpty() ? QByteArrayLiteral("unknown") : format))};
    }

    const QImage image = reader.read();
    if (image.isNull()) {
        return {false, {}, 0,
                QStringLiteral("Failed to read PNG '%1': %2").arg(pngFilePath, reader.errorString())};
    }

    return extractText(image);
}
