#pragma once

#include "ui/Tool.h"

class QLabel;
class QPlainTextEdit;
class QPushButton;

class StegoExtractorWidget : public Tool
{
    Q_OBJECT

public:
    explicit StegoExtractorWidget(QWidget *parent = nullptr);

    QString toolName() const override;
    QString toolDescription() const override;
    bool openFile(const QString &filePath, QString *errorMessage = nullptr) override;
    void clearTool() override;

    bool extractFromLoadedImage();
    QString extractedText() const;
    QLabel *errorLabel() const;
    QPushButton *extractButton() const;

private slots:
    void onOpenClicked();
    void onExtractClicked();

private:
    QString m_currentFilePath;

    QPushButton *m_openButton = nullptr;
    QPushButton *m_extractButton = nullptr;
    QLabel *m_fileLabel = nullptr;
    QLabel *m_capacityLabel = nullptr;
    QLabel *m_previewLabel = nullptr;
    QLabel *m_errorLabel = nullptr;
    QPlainTextEdit *m_outputEdit = nullptr;
};
