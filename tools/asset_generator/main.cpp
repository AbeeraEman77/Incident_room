#include <QColor>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QPen>
#include <QString>
#include <QStringList>
#include <QTextStream>

#include "core/Decoder.h"
#include "core/FlagChecker.h"
#include "core/StegoExtractor.h"

namespace {

bool writeUtf8File(const QString &filePath, const QByteArray &content, QString &errorOut)
{
    const QFileInfo info(filePath);
    if (!QDir().mkpath(info.absolutePath())) {
        errorOut = QStringLiteral("Failed to create directory '%1'.").arg(info.absolutePath());
        return false;
    }
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        errorOut = QStringLiteral("Failed to write '%1': %2").arg(filePath, file.errorString());
        return false;
    }
    if (file.write(content) != content.size()) {
        errorOut = QStringLiteral("Short write on '%1': %2").arg(filePath, file.errorString());
        return false;
    }
    return true;
}

QString formatSyslogTime(int totalSecondsFromStart)
{
    // Base timestamp: Oct 14 07:30:00 (deterministic on every run)
    const int baseSeconds = 7 * 3600 + 30 * 60;
    const int t = baseSeconds + totalSecondsFromStart;
    const int hh = (t / 3600) % 24;
    const int mm = (t / 60) % 60;
    const int ss = t % 60;
    return QStringLiteral("Oct 14 %1:%2:%3")
        .arg(hh, 2, 10, QLatin1Char('0'))
        .arg(mm, 2, 10, QLatin1Char('0'))
        .arg(ss, 2, 10, QLatin1Char('0'));
}

QByteArray buildChapter1AuthLog()
{
    QStringList lines;
    int sec = 0;
    int pid = 1100;

    const QStringList normalUsers = {
        QStringLiteral("ops_alice"),
        QStringLiteral("dev_marcus"),
        QStringLiteral("sec_nina"),
        QStringLiteral("deploy_bot")
    };
    const QStringList normalIps = {
        QStringLiteral("198.51.100.12"),
        QStringLiteral("198.51.100.18"),
        QStringLiteral("198.51.100.24"),
        QStringLiteral("192.0.2.15")
    };

    // Normal morning activity (165 lines). Keep non-attacker failures <= 3 per IP.
    for (int i = 0; i < 55; ++i) {
        const QString &user = normalUsers.at(i % normalUsers.size());
        const QString &ip = normalIps.at(i % normalIps.size());
        const int port = 41000 + (i * 17) % 10000;
        const int currentPid = pid++;

        if (i == 7 || i == 21) {
            // Two isolated typo failures for 198.51.100.18
            lines.append(QStringLiteral("%1 app-srv-01 sshd[%2]: Failed password for dev_marcus from 198.51.100.18 port %3 ssh2")
                             .arg(formatSyslogTime(sec))
                             .arg(currentPid)
                             .arg(port));
            sec += 4;
        } else if (i == 12 || i == 29 || i == 43) {
            // Three isolated failures for 192.0.2.30 (within <= 3 limit)
            lines.append(QStringLiteral("%1 app-srv-01 sshd[%2]: Failed password for invalid user temp_intern from 192.0.2.30 port %3 ssh2")
                             .arg(formatSyslogTime(sec))
                             .arg(currentPid)
                             .arg(port));
            sec += 5;
        }

        lines.append(QStringLiteral("%1 app-srv-01 sshd[%2]: Accepted publickey for %3 from %4 port %5 ssh2")
                         .arg(formatSyslogTime(sec))
                         .arg(currentPid)
                         .arg(user, ip)
                         .arg(port));
        sec += 18;

        lines.append(QStringLiteral("%1 app-srv-01 sshd[%2]: pam_unix(sshd:session): session opened for user %3 by (uid=0)")
                         .arg(formatSyslogTime(sec))
                         .arg(currentPid)
                         .arg(user));
        sec += 12;

        if (i % 2 == 0) {
            lines.append(QStringLiteral("%1 app-srv-01 CRON[%2]: pam_unix(cron:session): session opened for user root by (uid=0)")
                             .arg(formatSyslogTime(sec))
                             .arg(pid++));
            sec += 7;
        } else {
            lines.append(QStringLiteral("%1 app-srv-01 sudo: %2 : TTY=pts/0 ; PWD=/home/%2 ; USER=root ; COMMAND=/usr/bin/systemctl status nginx")
                             .arg(formatSyslogTime(sec))
                             .arg(user));
            sec += 9;
        }
    }

    // Brute-force wave from 203.0.113.45 followed by a successful login as backup_admin
    const QString attackerIp = QStringLiteral("203.0.113.45");
    const QStringList guessedUsers = {
        QStringLiteral("root"),
        QStringLiteral("admin"),
        QStringLiteral("support"),
        QStringLiteral("postgres"),
        QStringLiteral("ubuntu"),
        QStringLiteral("backup_admin")
    };

    for (int i = 0; i < 54; ++i) {
        const QString &guess = guessedUsers.at(i % guessedUsers.size());
        const bool isInvalidUser = (guess != QStringLiteral("root") && guess != QStringLiteral("backup_admin"));
        const int port = 54000 + i * 3;
        if (isInvalidUser) {
            lines.append(QStringLiteral("%1 app-srv-01 sshd[%2]: Failed password for invalid user %3 from %4 port %5 ssh2")
                             .arg(formatSyslogTime(sec))
                             .arg(pid++)
                             .arg(guess, attackerIp)
                             .arg(port));
        } else {
            lines.append(QStringLiteral("%1 app-srv-01 sshd[%2]: Failed password for %3 from %4 port %5 ssh2")
                             .arg(formatSyslogTime(sec))
                             .arg(pid++)
                             .arg(guess, attackerIp)
                             .arg(port));
        }
        sec += 2;
    }

    const int breachPid = pid++;
    lines.append(QStringLiteral("%1 app-srv-01 sshd[%2]: Accepted password for backup_admin from %3 port 54892 ssh2")
                     .arg(formatSyslogTime(sec))
                     .arg(breachPid)
                     .arg(attackerIp));
    sec += 1;
    lines.append(QStringLiteral("%1 app-srv-01 sshd[%2]: pam_unix(sshd:session): session opened for user backup_admin by (uid=0)")
                     .arg(formatSyslogTime(sec))
                     .arg(breachPid));
    sec += 15;
    lines.append(QStringLiteral("%1 app-srv-01 CRON[%2]: pam_unix(cron:session): session closed for user root")
                     .arg(formatSyslogTime(sec))
                     .arg(pid++));

    return (lines.join(QLatin1Char('\n')) + QLatin1Char('\n')).toUtf8();
}

