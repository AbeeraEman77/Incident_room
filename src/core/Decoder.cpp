#include "core/Decoder.h"

namespace {
int normalizeShift(int shift)
{
    const int mod = shift % 26;
    return (mod < 0) ? (mod + 26) : mod;
}
} // namespace

Decoder::Result Decoder::base64Encode(const QByteArray &input)
{
    return {true, input.toBase64(), QString()};
}

Decoder::Result Decoder::base64Decode(const QByteArray &input)
{
    QByteArray normalized = input.trimmed();
    normalized.replace('\r', "");
    normalized.replace('\n', "");

    if ((normalized.size() % 4) != 0) {
        return {false, {}, QStringLiteral("Invalid Base64 input length.")};
    }

    const QByteArray::FromBase64Result decoded = QByteArray::fromBase64Encoding(
        normalized, QByteArray::Base64Encoding | QByteArray::AbortOnBase64DecodingErrors);

    switch (decoded.decodingStatus) {
    case QByteArray::Base64DecodingStatus::Ok:
        return {true, decoded.decoded, QString()};
    case QByteArray::Base64DecodingStatus::IllegalInputLength:
        return {false, {}, QStringLiteral("Invalid Base64 input length.")};
    case QByteArray::Base64DecodingStatus::IllegalCharacter:
        return {false, {}, QStringLiteral("Base64 input contains an illegal character.")};
    case QByteArray::Base64DecodingStatus::IllegalPadding:
        return {false, {}, QStringLiteral("Base64 input has invalid '=' padding.")};
    }

    return {false, {}, QStringLiteral("Failed to decode Base64 input.")};
}

Decoder::Result Decoder::caesarEncode(const QByteArray &input, int shift)
{
    const int normalizedShift = normalizeShift(shift);
    QByteArray out = input;

    for (qsizetype i = 0; i < out.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(out.at(i));
        if (c >= 'A' && c <= 'Z') {
            out[i] = static_cast<char>('A' + ((c - 'A' + normalizedShift) % 26));
        } else if (c >= 'a' && c <= 'z') {
            out[i] = static_cast<char>('a' + ((c - 'a' + normalizedShift) % 26));
        }
    }

    return {true, out, QString()};
}

Decoder::Result Decoder::caesarDecode(const QByteArray &input, int shift)
{
    return caesarEncode(input, -normalizeShift(shift));
}

Decoder::Result Decoder::xorWithKey(const QByteArray &input, const QString &key)
{
    const QByteArray keyBytes = key.toUtf8();
    if (keyBytes.isEmpty()) {
        return {false, {}, QStringLiteral("XOR key cannot be empty.")};
    }

    // Repeat UTF-8 key bytes across raw input bytes so encode/decode are identical and binary-safe.
    QByteArray out(input.size(), Qt::Uninitialized);
    const qsizetype keyLen = keyBytes.size();
    for (qsizetype i = 0; i < input.size(); ++i) {
        out[i] = static_cast<char>(input.at(i) ^ keyBytes.at(i % keyLen));
    }

    return {true, out, QString()};
}
