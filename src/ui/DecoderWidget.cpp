#include "ui/DecoderWidget.h"

#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStringConverter>
#include <QVBoxLayout>

#include "core/Decoder.h"

namespace {
constexpr qint64 kMaxDecoderFileBytes = 1024 * 1024;
} // namespace

DecoderWidget::DecoderWidget(QWidget *parent)
    : Tool(parent)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(8, 8, 8, 8);
    rootLayout->setSpacing(8);

    auto *fileRow = new QHBoxLayout();
    m_loadFileButton = new QPushButton(QStringLiteral("Load File..."), this);
    m_loadFileButton->setObjectName(QStringLiteral("decoderLoadButton"));
    m_fileLabel = new QLabel(QStringLiteral("Enter text or load a file"), this);
    m_clearButton = new QPushButton(QStringLiteral("Clear"), this);
    m_clearButton->setObjectName(QStringLiteral("decoderClearButton"));
    fileRow->addWidget(m_loadFileButton);
    fileRow->addWidget(m_fileLabel, 1);
    fileRow->addWidget(m_clearButton);
    rootLayout->addLayout(fileRow);

    m_inputInfoLabel = new QLabel(QStringLiteral("Input (0 bytes):"), this);
    rootLayout->addWidget(m_inputInfoLabel);

    QFont monoFont(QStringLiteral("Consolas"));
    monoFont.setStyleHint(QFont::Monospace);

    m_inputEdit = new QPlainTextEdit(this);
    m_inputEdit->setObjectName(QStringLiteral("decoderInputEdit"));
    m_inputEdit->setFont(monoFont);
    m_inputEdit->setPlaceholderText(QStringLiteral("Paste encoded text or load a challenge file..."));
    rootLayout->addWidget(m_inputEdit, 1);

    auto *controlsRow = new QHBoxLayout();
    m_operationCombo = new QComboBox(this);
    m_operationCombo->setObjectName(QStringLiteral("decoderOpCombo"));
    m_operationCombo->addItem(QStringLiteral("Base64 Decode"), static_cast<int>(Operation::Base64Decode));
    m_operationCombo->addItem(QStringLiteral("Base64 Encode"), static_cast<int>(Operation::Base64Encode));
    m_operationCombo->addItem(QStringLiteral("Caesar Decode"), static_cast<int>(Operation::CaesarDecode));
    m_operationCombo->addItem(QStringLiteral("Caesar Encode"), static_cast<int>(Operation::CaesarEncode));
    m_operationCombo->addItem(QStringLiteral("XOR with Key"), static_cast<int>(Operation::XorWithKey));

    m_shiftLabel = new QLabel(QStringLiteral("Shift:"), this);
    m_shiftSpin = new QSpinBox(this);
    m_shiftSpin->setObjectName(QStringLiteral("decoderShiftSpin"));
    m_shiftSpin->setRange(-25, 25);
    m_shiftSpin->setValue(3);

    m_keyLabel = new QLabel(QStringLiteral("Key:"), this);
    m_keyEdit = new QLineEdit(this);
    m_keyEdit->setObjectName(QStringLiteral("decoderKeyEdit"));
    m_keyEdit->setPlaceholderText(QStringLiteral("XOR text key..."));

    m_runButton = new QPushButton(QStringLiteral("Apply Step"), this);
    m_runButton->setObjectName(QStringLiteral("decoderRunButton"));
    m_runButton->setProperty("accent", QStringLiteral("primary"));

    controlsRow->addWidget(new QLabel(QStringLiteral("Operation:"), this));
    controlsRow->addWidget(m_operationCombo);
    controlsRow->addWidget(m_shiftLabel);
    controlsRow->addWidget(m_shiftSpin);
    controlsRow->addWidget(m_keyLabel);
    controlsRow->addWidget(m_keyEdit, 1);
    controlsRow->addWidget(m_runButton);
    rootLayout->addLayout(controlsRow);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setObjectName(QStringLiteral("decoderErrorLabel"));
    m_errorLabel->setProperty("state", QStringLiteral("error"));
    m_errorLabel->setWordWrap(true);
    m_errorLabel->hide();
    rootLayout->addWidget(m_errorLabel);

    auto *outputHeaderRow = new QHBoxLayout();
    m_outputInfoLabel = new QLabel(QStringLiteral("Output (0 bytes):"), this);
    m_useOutputButton = new QPushButton(QStringLiteral("Use Output as Input"), this);
    m_useOutputButton->setObjectName(QStringLiteral("decoderUseOutputButton"));
    m_useOutputButton->setEnabled(false);
    outputHeaderRow->addWidget(m_outputInfoLabel, 1);
    outputHeaderRow->addWidget(m_useOutputButton);
    rootLayout->addLayout(outputHeaderRow);

    m_outputEdit = new QPlainTextEdit(this);
    m_outputEdit->setObjectName(QStringLiteral("decoderOutputEdit"));
    m_outputEdit->setFont(monoFont);
    m_outputEdit->setReadOnly(true);
    rootLayout->addWidget(m_outputEdit, 1);

    connect(m_loadFileButton, &QPushButton::clicked, this, &DecoderWidget::onLoadFileClicked);
    connect(m_clearButton, &QPushButton::clicked, this, &DecoderWidget::clearTool);
    connect(m_operationCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &DecoderWidget::onOperationChanged);
    connect(m_inputEdit, &QPlainTextEdit::textChanged, this, &DecoderWidget::onInputTextEdited);
    connect(m_runButton, &QPushButton::clicked, this, &DecoderWidget::onRunClicked);
    connect(m_useOutputButton, &QPushButton::clicked, this, &DecoderWidget::onUseOutputClicked);

    onOperationChanged();
}