bool generateChapter1(const QString &challengesRoot, QString &errorOut)
{
    const QString chDir = QDir(challengesRoot).filePath(QStringLiteral("ch1-recon"));
    if (!writeUtf8File(QDir(chDir).filePath(QStringLiteral("auth.log")),
                       buildChapter1AuthLog(), errorOut)) {
        return false;
    }

    QJsonObject json;
    json.insert(QStringLiteral("schemaVersion"), 1);
    json.insert(QStringLiteral("id"), QStringLiteral("ch1-recon"));
    json.insert(QStringLiteral("title"), QStringLiteral("Chapter 1: Suspicious Knock"));
    json.insert(QStringLiteral("type"), QStringLiteral("story"));
    json.insert(QStringLiteral("order"), 1);
    json.insert(QStringLiteral("story"),
                QStringLiteral("At 08:50 this morning, the administrator of app-srv-01 noticed an unusual "
                               "SSH login alert. The server's authentication log has been exported to auth.log. "
                               "Your first task is to separate normal morning activity from the intrusion and "
                               "identify the external IP address behind the attack."));
    json.insert(QStringLiteral("question"),
                QStringLiteral("Examine auth.log and find the attacker's IP address."));
    json.insert(QStringLiteral("flagFormat"), QStringLiteral("FLAG{xxx.xxx.xxx.xxx}"));
    json.insert(QStringLiteral("flagHash"),
                FlagChecker::hashFlag(QStringLiteral("FLAG{203.0.113.45}")));
    json.insert(QStringLiteral("points"), 100);
    json.insert(QStringLiteral("hints"), QJsonArray{
        QStringLiteral("Open auth.log in the Log Viewer and check the Failed Logins per IP table."),
        QStringLiteral("Normal staff IPs have at most 3 failed attempts. Look for the outlier IP with dozens of failures."),
        QStringLiteral("Filter by Failure or search for backup_admin to confirm which IP succeeded right after the brute force.")
    });
    json.insert(QStringLiteral("files"), QJsonArray{QStringLiteral("auth.log")});
    json.insert(QStringLiteral("explanation"),
                QStringLiteral("The log shows a classic SSH brute-force attack from 203.0.113.45: dozens of "
                               "rapid failed password attempts across common usernames followed by a successful "
                               "login for backup_admin. Defenses include disabling password authentication in favor "
                               "of SSH keys, enforcing MFA, and rate-limiting repeated failed logins (e.g., fail2ban)."));

    return writeUtf8File(QDir(chDir).filePath(QStringLiteral("challenge.json")),
                         QJsonDocument(json).toJson(QJsonDocument::Indented),
                         errorOut);
}

