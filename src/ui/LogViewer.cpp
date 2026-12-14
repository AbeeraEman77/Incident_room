#include "ui/LogViewer.h"

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSplitter>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

LogViewer::LogViewer(QWidget *parent)
    : Tool(parent)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(8, 8, 8, 8);
    rootLayout->setSpacing(8);

    auto *headerLayout = new QHBoxLayout();
    m_openButton = new QPushButton(QStringLiteral("Open Log File..."), this);
    m_openButton->setObjectName(QStringLiteral("logOpenButton"));
    m_fileLabel = new QLabel(QStringLiteral("No log file loaded."), this);
    m_fileLabel->setObjectName(QStringLiteral("logFileLabel"));
    headerLayout->addWidget(m_openButton);
    headerLayout->addWidget(m_fileLabel, 1);
    rootLayout->addLayout(headerLayout);

    m_statusMessageLabel = new QLabel(this);
    m_statusMessageLabel->setObjectName(QStringLiteral("logErrorLabel"));
    m_statusMessageLabel->setProperty("state", QStringLiteral("error"));
    m_statusMessageLabel->setWordWrap(true);
    m_statusMessageLabel->hide();
    rootLayout->addWidget(m_statusMessageLabel);

    auto *filterLayout = new QHBoxLayout();
    m_textFilterEdit = new QLineEdit(this);
    m_textFilterEdit->setObjectName(QStringLiteral("logTextFilter"));
    m_textFilterEdit->setPlaceholderText(QStringLiteral("Search text or username..."));

    m_ipFilterCombo = new QComboBox(this);
    m_ipFilterCombo->setObjectName(QStringLiteral("logIpFilter"));
    m_ipFilterCombo->setEditable(true);
    m_ipFilterCombo->setMinimumWidth(150);
    m_ipFilterCombo->addItem(QStringLiteral("All IPs"), QString());

    m_statusFilterCombo = new QComboBox(this);
    m_statusFilterCombo->setObjectName(QStringLiteral("logStatusFilter"));
    m_statusFilterCombo->addItem(QStringLiteral("All"), static_cast<int>(LogAnalyzer::AuthStatus::All));
    m_statusFilterCombo->addItem(QStringLiteral("Failure"), static_cast<int>(LogAnalyzer::AuthStatus::Failure));
    m_statusFilterCombo->addItem(QStringLiteral("Success"), static_cast<int>(LogAnalyzer::AuthStatus::Success));
    m_statusFilterCombo->addItem(QStringLiteral("Other"), static_cast<int>(LogAnalyzer::AuthStatus::Other));

    m_resetButton = new QPushButton(QStringLiteral("Reset"), this);
    m_resetButton->setObjectName(QStringLiteral("logResetButton"));

    filterLayout->addWidget(new QLabel(QStringLiteral("Text:"), this));
    filterLayout->addWidget(m_textFilterEdit, 2);
    filterLayout->addWidget(new QLabel(QStringLiteral("IP:"), this));
    filterLayout->addWidget(m_ipFilterCombo, 1);
    filterLayout->addWidget(new QLabel(QStringLiteral("Status:"), this));
    filterLayout->addWidget(m_statusFilterCombo);
    filterLayout->addWidget(m_resetButton);
    rootLayout->addLayout(filterLayout);

    m_matchCountLabel = new QLabel(QStringLiteral("Showing 0 of 0 lines"), this);
    m_matchCountLabel->setObjectName(QStringLiteral("logMatchCountLabel"));
    rootLayout->addWidget(m_matchCountLabel);

    auto *splitter = new QSplitter(Qt::Horizontal, this);

    m_logTable = new QTableWidget(0, 5, splitter);
    m_logTable->setObjectName(QStringLiteral("logEntriesTable"));
    m_logTable->setHorizontalHeaderLabels({
        QStringLiteral("#"),
        QStringLiteral("Status"),
        QStringLiteral("IP Address"),
        QStringLiteral("User"),
        QStringLiteral("Line")
    });
    m_logTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_logTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_logTable->verticalHeader()->setVisible(false);
    m_logTable->horizontalHeader()->setStretchLastSection(true);
    m_logTable->setColumnWidth(0, 48);
    m_logTable->setColumnWidth(1, 70);
    m_logTable->setColumnWidth(2, 120);
    m_logTable->setColumnWidth(3, 110);

    QFont monoFont(QStringLiteral("Consolas"));
    monoFont.setStyleHint(QFont::Monospace);
    m_logTable->setFont(monoFont);

    auto *summaryContainer = new QWidget(splitter);
    auto *summaryLayout = new QVBoxLayout(summaryContainer);
    summaryLayout->setContentsMargins(4, 0, 0, 0);
    summaryLayout->addWidget(new QLabel(QStringLiteral("Failed Logins per IP (click to filter):"), summaryContainer));

    m_ipCountsTable = new QTableWidget(0, 3, summaryContainer);
    m_ipCountsTable->setObjectName(QStringLiteral("logIpCountsTable"));
    m_ipCountsTable->setHorizontalHeaderLabels({
        QStringLiteral("IP Address"),
        QStringLiteral("Failures"),
        QStringLiteral("Successes")
    });
    m_ipCountsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_ipCountsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_ipCountsTable->verticalHeader()->setVisible(false);
    m_ipCountsTable->horizontalHeader()->setStretchLastSection(true);
    summaryLayout->addWidget(m_ipCountsTable);

    splitter->addWidget(m_logTable);
    splitter->addWidget(summaryContainer);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 1);
    rootLayout->addWidget(splitter, 1);

    connect(m_openButton, &QPushButton::clicked, this, &LogViewer::browseAndOpenFile);
    connect(m_textFilterEdit, &QLineEdit::textChanged, this, &LogViewer::applyFilters);
    connect(m_ipFilterCombo, &QComboBox::currentTextChanged, this, &LogViewer::applyFilters);
    connect(m_statusFilterCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &LogViewer::applyFilters);
    connect(m_resetButton, &QPushButton::clicked, this, &LogViewer::resetFilters);
    connect(m_ipCountsTable, &QTableWidget::cellClicked, this, &LogViewer::onIpSummaryClicked);
}

