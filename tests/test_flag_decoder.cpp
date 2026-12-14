#include <QtTest/QtTest>

#include "core/Decoder.h"
#include "core/FlagChecker.h"

class TestFlagDecoder : public QObject
{
    Q_OBJECT

private slots:
    void sha256KnownVectors();
    void flagTrimmingAndCaseSensitivity();
    void flagValidationAndBadInputs();

    void base64RoundTripsAndBinaryBytes();
    void base64BadInputs();

    void caesarRoundTripsAndNonLetters();
    void xorRoundTripsBinaryAndBadKey();
    void chainedPipelineRoundTrip();
};

void TestFlagDecoder::sha256KnownVectors()
{
    QCOMPARE(FlagChecker::sha256Hex(QByteArrayLiteral("abc")),
             QStringLiteral("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    QCOMPARE(FlagChecker::sha256Hex(QByteArray()),
             QStringLiteral("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));

    const QByteArray binaryData("\x00\x01\xff\x7f", 4);
    const QString binaryHash = FlagChecker::sha256Hex(binaryData);
    QCOMPARE(binaryHash.size(), 64);
    QVERIFY(FlagChecker::isValidSha256Hex(binaryHash));
}

void TestFlagDecoder::flagTrimmingAndCaseSensitivity()
{
    const QString canonical = QStringLiteral("FLAG{Test_Case_123}");
    const QString expectedHash = FlagChecker::hashFlag(canonical);
    QCOMPARE(expectedHash.size(), 64);

    QVERIFY(FlagChecker::checkFlag(canonical, expectedHash));
    QVERIFY(FlagChecker::checkFlag(QStringLiteral("  \t\n FLAG{Test_Case_123} \r\n "), expectedHash));

    QVERIFY(!FlagChecker::checkFlag(QStringLiteral("flag{Test_Case_123}"), expectedHash));
    QVERIFY(!FlagChecker::checkFlag(QStringLiteral("FLAG{test_case_123}"), expectedHash));
    QVERIFY(!FlagChecker::checkFlag(QStringLiteral("FLAG{Wrong_Answer}"), expectedHash));

    const auto okResult = FlagChecker::verifyFlag(QStringLiteral(" FLAG{Test_Case_123} "), expectedHash);
    QVERIFY(okResult.validInput);
    QVERIFY(okResult.matched);
    QVERIFY(okResult.errorMessage.isEmpty());

    const auto wrongResult = FlagChecker::verifyFlag(QStringLiteral("FLAG{other}"), expectedHash);
    QVERIFY(wrongResult.validInput);
    QVERIFY(!wrongResult.matched);
    QVERIFY(wrongResult.errorMessage.isEmpty());
}

void TestFlagDecoder::flagValidationAndBadInputs()
{
    const QString validHash = FlagChecker::hashFlag(QStringLiteral("FLAG{ok}"));

    const auto emptyRes = FlagChecker::verifyFlag(QStringLiteral("   "), validHash);
    QVERIFY(!emptyRes.validInput);
    QVERIFY(!emptyRes.matched);
    QVERIFY(!emptyRes.errorMessage.isEmpty());

    const auto missingPrefix = FlagChecker::verifyFlag(QStringLiteral("ok}"), validHash);
    QVERIFY(!missingPrefix.validInput);
    QVERIFY(!missingPrefix.matched);

    const auto emptyBody = FlagChecker::verifyFlag(QStringLiteral("FLAG{}"), validHash);
    QVERIFY(!emptyBody.validInput);
    QVERIFY(!emptyBody.matched);

    const auto badHashLen = FlagChecker::verifyFlag(QStringLiteral("FLAG{ok}"), QStringLiteral("abcd"));
    QVERIFY(!badHashLen.validInput);
    QVERIFY(!badHashLen.matched);
    QVERIFY(!badHashLen.errorMessage.isEmpty());

    const QString nonHex(64, QLatin1Char('z'));
    const auto badHashChar = FlagChecker::verifyFlag(QStringLiteral("FLAG{ok}"), nonHex);
    QVERIFY(!badHashChar.validInput);
    QVERIFY(!badHashChar.matched);
}

void TestFlagDecoder::base64RoundTripsAndBinaryBytes()
{
    const QByteArray text = QByteArrayLiteral("Incident Room!");
    const auto encText = Decoder::base64Encode(text);
    QVERIFY(encText.ok);
    QCOMPARE(encText.output, QByteArrayLiteral("SW5jaWRlbnQgUm9vbSE="));

    const auto decText = Decoder::base64Decode(QByteArrayLiteral("  SW5jaWRl\n\rbnQgUm9vbSE= \n"));
    QVERIFY(decText.ok);
    QCOMPARE(decText.output, text);

    QByteArray allBytes;
    allBytes.reserve(256);
    for (int i = 0; i < 256; ++i) {
        allBytes.append(static_cast<char>(i));
    }
    const auto encBin = Decoder::base64Encode(allBytes);
    QVERIFY(encBin.ok);
    const auto decBin = Decoder::base64Decode(encBin.output);
    QVERIFY(decBin.ok);
    QCOMPARE(decBin.output, allBytes);

    const auto encEmpty = Decoder::base64Encode(QByteArray());
    QVERIFY(encEmpty.ok);
    QVERIFY(encEmpty.output.isEmpty());
    const auto decEmpty = Decoder::base64Decode(QByteArray());
    QVERIFY(decEmpty.ok);
    QVERIFY(decEmpty.output.isEmpty());
}

void TestFlagDecoder::base64BadInputs()
{
    const auto badChar = Decoder::base64Decode(QByteArrayLiteral("SW5$aWRl"));
    QVERIFY(!badChar.ok);
    QVERIFY(!badChar.errorMessage.isEmpty());

    const auto badSpace = Decoder::base64Decode(QByteArrayLiteral("SW5j aWRl"));
    QVERIFY(!badSpace.ok);
    QVERIFY(!badSpace.errorMessage.isEmpty());

    const auto badLen = Decoder::base64Decode(QByteArrayLiteral("abc"));
    QVERIFY(!badLen.ok);
    QVERIFY(!badLen.errorMessage.isEmpty());

    const auto badPad = Decoder::base64Decode(QByteArrayLiteral("ab=c"));
    QVERIFY(!badPad.ok);
    QVERIFY(!badPad.errorMessage.isEmpty());
}

void TestFlagDecoder::caesarRoundTripsAndNonLetters()
{
    const QByteArray sample = QByteArrayLiteral("Abc Xyz 123 !@# _\n\x00\xff");

    const auto enc3 = Decoder::caesarEncode(sample, 3);
    QVERIFY(enc3.ok);
    QCOMPARE(enc3.output.left(7), QByteArrayLiteral("Def Abc"));
    QCOMPARE(enc3.output.mid(7), sample.mid(7));

    const auto dec3 = Decoder::caesarDecode(enc3.output, 3);
    QVERIFY(dec3.ok);
    QCOMPARE(dec3.output, sample);

    const auto encNeg = Decoder::caesarEncode(sample, -29);
    QVERIFY(encNeg.ok);
    const auto decNeg = Decoder::caesarDecode(encNeg.output, -29);
    QVERIFY(decNeg.ok);
    QCOMPARE(decNeg.output, sample);

    const auto encZero = Decoder::caesarEncode(sample, 0);
    QVERIFY(encZero.ok);
    QCOMPARE(encZero.output, sample);
}

void TestFlagDecoder::xorRoundTripsBinaryAndBadKey()
{
    const QByteArray input("Hello\x00World\xff!", 13);
    const QString key = QStringLiteral("key");

    const auto enc = Decoder::xorWithKey(input, key);
    QVERIFY(enc.ok);
    QCOMPARE(enc.output.size(), input.size());
    QVERIFY(enc.output != input);

    const auto dec = Decoder::xorWithKey(enc.output, key);
    QVERIFY(dec.ok);
    QCOMPARE(dec.output, input);

    // Identical input and key yields all-zero non-printable bytes, which must round-trip cleanly.
    const auto selfXor = Decoder::xorWithKey(QByteArrayLiteral("secret"), QStringLiteral("secret"));
    QVERIFY(selfXor.ok);
    QCOMPARE(selfXor.output, QByteArray(6, '\0'));
    const auto selfRestore = Decoder::xorWithKey(selfXor.output, QStringLiteral("secret"));
    QVERIFY(selfRestore.ok);
    QCOMPARE(selfRestore.output, QByteArrayLiteral("secret"));

    const auto emptyKey = Decoder::xorWithKey(input, QString());
    QVERIFY(!emptyKey.ok);
    QVERIFY(!emptyKey.errorMessage.isEmpty());
}

void TestFlagDecoder::chainedPipelineRoundTrip()
{
    const QByteArray original = QByteArrayLiteral("Sample_Message-99");
    const QString key = QStringLiteral("Sample_Key");

    const auto step1 = Decoder::caesarEncode(original, 3);
    QVERIFY(step1.ok);
    const auto step2 = Decoder::xorWithKey(step1.output, key);
    QVERIFY(step2.ok);
    const auto step3 = Decoder::base64Encode(step2.output);
    QVERIFY(step3.ok);

    const auto rev1 = Decoder::base64Decode(step3.output);
    QVERIFY(rev1.ok);
    const auto rev2 = Decoder::xorWithKey(rev1.output, key);
    QVERIFY(rev2.ok);
    const auto rev3 = Decoder::caesarDecode(rev2.output, 3);
    QVERIFY(rev3.ok);
    QCOMPARE(rev3.output, original);
}

QTEST_MAIN(TestFlagDecoder)
#include "test_flag_decoder.moc"