bool generateChapter2(const QString &challengesRoot, QString &errorOut)
{
    const QString chDir = QDir(challengesRoot).filePath(QStringLiteral("ch2-decode"));
    const QString plainFlag = QStringLiteral("FLAG{photo_holds_the_secret}");

    const Decoder::Result step1 = Decoder::caesarEncode(plainFlag.toUtf8(), 3);
    if (!step1.ok) {
        errorOut = step1.errorMessage;
        return false;
    }
    const Decoder::Result step2 = Decoder::xorWithKey(step1.output, QStringLiteral("nightowl"));
    if (!step2.ok) {
        errorOut = step2.errorMessage;
        return false;
    }
    const Decoder::Result step3 = Decoder::base64Encode(step2.output);
    if (!step3.ok) {
        errorOut = step3.errorMessage;
        return false;
    }

    if (!writeUtf8File(QDir(chDir).filePath(QStringLiteral("intercepted.txt")),
                       step3.output + QByteArrayLiteral("\n"),
                       errorOut)) {
        return false;
    }

    const QByteArray noteText = QByteArrayLiteral(
        "Recovered Draft Note (/home/backup_admin/note.txt)\n"
        "--------------------------------------------------\n"
        "Before transmitting our secret message, we always protect it in three steps:\n"
        "  1. Shift every letter forward by 3 positions in the alphabet.\n"
        "  2. XOR the bytes using our team codename: nightowl\n"
        "  3. Encode the masked bytes with Base64 for text transfer.\n\n"
        "Remember: to read intercepted.txt again, undo those three steps in reverse order.\n");

    if (!writeUtf8File(QDir(chDir).filePath(QStringLiteral("note.txt")), noteText, errorOut)) {
        return false;
    }

    QJsonObject json;
    json.insert(QStringLiteral("schemaVersion"), 1);
    json.insert(QStringLiteral("id"), QStringLiteral("ch2-decode"));
    json.insert(QStringLiteral("title"), QStringLiteral("Chapter 2: Nightowl's Cipher"));
    json.insert(QStringLiteral("type"), QStringLiteral("story"));
    json.insert(QStringLiteral("order"), 2);
    json.insert(QStringLiteral("story"),
                QStringLiteral("Inside backup_admin's home directory, you found an encoded payload "
                               "(intercepted.txt) alongside a short instructions memo (note.txt). "
                               "Decode the message to uncover where the attacker hid the next clue."));
    json.insert(QStringLiteral("question"),
                QStringLiteral("Reverse the multi-layer encoding in intercepted.txt using the details from note.txt."));
    json.insert(QStringLiteral("flagFormat"), QStringLiteral("FLAG{...}"));
    json.insert(QStringLiteral("flagHash"), FlagChecker::hashFlag(plainFlag));
    json.insert(QStringLiteral("points"), 150);
    json.insert(QStringLiteral("hints"), QJsonArray{
        QStringLiteral("Read note.txt first. Because encoding ended with Base64, decoding must start with Base64 Decode."),
        QStringLiteral("After Base64 Decode, the output contains non-printable bytes. Click 'Use Output as Input' and XOR with key 'nightowl'."),
        QStringLiteral("Pass the XOR output back into Input and apply Caesar Decode with shift 3.")
    });
    json.insert(QStringLiteral("files"), QJsonArray{
        QStringLiteral("note.txt"),
        QStringLiteral("intercepted.txt")
    });
    json.insert(QStringLiteral("explanation"),
                QStringLiteral("Layered obfuscation (Caesar -> XOR -> Base64) must always be reversed in exact "
                               "LIFO order (Base64 Decode -> XOR with key -> Caesar Decode). Encoding and simple "
                               "XOR masking are not strong encryption because keys can be leaked or recovered."));

    return writeUtf8File(QDir(chDir).filePath(QStringLiteral("challenge.json")),
                         QJsonDocument(json).toJson(QJsonDocument::Indented),
                         errorOut);
}

