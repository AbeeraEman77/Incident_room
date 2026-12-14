#pragma once

#include "core/LogAnalyzer.h"
#include "ui/Tool.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

class LogViewer : public Tool
{
    Q_OBJECT

public:
    explicit LogViewer(QWidget *parent = nullptr);

    QString toolName() const override;
    QString toolDescription() const override;
    bool openFile(const QString &filePath, QString *errorMessage = nullptr) override;
    void clearTool() override;

    void setFilters(const QString &textQuery,
                    const QString &ipAddress,
                    LogAnalyzer::AuthStatus status);
    int visibleLineCount() const;
    int ipFailureRowCount() const;
    QString topFailedIp() const;
    void refreshStatusColors();

private slots:
    void browseAndOpenFile();
    void applyFilters();
    void resetFilters();
    void onIpSummaryClicked(int row, int column);

private:
    void populateIpDropdown();
    void populateIpSummary();
    void populateLogTable(const QList<LogAnalyzer::Entry> &entries);

    LogAnalyzer m_analyzer;
    QString m_currentFilePath;

    QLabel *m_fileLabel = nullptr;
    QLabel *m_statusMessageLabel = nullptr;
    QPushButton *m_openButton = nullptr;
    QLineEdit *m_textFilterEdit = nullptr;
    QComboBox *m_ipFilterCombo = nullptr;
    QComboBox *m_statusFilterCombo = nullptr;
    QPushButton *m_resetButton = nullptr;
    QLabel *m_matchCountLabel = nullptr;
    QTableWidget *m_logTable = nullptr;
    QTableWidget *m_ipCountsTable = nullptr;
};