QString LogViewer::toolName() const
{
    return QStringLiteral("Log Viewer");
}

QString LogViewer::toolDescription() const
{
    return QStringLiteral("Inspect Linux auth.log files, filter entries, and count failed logins per IP.");
}

bool LogViewer::openFile(const QString &filePath, QString *errorMessage)
{
    QString err;
    if (!m_analyzer.loadFromFile(filePath, &err)) {
        m_statusMessageLabel->setText(err);
        m_statusMessageLabel->show();
        if (errorMessage != nullptr) {
            *errorMessage = err;
        }
        return false;
    }

    m_statusMessageLabel->clear();
    m_statusMessageLabel->hide();
    m_currentFilePath = filePath;
    m_fileLabel->setText(QFileInfo(filePath).fileName());
    m_fileLabel->setToolTip(filePath);

    populateIpDropdown();
    populateIpSummary();
    resetFilters();
    return true;
}

void LogViewer::clearTool()
{
    m_analyzer.clear();
    m_currentFilePath.clear();
    m_fileLabel->setText(QStringLiteral("No log file loaded."));
    m_fileLabel->setToolTip(QString());
    m_statusMessageLabel->clear();
    m_statusMessageLabel->hide();
    m_ipFilterCombo->blockSignals(true);
    m_ipFilterCombo->clear();
    m_ipFilterCombo->addItem(QStringLiteral("All IPs"), QString());
    m_ipFilterCombo->blockSignals(false);
    m_ipCountsTable->setRowCount(0);
    m_logTable->setRowCount(0);
    m_matchCountLabel->setText(QStringLiteral("Showing 0 of 0 lines"));
}

void LogViewer::setFilters(const QString &textQuery,
                           const QString &ipAddress,
                           LogAnalyzer::AuthStatus status)
{
    m_textFilterEdit->blockSignals(true);
    m_ipFilterCombo->blockSignals(true);
    m_statusFilterCombo->blockSignals(true);

    m_textFilterEdit->setText(textQuery);
    if (ipAddress.trimmed().isEmpty()) {
        m_ipFilterCombo->setCurrentIndex(0);
    } else {
        m_ipFilterCombo->setCurrentText(ipAddress.trimmed());
    }

    const int statusIdx = m_statusFilterCombo->findData(static_cast<int>(status));
    if (statusIdx >= 0) {
        m_statusFilterCombo->setCurrentIndex(statusIdx);
    }

    m_textFilterEdit->blockSignals(false);
    m_ipFilterCombo->blockSignals(false);
    m_statusFilterCombo->blockSignals(false);
    applyFilters();
}

int LogViewer::visibleLineCount() const
{
    return m_logTable->rowCount();
}

int LogViewer::ipFailureRowCount() const
{
    return m_ipCountsTable->rowCount();
}

QString LogViewer::topFailedIp() const
{
    if (m_ipCountsTable->rowCount() == 0) {
        return QString();
    }
    const QTableWidgetItem *item = m_ipCountsTable->item(0, 0);
    return item != nullptr ? item->text() : QString();
}