QByteArray buildChapter5FileTransferLog()
{
    QStringList lines;
    // Normal morning SFTP activity
    lines << QStringLiteral("Oct 14 07:45:10 app-srv-01 sftp-server[1140]: TRANSFER user=ops_alice from 198.51.100.12 action=UPLOAD file=/srv/releases/config.yml bytes=4120 status=SUCCESS");
    lines << QStringLiteral("Oct 14 08:05:44 app-srv-01 sftp-server[1235]: TRANSFER user=dev_marcus from 198.51.100.18 action=DOWNLOAD file=/srv/builds/app-v2.tar.gz bytes=1840220 status=SUCCESS");
    lines << QStringLiteral("Oct 14 08:22:19 app-srv-01 sftp-server[1310]: TRANSFER user=deploy_bot from 192.0.2.15 action=UPLOAD file=/srv/releases/checksums.txt bytes=1024 status=SUCCESS");
    lines << QStringLiteral("Oct 14 08:36:50 app-srv-01 sftp-server[1382]: TRANSFER user=sec_nina from 198.51.100.24 action=DOWNLOAD file=/srv/reports/audit_q3.pdf bytes=290412 status=SUCCESS");

    // Attacker post-compromise data exfiltration right after the 08:47:50 SSH breach
    lines << QStringLiteral("Oct 14 08:48:20 app-srv-01 sftp-server[1615]: session opened for local user backup_admin from 203.0.113.45 port 55102");
    lines << QStringLiteral("Oct 14 08:48:27 app-srv-01 sftp-server[1615]: TRANSFER user=backup_admin from 203.0.113.45 action=LIST path=/srv/finance status=SUCCESS");
    lines << QStringLiteral("Oct 14 08:48:34 app-srv-01 sftp-server[1615]: TRANSFER user=backup_admin from 203.0.113.45 action=DOWNLOAD file=payroll.csv bytes=482190 status=SUCCESS");
    lines << QStringLiteral("Oct 14 08:48:39 app-srv-01 sftp-server[1615]: session closed for local user backup_admin from 203.0.113.45");

    return (lines.join(QLatin1Char('\n')) + QLatin1Char('\n')).toUtf8();
}

bool generateChapter5(const QString &challengesRoot, QString &errorOut)
{
    const QString chDir = QDir(challengesRoot).filePath(QStringLiteral("ch5-report"));
    const QString plainFlag = QStringLiteral("FLAG{backup_admin_bruteforce_payroll.csv}");

    if (!writeUtf8File(QDir(chDir).filePath(QStringLiteral("auth.log")),
                       buildChapter1AuthLog(),
                       errorOut)) {
        return false;
    }
    if (!writeUtf8File(QDir(chDir).filePath(QStringLiteral("file_transfer.log")),
                       buildChapter5FileTransferLog(),
                       errorOut)) {
        return false;
    }

    QJsonObject json;
    json.insert(QStringLiteral("schemaVersion"), 1);
    json.insert(QStringLiteral("id"), QStringLiteral("ch5-report"));
    json.insert(QStringLiteral("title"), QStringLiteral("Chapter 5: Final Incident Report"));
    json.insert(QStringLiteral("type"), QStringLiteral("story"));
    json.insert(QStringLiteral("order"), 5);
    json.insert(QStringLiteral("story"),
                QStringLiteral("You now have the full picture of the break-in. Correlate the initial SSH "
                               "authentication log (auth.log) with the server's file-transfer log "
                               "(file_transfer.log) to document exactly who was compromised, how the "
                               "attacker entered, and which sensitive file was exfiltrated."));
    json.insert(QStringLiteral("question"),
                QStringLiteral("Report the compromised account, attack method (written as bruteforce), and stolen file in the format FLAG{account_method_file}."));
    json.insert(QStringLiteral("flagFormat"), QStringLiteral("FLAG{account_method_file}"));
    json.insert(QStringLiteral("flagHash"), FlagChecker::hashFlag(plainFlag));
    json.insert(QStringLiteral("points"), 300);
    json.insert(QStringLiteral("hints"), QJsonArray{
        QStringLiteral("Check auth.log for the account that received an Accepted password entry from 203.0.113.45."),
        QStringLiteral("Open file_transfer.log in the Log Viewer and filter by IP 203.0.113.45."),
        QStringLiteral("Combine the account name, 'bruteforce', and the downloaded filename into FLAG{account_method_file}.")
    });
    json.insert(QStringLiteral("files"), QJsonArray{
        QStringLiteral("auth.log"),
        QStringLiteral("file_transfer.log")
    });
    json.insert(QStringLiteral("explanation"),
                QStringLiteral("Incident summary: An attacker at 203.0.113.45 brute-forced SSH credentials to "
                               "compromise backup_admin and immediately downloaded payroll.csv via SFTP. "
                               "Preventive controls include SSH key-only login, MFA, brute-force blocking, "
                               "least-privilege access to finance directories, and real-time SFTP/egress alerting."));

    return writeUtf8File(QDir(chDir).filePath(QStringLiteral("challenge.json")),
                         QJsonDocument(json).toJson(QJsonDocument::Indented),
                         errorOut);
}

