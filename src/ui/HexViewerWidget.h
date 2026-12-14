#pragma once

#include "ui/Tool.h"

class QLabel;
class QPlainTextEdit;
class QPushButton;

class HexViewerWidget : public Tool
{
    Q_OBJECT

public:
    explicit HexViewerWidget(QWidget *parent = nullptr);

    QString toolName() const override;
    QString toolDescription() const override;
    bool openFile(const QString &filePath, QString *errorMessage = nullptr) override;
    void clearTool() override;

    QString dumpText() const;
    QLabel *errorLabel() const;

private slots:
    void onOpenClicked();

private:
    QString m_currentFilePath;
    QPushButton *m_openButton = nullptr;
    QLabel *m_fileLabel = nullptr;
    QLabel *m_sizeLabel = nullptr;
    QLabel *m_errorLabel = nullptr;
    QPlainTextEdit *m_hexView = nullptr;
};