void LogViewer::browseAndOpenFile()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Open Log File"),
        m_currentFilePath.isEmpty() ? QString() : QFileInfo(m_currentFilePath).absolutePath(),
        QStringLiteral("Log Files (*.log *.txt);;All Files (*)"));
    if (!path.isEmpty()) {
        openFile(path);
    }
}

void LogViewer::applyFilters()
{
    LogAnalyzer::FilterOptions opts;
    opts.textQuery = m_textFilterEdit->text();

    const QString ipText = m_ipFilterCombo->currentText().trimmed();
    if (ipText != QStringLiteral("All IPs")) {
        opts.ipAddress = ipText;
    }

    const int statusVal = m_statusFilterCombo->currentData().toInt();
    opts.status = static_cast<LogAnalyzer::AuthStatus>(statusVal);

    const QList<LogAnalyzer::Entry> filtered = m_analyzer.filter(opts);
    populateLogTable(filtered);
    m_matchCountLabel->setText(
        QStringLiteral("Showing %1 of %2 lines").arg(filtered.size()).arg(m_analyzer.lineCount()));
}

void LogViewer::resetFilters()
{
    setFilters(QString(), QString(), LogAnalyzer::AuthStatus::All);
}

void LogViewer::onIpSummaryClicked(int row, int column)
{
    Q_UNUSED(column);
    const QTableWidgetItem *item = m_ipCountsTable->item(row, 0);
    if (item != nullptr) {
        m_ipFilterCombo->setCurrentText(item->text());
    }
}

void LogViewer::populateIpDropdown()
{
    m_ipFilterCombo->blockSignals(true);
    m_ipFilterCombo->clear();
    m_ipFilterCombo->addItem(QStringLiteral("All IPs"), QString());
    const QStringList ips = m_analyzer.distinctIpAddresses();
    for (const QString &ip : ips) {
        m_ipFilterCombo->addItem(ip, ip);
    }
    m_ipFilterCombo->blockSignals(false);
}

void LogViewer::populateIpSummary()
{
    const QList<LogAnalyzer::IpFailureCount> counts = m_analyzer.failedLoginCounts();
    m_ipCountsTable->setRowCount(static_cast<int>(counts.size()));
    for (int i = 0; i < counts.size(); ++i) {
        const auto &item = counts.at(i);
        m_ipCountsTable->setItem(i, 0, new QTableWidgetItem(item.ipAddress));
        m_ipCountsTable->setItem(i, 1, new QTableWidgetItem(QString::number(item.failureCount)));
        m_ipCountsTable->setItem(i, 2, new QTableWidgetItem(QString::number(item.successCount)));
    }
    m_ipCountsTable->resizeColumnsToContents();
}

void LogViewer::populateLogTable(const QList<LogAnalyzer::Entry> &entries)
{
    m_logTable->setUpdatesEnabled(false);
    m_logTable->setRowCount(static_cast<int>(entries.size()));

    for (int i = 0; i < entries.size(); ++i) {
        const LogAnalyzer::Entry &entry = entries.at(i);
        auto *lineItem = new QTableWidgetItem(QString::number(entry.lineNumber));
        auto *statusItem = new QTableWidgetItem(LogAnalyzer::statusToString(entry.status));
        auto *ipItem = new QTableWidgetItem(entry.ipAddress);
        auto *userItem = new QTableWidgetItem(entry.username);
        auto *rawItem = new QTableWidgetItem(entry.rawLine);

        m_logTable->setItem(i, 0, lineItem);
        m_logTable->setItem(i, 1, statusItem);
        m_logTable->setItem(i, 2, ipItem);
        m_logTable->setItem(i, 3, userItem);
        m_logTable->setItem(i, 4, rawItem);
    }

    refreshStatusColors();
    m_logTable->setUpdatesEnabled(true);
}

void LogViewer::refreshStatusColors()
{
    const bool isDark = palette().color(QPalette::Window).lightness() < 128;
    const QBrush failBrush(QColor(isDark ? QStringLiteral("#F87171") : QStringLiteral("#B91C1C")));
    const QBrush okBrush(QColor(isDark ? QStringLiteral("#4ADE80") : QStringLiteral("#15803D")));

    for (int row = 0; row < m_logTable->rowCount(); ++row) {
        QTableWidgetItem *statusItem = m_logTable->item(row, 1);
        if (statusItem == nullptr) {
            continue;
        }
        if (statusItem->text() == QStringLiteral("Failure")) {
            statusItem->setForeground(failBrush);
        } else if (statusItem->text() == QStringLiteral("Success")) {
            statusItem->setForeground(okBrush);
        } else {
            statusItem->setData(Qt::ForegroundRole, QVariant());
        }
    }
}