bool generatePractice1(const QString &challengesRoot, QString &errorOut)
{
    const QString chDir = QDir(challengesRoot).filePath(QStringLiteral("practice-1"));
    const QString plainFlag = QStringLiteral("FLAG{warm_up}");

    const Decoder::Result encoded = Decoder::base64Encode(plainFlag.toUtf8());
    if (!encoded.ok) {
        errorOut = encoded.errorMessage;
        return false;
    }

    if (!writeUtf8File(QDir(chDir).filePath(QStringLiteral("encoded.txt")),
                       encoded.output + QByteArrayLiteral("\n"),
                       errorOut)) {
        return false;
    }

    QJsonObject json;
    json.insert(QStringLiteral("schemaVersion"), 1);
    json.insert(QStringLiteral("id"), QStringLiteral("practice-1"));
    json.insert(QStringLiteral("title"), QStringLiteral("Practice 1: Base64 Warm-Up"));
    json.insert(QStringLiteral("type"), QStringLiteral("practice"));
    json.insert(QStringLiteral("order"), 1);
    json.insert(QStringLiteral("story"),
                QStringLiteral("Before diving deeper into the breach, warm up on a short encoded string "
                               "found in an automated alert email."));
    json.insert(QStringLiteral("question"),
                QStringLiteral("Decode the Base64 string in encoded.txt to recover the flag."));
    json.insert(QStringLiteral("flagFormat"), QStringLiteral("FLAG{...}"));
    json.insert(QStringLiteral("flagHash"), FlagChecker::hashFlag(plainFlag));
    json.insert(QStringLiteral("points"), 50);
    json.insert(QStringLiteral("hints"), QJsonArray{
        QStringLiteral("Open encoded.txt in the Decoder tool."),
        QStringLiteral("Select 'Base64 Decode' and click 'Apply Step'.")
    });
    json.insert(QStringLiteral("files"), QJsonArray{QStringLiteral("encoded.txt")});
    json.insert(QStringLiteral("explanation"),
                QStringLiteral("Base64 is an encoding scheme, not encryption—anyone can decode Base64 strings "
                               "without a secret key."));

    return writeUtf8File(QDir(chDir).filePath(QStringLiteral("challenge.json")),
                         QJsonDocument(json).toJson(QJsonDocument::Indented),
                         errorOut);
}

