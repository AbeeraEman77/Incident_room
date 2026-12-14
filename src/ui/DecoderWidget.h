#pragma once

#include <QByteArray>

#include "ui/Tool.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

class DecoderWidget : public Tool
{
    Q_OBJECT

public:
    enum class Operation
    {
        Base64Encode,
        Base64Decode,
        CaesarEncode,
        CaesarDecode,
        XorWithKey
    };

    explicit DecoderWidget(QWidget *parent = nullptr);

    QString toolName() const override;
    QString toolDescription() const override;
    bool openFile(const QString &filePath, QString *errorMessage = nullptr) override;
    void clearTool() override;

    void setInputBytes(const QByteArray &bytes);
    QByteArray inputBytes() const;
    QByteArray outputBytes() const;

    void selectOperation(Operation op);
    void setCaesarShift(int shift);
    void setXorKey(const QString &key);
    bool runStep();
    void useOutputAsInput();

    QLabel *errorLabel() const;
    QPlainTextEdit *outputEdit() const;

private slots:
    void onLoadFileClicked();
    void onOperationChanged();
    void onInputTextEdited();
    void onRunClicked();
    void onUseOutputClicked();

private:
    void refreshInputDisplay(bool treatAsRawPipeline);
    void refreshOutputDisplay();
    static bool isCleanUtf8Text(const QByteArray &bytes);
    static QString formatHexPreview(const QByteArray &bytes);

    QByteArray m_inputBytes;
    QByteArray m_outputBytes;
    bool m_suppressInputEdited = false;

    QPushButton *m_loadFileButton = nullptr;
    QPushButton *m_clearButton = nullptr;
    QLabel *m_fileLabel = nullptr;
    QLabel *m_inputInfoLabel = nullptr;
    QPlainTextEdit *m_inputEdit = nullptr;

    QComboBox *m_operationCombo = nullptr;
    QLabel *m_shiftLabel = nullptr;
    QSpinBox *m_shiftSpin = nullptr;
    QLabel *m_keyLabel = nullptr;
    QLineEdit *m_keyEdit = nullptr;
    QPushButton *m_runButton = nullptr;

    QLabel *m_errorLabel = nullptr;
    QLabel *m_outputInfoLabel = nullptr;
    QPlainTextEdit *m_outputEdit = nullptr;
    QPushButton *m_useOutputButton = nullptr;
};