QString DecoderWidget::toolName() const
{
    return QStringLiteral("Decoder");
}

QString DecoderWidget::toolDescription() const
{
    return QStringLiteral("Chain Base64, Caesar shift, and XOR transformations, preserving raw bytes between steps.");
}

bool DecoderWidget::openFile(const QString &filePath, QString *errorMessage)
{
    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile()) {
        const QString err = QStringLiteral("File '%1' does not exist.").arg(filePath);
        m_errorLabel->setText(err);
        m_errorLabel->show();
        if (errorMessage != nullptr) {
            *errorMessage = err;
        }
        return false;
    }
    if (info.size() > kMaxDecoderFileBytes) {
        const QString err = QStringLiteral("File '%1' exceeds the 1 MB decoder limit.").arg(filePath);
        m_errorLabel->setText(err);
        m_errorLabel->show();
        if (errorMessage != nullptr) {
            *errorMessage = err;
        }
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        const QString err = QStringLiteral("Cannot open '%1': %2").arg(filePath, file.errorString());
        m_errorLabel->setText(err);
        m_errorLabel->show();
        if (errorMessage != nullptr) {
            *errorMessage = err;
        }
        return false;
    }

    m_errorLabel->clear();
    m_errorLabel->hide();
    m_fileLabel->setText(info.fileName());
    m_fileLabel->setToolTip(filePath);

    setInputBytes(file.readAll());
    m_outputBytes.clear();
    refreshOutputDisplay();
    return true;
}

void DecoderWidget::clearTool()
{
    m_inputBytes.clear();
    m_outputBytes.clear();
    m_fileLabel->setText(QStringLiteral("Enter text or load a file"));
    m_fileLabel->setToolTip(QString());
    m_errorLabel->clear();
    m_errorLabel->hide();

    m_suppressInputEdited = true;
    m_inputEdit->clear();
    m_suppressInputEdited = false;
    m_inputInfoLabel->setText(QStringLiteral("Input (0 bytes):"));
    refreshOutputDisplay();
}

void DecoderWidget::setInputBytes(const QByteArray &bytes)
{
    m_inputBytes = bytes;
    refreshInputDisplay(!isCleanUtf8Text(bytes));
}

QByteArray DecoderWidget::inputBytes() const
{
    return m_inputBytes;
}

QByteArray DecoderWidget::outputBytes() const
{
    return m_outputBytes;
}

void DecoderWidget::selectOperation(Operation op)
{
    const int idx = m_operationCombo->findData(static_cast<int>(op));
    if (idx >= 0) {
        m_operationCombo->setCurrentIndex(idx);
    }
}

void DecoderWidget::setCaesarShift(int shift)
{
    m_shiftSpin->setValue(shift);
}

void DecoderWidget::setXorKey(const QString &key)
{
    m_keyEdit->setText(key);
}

bool DecoderWidget::runStep()
{
    m_errorLabel->clear();
    m_errorLabel->hide();

    const auto op = static_cast<Operation>(m_operationCombo->currentData().toInt());
    Decoder::Result res;

    switch (op) {
    case Operation::Base64Encode:
        res = Decoder::base64Encode(m_inputBytes);
        break;
    case Operation::Base64Decode:
        res = Decoder::base64Decode(m_inputBytes);
        break;
    case Operation::CaesarEncode:
        res = Decoder::caesarEncode(m_inputBytes, m_shiftSpin->value());
        break;
    case Operation::CaesarDecode:
        res = Decoder::caesarDecode(m_inputBytes, m_shiftSpin->value());
        break;
    case Operation::XorWithKey:
        res = Decoder::xorWithKey(m_inputBytes, m_keyEdit->text());
        break;
    }

    if (!res.ok) {
        m_errorLabel->setText(res.errorMessage);
        m_errorLabel->show();
        return false;
    }

    m_outputBytes = res.output;
    refreshOutputDisplay();
    return true;
}