QImage buildDeterministicOfficeImage()
{
    QImage img(320, 240, QImage::Format_RGB888);
    img.fill(QColor(225, 230, 238));

    QPainter p(&img);
    // Wall & floor
    p.fillRect(0, 170, 320, 70, QColor(175, 165, 152));
    // Window frame & night sky
    p.fillRect(20, 20, 96, 84, QColor(80, 92, 110));
    p.fillRect(26, 26, 84, 72, QColor(24, 34, 58));
    p.setPen(QPen(QColor(80, 92, 110), 3));
    p.drawLine(68, 26, 68, 98);
    p.drawLine(26, 62, 110, 62);
    // Moon
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(245, 238, 190));
    p.drawEllipse(84, 34, 14, 14);
    // Desk
    p.fillRect(45, 142, 230, 14, QColor(122, 84, 52));
    p.fillRect(60, 156, 12, 64, QColor(96, 64, 38));
    p.fillRect(248, 156, 12, 64, QColor(96, 64, 38));
    // Monitor
    p.fillRect(128, 68, 116, 66, QColor(36, 40, 48));
    p.fillRect(134, 74, 104, 52, QColor(16, 28, 22));
    for (int row = 0; row < 5; ++row) {
        p.fillRect(142, 82 + row * 8, 44 + ((row * 17) % 44), 4, QColor(64, 210, 118));
    }
    p.fillRect(180, 134, 12, 8, QColor(50, 54, 62));
    // Coffee mug
    p.fillRect(244, 122, 16, 20, QColor(200, 76, 64));
    p.end();

    return img;
}

bool generateChapter3(const QString &challengesRoot, QString &errorOut)
{
    const QString chDir = QDir(challengesRoot).filePath(QStringLiteral("ch3-hidden"));
    const QString plainFlag = QStringLiteral("FLAG{hash_me_if_you_can}");

    const QImage cover = buildDeterministicOfficeImage();
    const QString pngPath = QDir(chDir).filePath(QStringLiteral("office.png"));
    if (!StegoExtractor::embedTextToFile(cover, plainFlag, pngPath, &errorOut)) {
        return false;
    }

    QJsonObject json;
    json.insert(QStringLiteral("schemaVersion"), 1);
    json.insert(QStringLiteral("id"), QStringLiteral("ch3-hidden"));
    json.insert(QStringLiteral("title"), QStringLiteral("Chapter 3: Picture Imperfect"));
    json.insert(QStringLiteral("type"), QStringLiteral("story"));
    json.insert(QStringLiteral("order"), 3);
    json.insert(QStringLiteral("story"),
                QStringLiteral("Following the decoded lead, you checked backup_admin's shared folder and "
                               "recovered an innocent-looking image named office.png. Suspiciously, its pixel "
                               "data is slightly larger than usual—check whether text was concealed inside it."));
    json.insert(QStringLiteral("question"),
                QStringLiteral("Extract the hidden message embedded in office.png."));
    json.insert(QStringLiteral("flagFormat"), QStringLiteral("FLAG{...}"));
    json.insert(QStringLiteral("flagHash"), FlagChecker::hashFlag(plainFlag));
    json.insert(QStringLiteral("points"), 200);
    json.insert(QStringLiteral("hints"), QJsonArray{
        QStringLiteral("Open office.png using the Stego Extractor tab in the Investigation Toolbox."),
        QStringLiteral("Least-significant-bit (LSB) steganography hides data in the lowest bits of each R, G, B channel."),
        QStringLiteral("Click 'Extract Hidden Text' after loading office.png to read the embedded UTF-8 payload.")
    });
    json.insert(QStringLiteral("files"), QJsonArray{QStringLiteral("office.png")});
    json.insert(QStringLiteral("explanation"),
                QStringLiteral("Least-significant-bit (LSB) steganography hides arbitrary data inside the lowest "
                               "bit of RGB color channels without visibly changing the image. Detecting it requires "
                               "statistical steganalysis, file integrity checks, or disabling metadata/image uploads "
                               "from untrusted sources."));

    return writeUtf8File(QDir(chDir).filePath(QStringLiteral("challenge.json")),
                         QJsonDocument(json).toJson(QJsonDocument::Indented),
                         errorOut);
}

