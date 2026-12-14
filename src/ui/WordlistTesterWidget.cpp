#include "ui/WordlistTesterWidget.h"

#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

#include "core/FlagChecker.h"

namespace {

void setLabelState(QLabel *label, const QString &state)
{
    label->setProperty("state", state);
    label->style()->unpolish(label);
    label->style()->polish(label);
}

} // namespace

WordlistTesterWidget::WordlistTesterWidget(QWidget *parent)
    : Tool(parent)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(8, 8, 8, 8);
    rootLayout->setSpacing(8);

    auto *hashRow = new QHBoxLayout();
    m_hashEdit = new QLineEdit(this);
    m_hashEdit->setObjectName(QStringLiteral("wordlistHashEdit"));
    m_hashEdit->setPlaceholderText(QStringLiteral("Target SHA-256 hex (64 characters)..."));
    m_loadHashButton = new QPushButton(QStringLiteral("Load Hash File..."), this);
    m_loadHashButton->setObjectName(QStringLiteral("wordlistLoadHashButton"));
    hashRow->addWidget(new QLabel(QStringLiteral("SHA-256:"), this));
    hashRow->addWidget(m_hashEdit, 1);
    hashRow->addWidget(m_loadHashButton);
    rootLayout->addLayout(hashRow);

    auto *fileRow = new QHBoxLayout();
    m_chooseWordlistButton = new QPushButton(QStringLiteral("Choose Wordlist..."), this);
    m_chooseWordlistButton->setObjectName(QStringLiteral("wordlistChooseButton"));
    m_wordlistLabel = new QLabel(QStringLiteral("No wordlist selected."), this);
    m_wordlistLabel->setObjectName(QStringLiteral("wordlistFileLabel"));
    fileRow->addWidget(m_chooseWordlistButton);
    fileRow->addWidget(m_wordlistLabel, 1);
    rootLayout->addLayout(fileRow);

    auto *actionRow = new QHBoxLayout();
    m_startButton = new QPushButton(QStringLiteral("Start Search"), this);
    m_startButton->setObjectName(QStringLiteral("wordlistStartButton"));
    m_startButton->setProperty("accent", QStringLiteral("primary"));
    m_cancelButton = new QPushButton(QStringLiteral("Cancel"), this);
    m_cancelButton->setObjectName(QStringLiteral("wordlistCancelButton"));
    m_cancelButton->setProperty("accent", QStringLiteral("danger"));
    m_cancelButton->setEnabled(false);
    m_progressBar = new QProgressBar(this);
    m_progressBar->setObjectName(QStringLiteral("wordlistProgressBar"));
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    actionRow->addWidget(m_startButton);
    actionRow->addWidget(m_cancelButton);
    actionRow->addWidget(m_progressBar, 1);
    rootLayout->addLayout(actionRow);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("wordlistStatusLabel"));
    m_statusLabel->setWordWrap(true);
    rootLayout->addWidget(m_statusLabel);

    auto *resultRow = new QHBoxLayout();
    m_resultEdit = new QLineEdit(this);
    m_resultEdit->setObjectName(QStringLiteral("wordlistResultEdit"));
    m_resultEdit->setReadOnly(true);
    m_resultEdit->setPlaceholderText(QStringLiteral("Matched password will appear here..."));
    resultRow->addWidget(new QLabel(QStringLiteral("Match:"), this));
    resultRow->addWidget(m_resultEdit, 1);
    rootLayout->addLayout(resultRow);

    rootLayout->addStretch(1);

    connect(m_loadHashButton, &QPushButton::clicked, this, &WordlistTesterWidget::onLoadHashFileClicked);
    connect(m_chooseWordlistButton, &QPushButton::clicked, this, &WordlistTesterWidget::onChooseWordlistClicked);
    connect(m_startButton, &QPushButton::clicked, this, &WordlistTesterWidget::onStartClicked);
    connect(m_cancelButton, &QPushButton::clicked, this, &WordlistTesterWidget::onCancelClicked);
    connect(&m_tester, &WordlistTester::progressChanged, this, &WordlistTesterWidget::onProgressChanged);
    connect(&m_tester, &WordlistTester::searchFinished, this, &WordlistTesterWidget::onSearchFinished);
}

QString WordlistTesterWidget::toolName() const
{
    return QStringLiteral("Wordlist Tester");
}

QString WordlistTesterWidget::toolDescription() const
{
    return QStringLiteral("Hash wordlist entries with SHA-256 off the UI thread to match a target digest.");
}

bool WordlistTesterWidget::openFile(const QString &filePath, QString *errorMessage)
{
    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile()) {
        const QString err = QStringLiteral("File '%1' does not exist.").arg(filePath);
        setLabelState(m_statusLabel, QStringLiteral("error"));
        m_statusLabel->setText(err);
        if (errorMessage != nullptr) {
            *errorMessage = err;
        }
        return false;
    }

    // Detect single-line SHA-256 hash files vs wordlist files automatically.
    if (info.size() <= 512) {
        QFile f(filePath);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QString content = QString::fromUtf8(f.readAll()).trimmed();
            if (FlagChecker::isValidSha256Hex(content)) {
                setTargetHash(content.toLower());
                setLabelState(m_statusLabel, QStringLiteral("success"));
                m_statusLabel->setText(
                    QStringLiteral("Loaded target SHA-256 hash from %1.").arg(info.fileName()));
                return true;
            }
        }
    }

    setWordlistPath(filePath);
    setLabelState(m_statusLabel, QString());
    m_statusLabel->setText(QStringLiteral("Selected wordlist: %1").arg(info.fileName()));
    return true;
}