void DecoderWidget::useOutputAsInput()
{
    // Keep the exact raw QByteArray so non-printable bytes survive multi-step decoding intact.
    m_inputBytes = m_outputBytes;
    refreshInputDisplay(!isCleanUtf8Text(m_inputBytes));
    m_errorLabel->clear();
    m_errorLabel->hide();
}

QLabel *DecoderWidget::errorLabel() const
{
    return m_errorLabel;
}

QPlainTextEdit *DecoderWidget::outputEdit() const
{
    return m_outputEdit;
}

void DecoderWidget::onLoadFileClicked()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Load File into Decoder"), QString(), QStringLiteral("All Files (*)"));
    if (!path.isEmpty()) {
        openFile(path);
    }
}

void DecoderWidget::onOperationChanged()
{
    const auto op = static_cast<Operation>(m_operationCombo->currentData().toInt());
    const bool isCaesar = (op == Operation::CaesarEncode || op == Operation::CaesarDecode);
    const bool isXor = (op == Operation::XorWithKey);

    m_shiftLabel->setVisible(isCaesar);
    m_shiftSpin->setVisible(isCaesar);
    m_keyLabel->setVisible(isXor);
    m_keyEdit->setVisible(isXor);
}

void DecoderWidget::onInputTextEdited()
{
    if (m_suppressInputEdited) {
        return;
    }
    m_inputBytes = m_inputEdit->toPlainText().toUtf8();
    m_inputInfoLabel->setText(QStringLiteral("Input (%1 bytes, UTF-8 text):").arg(m_inputBytes.size()));
}

void DecoderWidget::onRunClicked()
{
    runStep();
}

void DecoderWidget::onUseOutputClicked()
{
    useOutputAsInput();
}

void DecoderWidget::refreshInputDisplay(bool treatAsRawPipeline)
{
    m_suppressInputEdited = true;
    if (m_inputBytes.isEmpty()) {
        m_inputEdit->clear();
        m_inputInfoLabel->setText(QStringLiteral("Input (0 bytes):"));
    } else if (!treatAsRawPipeline && isCleanUtf8Text(m_inputBytes)) {
        m_inputEdit->setPlainText(QString::fromUtf8(m_inputBytes));
        m_inputInfoLabel->setText(QStringLiteral("Input (%1 bytes, text):").arg(m_inputBytes.size()));
    } else {
        m_inputEdit->setPlainText(formatHexPreview(m_inputBytes));
        m_inputInfoLabel->setText(
            QStringLiteral("Input (%1 raw bytes — binary preview; typing replaces raw buffer):")
                .arg(m_inputBytes.size()));
    }
    m_suppressInputEdited = false;
}

void DecoderWidget::refreshOutputDisplay()
{
    m_useOutputButton->setEnabled(!m_outputBytes.isEmpty());
    if (m_outputBytes.isEmpty()) {
        m_outputEdit->clear();
        m_outputInfoLabel->setText(QStringLiteral("Output (0 bytes):"));
        return;
    }

    if (isCleanUtf8Text(m_outputBytes)) {
        m_outputEdit->setPlainText(QString::fromUtf8(m_outputBytes));
        m_outputInfoLabel->setText(QStringLiteral("Output (%1 bytes, text):").arg(m_outputBytes.size()));
    } else {
        m_outputEdit->setPlainText(formatHexPreview(m_outputBytes));
        m_outputInfoLabel->setText(
            QStringLiteral("Output (%1 bytes, contains non-printable bytes — click 'Use Output as Input' to chain):")
                .arg(m_outputBytes.size()));
    }
}

bool DecoderWidget::isCleanUtf8Text(const QByteArray &bytes)
{
    QStringDecoder decoder(QStringConverter::Utf8, QStringConverter::Flag::Stateless);
    const QString decoded = decoder(bytes);
    if (decoder.hasError()) {
        return false;
    }
    for (const char raw : bytes) {
        const unsigned char c = static_cast<unsigned char>(raw);
        if (c < 0x20 && c != '\t' && c != '\n' && c != '\r') {
            return false;
        }
        if (c == 0x7F) {
            return false;
        }
    }
    Q_UNUSED(decoded);
    return true;
}

QString DecoderWidget::formatHexPreview(const QByteArray &bytes)
{
    return QString::fromLatin1(bytes.toHex(' '));
}