bool generateChapter4(const QString &challengesRoot, QString &errorOut)
{
    const QString chDir = QDir(challengesRoot).filePath(QStringLiteral("ch4-password"));
    const QString password = QStringLiteral("bruno2019");
    const QString plainFlag = QStringLiteral("FLAG{%1}").arg(password);
    const QString targetHash = FlagChecker::sha256Hex(password.toUtf8());

    if (!writeUtf8File(QDir(chDir).filePath(QStringLiteral("target_hash.txt")),
                       (targetHash + QLatin1Char('\n')).toUtf8(),
                       errorOut)) {
        return false;
    }

    const QByteArray clueBytes = QByteArrayLiteral(
        "Investigator Clue — Recovered HR & Chat Fragment\n"
        "-------------------------------------------------\n"
        "A SHA-256 digest of the attacker's secondary vault password was found in target_hash.txt.\n"
        "According to internal chat logs, the suspect's dog is named Bruno and was adopted in 2019.\n"
        "Use the Wordlist Tester with wordlist.txt to find the matching password, then submit FLAG{password}.\n");

    if (!writeUtf8File(QDir(chDir).filePath(QStringLiteral("clue.txt")), clueBytes, errorOut)) {
        return false;
    }

    // Build a deterministic 200-entry wordlist containing the target password exactly once.
    QStringList words;
    words.reserve(200);
    const QStringList prefixes = {
        QStringLiteral("admin"),
        QStringLiteral("backup"),
        QStringLiteral("max"),
        QStringLiteral("luna"),
        QStringLiteral("rex"),
        QStringLiteral("shadow"),
        QStringLiteral("nightowl"),
        QStringLiteral("charlie"),
        QStringLiteral("rocky"),
        QStringLiteral("milo"),
        QStringLiteral("buddy"),
        QStringLiteral("oscar"),
        QStringLiteral("bailey"),
        QStringLiteral("toby"),
        QStringLiteral("cooper"),
        QStringLiteral("teddy"),
        QStringLiteral("duke"),
        QStringLiteral("server"),
        QStringLiteral("winter"),
        QStringLiteral("summer")
    };
    const QStringList suffixes = {
        QStringLiteral("2015"),
        QStringLiteral("2016"),
        QStringLiteral("2017"),
        QStringLiteral("2018"),
        QStringLiteral("2019"),
        QStringLiteral("2020"),
        QStringLiteral("2021"),
        QStringLiteral("2022"),
        QStringLiteral("123"),
        QStringLiteral("!23")
    };

    for (const QString &p : prefixes) {
        for (const QString &s : suffixes) {
            if (words.size() == 137) {
                words.append(password);
            }
            if (words.size() >= 200) {
                break;
            }
            const QString candidate = p + s;
            if (candidate != password) {
                words.append(candidate);
            }
        }
        if (words.size() >= 200) {
            break;
        }
    }

    if (!writeUtf8File(QDir(chDir).filePath(QStringLiteral("wordlist.txt")),
                       (words.join(QLatin1Char('\n')) + QLatin1Char('\n')).toUtf8(),
                       errorOut)) {
        return false;
    }

    QJsonObject json;
    json.insert(QStringLiteral("schemaVersion"), 1);
    json.insert(QStringLiteral("id"), QStringLiteral("ch4-password"));
    json.insert(QStringLiteral("title"), QStringLiteral("Chapter 4: Weak Links"));
    json.insert(QStringLiteral("type"), QStringLiteral("story"));
    json.insert(QStringLiteral("order"), 4);
    json.insert(QStringLiteral("story"),
                QStringLiteral("You found an unsalted SHA-256 password hash (target_hash.txt) guarding the "
                               "attacker's staging archive, along with a background clue (clue.txt) and a "
                               "candidate password list (wordlist.txt)."));
    json.insert(QStringLiteral("question"),
                QStringLiteral("Recover the password matching target_hash.txt and submit it as FLAG{password}."));
    json.insert(QStringLiteral("flagFormat"), QStringLiteral("FLAG{password}"));
    json.insert(QStringLiteral("flagHash"), FlagChecker::hashFlag(plainFlag));
    json.insert(QStringLiteral("points"), 250);
    json.insert(QStringLiteral("hints"), QJsonArray{
        QStringLiteral("Open target_hash.txt and wordlist.txt in the Wordlist Tester tab."),
        QStringLiteral("Read clue.txt: personal details like a pet's name and adoption year are common weak password patterns."),
        QStringLiteral("Run the Wordlist Tester with target_hash.txt's digest and wordlist.txt, then wrap the match in FLAG{...}.")
    });
    json.insert(QStringLiteral("files"), QJsonArray{
        QStringLiteral("clue.txt"),
        QStringLiteral("target_hash.txt"),
        QStringLiteral("wordlist.txt")
    });
    json.insert(QStringLiteral("explanation"),
                QStringLiteral("Fast, unsalted hashes like raw SHA-256 allow rapid dictionary attacks against "
                               "predictable personal passwords. Systems should store passwords using unique "
                               "per-user salts and memory-hard key derivation functions such as Argon2 or bcrypt."));

    return writeUtf8File(QDir(chDir).filePath(QStringLiteral("challenge.json")),
                         QJsonDocument(json).toJson(QJsonDocument::Indented),
                         errorOut);
}

