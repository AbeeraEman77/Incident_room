#pragma once

#include <QByteArray>
#include <QString>

class Decoder
{
public:
    struct Result
    {
        bool ok = false;
        QByteArray output;
        QString errorMessage;
    };

    static Result base64Encode(const QByteArray &input);
    static Result base64Decode(const QByteArray &input);

    static Result caesarEncode(const QByteArray &input, int shift);
    static Result caesarDecode(const QByteArray &input, int shift);

    static Result xorWithKey(const QByteArray &input, const QString &key);
};