void WordlistTesterWidget::clearTool()
{
    m_tester.cancel();
    m_hashEdit->clear();
    m_wordlistPath.clear();
    m_wordlistLabel->setText(QStringLiteral("No wordlist selected."));
    m_wordlistLabel->setToolTip(QString());
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_statusLabel->clear();
    m_resultEdit->clear();
}

void WordlistTesterWidget::setTargetHash(const QString &hashHex)
{
    m_hashEdit->setText(hashHex.trimmed());
}

void WordlistTesterWidget::setWordlistPath(const QString &filePath)
{
    m_wordlistPath = filePath;
    m_wordlistLabel->setText(QFileInfo(filePath).fileName());
    m_wordlistLabel->setToolTip(filePath);
}

bool WordlistTesterWidget::startSearch()
{
    const QString target = m_hashEdit->text().trimmed().toLower();
    if (!FlagChecker::isValidSha256Hex(target)) {
        setLabelState(m_statusLabel, QStringLiteral("error"));
        m_statusLabel->setText(QStringLiteral("Please enter a valid 64-character SHA-256 hex hash."));
        return false;
    }
    if (m_wordlistPath.isEmpty()) {
        setLabelState(m_statusLabel, QStringLiteral("error"));
        m_statusLabel->setText(QStringLiteral("Please choose a wordlist file first."));
        return false;
    }

    if (!m_tester.startSearch(m_wordlistPath, target)) {
        return false;
    }

    m_resultEdit->clear();
    m_progressBar->setRange(0, 0);
    m_startButton->setEnabled(false);
    m_cancelButton->setEnabled(true);
    setLabelState(m_statusLabel, QString());
    m_statusLabel->setText(QStringLiteral("Testing wordlist entries..."));
    return true;
}

void WordlistTesterWidget::cancelSearch()
{
    m_tester.cancel();
}

QLineEdit *WordlistTesterWidget::hashInput() const
{
    return m_hashEdit;
}

QLabel *WordlistTesterWidget::wordlistLabel() const
{
    return m_wordlistLabel;
}

QPushButton *WordlistTesterWidget::startButton() const
{
    return m_startButton;
}

QPushButton *WordlistTesterWidget::cancelButton() const
{
    return m_cancelButton;
}

QProgressBar *WordlistTesterWidget::progressBar() const
{
    return m_progressBar;
}

QLabel *WordlistTesterWidget::statusLabel() const
{
    return m_statusLabel;
}

QLineEdit *WordlistTesterWidget::resultOutput() const
{
    return m_resultEdit;
}

WordlistTester *WordlistTesterWidget::tester()
{
    return &m_tester;
}

void WordlistTesterWidget::onLoadHashFileClicked()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Load Target SHA-256 File"), QString(), QStringLiteral("Text Files (*.txt);;All Files (*)"));
    if (!path.isEmpty()) {
        openFile(path);
    }
}

void WordlistTesterWidget::onChooseWordlistClicked()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Choose Wordlist File"), QString(), QStringLiteral("Text Files (*.txt);;All Files (*)"));
    if (!path.isEmpty()) {
        setWordlistPath(path);
        setLabelState(m_statusLabel, QString());
        m_statusLabel->setText(QStringLiteral("Selected wordlist: %1").arg(QFileInfo(path).fileName()));
    }
}

void WordlistTesterWidget::onStartClicked()
{
    startSearch();
}

void WordlistTesterWidget::onCancelClicked()
{
    cancelSearch();
    m_cancelButton->setEnabled(false);
    m_statusLabel->setText(QStringLiteral("Cancelling search..."));
}

void WordlistTesterWidget::onProgressChanged(int processed, int total)
{
    if (total > 0) {
        m_progressBar->setRange(0, total);
        m_progressBar->setValue(processed);
        m_statusLabel->setText(QStringLiteral("Tested %1 / %2 entries...").arg(processed).arg(total));
    }
}

void WordlistTesterWidget::onSearchFinished(const WordlistTester::Result &result)
{
    m_startButton->setEnabled(true);
    m_cancelButton->setEnabled(false);
    if (result.totalCount > 0) {
        m_progressBar->setRange(0, result.totalCount);
        m_progressBar->setValue(result.testedCount);
    } else {
        m_progressBar->setRange(0, 100);
        m_progressBar->setValue(0);
    }

    switch (result.status) {
    case WordlistTester::Status::Found:
        m_resultEdit->setText(result.matchedPassword);
        setLabelState(m_statusLabel, QStringLiteral("success"));
        m_statusLabel->setText(
            QStringLiteral("Match found after testing %1 / %2 entries!")
                .arg(result.testedCount)
                .arg(result.totalCount));
        break;
    case WordlistTester::Status::NotFound:
        setLabelState(m_statusLabel, QStringLiteral("warning"));
        m_statusLabel->setText(result.errorMessage);
        break;
    case WordlistTester::Status::Cancelled:
        setLabelState(m_statusLabel, QStringLiteral("warning"));
        m_statusLabel->setText(
            QStringLiteral("Search cancelled after %1 / %2 entries.")
                .arg(result.testedCount)
                .arg(result.totalCount));
        break;
    case WordlistTester::Status::EmptyFile:
    case WordlistTester::Status::Error:
        setLabelState(m_statusLabel, QStringLiteral("error"));
        m_statusLabel->setText(result.errorMessage);
        break;
    }
}