bool generatePractice2(const QString &challengesRoot, QString &errorOut)
{
    const QString chDir = QDir(challengesRoot).filePath(QStringLiteral("practice-2"));
    const QString plainFlag = QStringLiteral("FLAG{look_at_the_bytes}");

    QByteArray binaryDump(256, '\0');
    // Deterministic binary framing around an embedded ASCII flag at offset 0x60.
    const char header[8] = {0x7F, 0x49, 0x52, 0x02, 0x00, 0x01, 0x10, 0x00};
    for (int i = 0; i < 8; ++i) {
        binaryDump[i] = header[i];
    }
    for (int i = 8; i < 256; ++i) {
        const int val = (i * 37 + 19) & 0xFF;
        // Keep filler bytes mostly non-ASCII or neutral so only the embedded flag stands out.
        binaryDump[i] = static_cast<char>((val >= 0x20 && val <= 0x7E) ? (val | 0x80) : val);
    }

    const QByteArray flagBytes = plainFlag.toLatin1();
    constexpr int flagOffset = 0x60;
    for (int i = 0; i < flagBytes.size(); ++i) {
        binaryDump[flagOffset + i] = flagBytes.at(i);
    }

    if (!writeUtf8File(QDir(chDir).filePath(QStringLiteral("dump.bin")), binaryDump, errorOut)) {
        return false;
    }

    QJsonObject json;
    json.insert(QStringLiteral("schemaVersion"), 1);
    json.insert(QStringLiteral("id"), QStringLiteral("practice-2"));
    json.insert(QStringLiteral("title"), QStringLiteral("Practice 2: Raw Memory Dump"));
    json.insert(QStringLiteral("type"), QStringLiteral("practice"));
    json.insert(QStringLiteral("order"), 2);
    json.insert(QStringLiteral("story"),
                QStringLiteral("A small 256-byte binary capture (dump.bin) was recovered from a temp buffer. "
                               "Text editors struggle with null and binary bytes—inspect the raw bytes instead."));
    json.insert(QStringLiteral("question"),
                QStringLiteral("Inspect dump.bin in the Hex Viewer and recover the ASCII flag."));
    json.insert(QStringLiteral("flagFormat"), QStringLiteral("FLAG{...}"));
    json.insert(QStringLiteral("flagHash"), FlagChecker::hashFlag(plainFlag));
    json.insert(QStringLiteral("points"), 50);
    json.insert(QStringLiteral("hints"), QJsonArray{
        QStringLiteral("Open dump.bin in the Hex Viewer tab of the Investigation Toolbox."),
        QStringLiteral("Scan the right-hand ASCII column around offset 00000060 for readable characters.")
    });
    json.insert(QStringLiteral("files"), QJsonArray{QStringLiteral("dump.bin")});
    json.insert(QStringLiteral("explanation"),
                QStringLiteral("Hex viewers display raw binary files with byte offsets, hexadecimal values, and "
                               "printable ASCII side by side—essential for inspecting binary captures and file headers."));

    return writeUtf8File(QDir(chDir).filePath(QStringLiteral("challenge.json")),
                         QJsonDocument(json).toJson(QJsonDocument::Indented),
                         errorOut);
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    QString outputDir = QDir::current().filePath(QStringLiteral("challenges"));
    const QStringList args = app.arguments();
    for (int i = 1; i < args.size(); ++i) {
        if (args.at(i) == QStringLiteral("--out") && i + 1 < args.size()) {
            outputDir = args.at(i + 1);
            ++i;
        }
    }

    QString errorMessage;
    if (!generateChapter1(outputDir, errorMessage)
        || !generateChapter2(outputDir, errorMessage)
        || !generateChapter3(outputDir, errorMessage)
        || !generateChapter4(outputDir, errorMessage)
        || !generateChapter5(outputDir, errorMessage)
        || !generatePractice1(outputDir, errorMessage)
        || !generatePractice2(outputDir, errorMessage)) {
        QTextStream(stderr) << "Asset generation failed: " << errorMessage << "\n";
        return 1;
    }

    QTextStream(stdout) << "Generated challenges in: " << QDir(outputDir).absolutePath() << "\n";
    return 0;
}
