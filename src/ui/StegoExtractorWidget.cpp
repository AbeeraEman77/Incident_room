#include "ui/StegoExtractorWidget.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImageReader>
#include <QLabel>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "core/StegoExtractor.h"

StegoExtractorWidget::StegoExtractorWidget(QWidget *parent)
    : Tool(parent)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(8, 8, 8, 8);
    rootLayout->setSpacing(8);

    auto *topRow = new QHBoxLayout();
    m_openButton = new QPushButton(QStringLiteral("Open PNG Image..."), this);
    m_openButton->setObjectName(QStringLiteral("stegoOpenButton"));
    m_extractButton = new QPushButton(QStringLiteral("Extract Hidden Text"), this);
    m_extractButton->setObjectName(QStringLiteral("stegoExtractButton"));
    m_extractButton->setProperty("accent", QStringLiteral("primary"));
    m_extractButton->setEnabled(false);
    m_fileLabel = new QLabel(QStringLiteral("No PNG loaded."), this);
    topRow->addWidget(m_openButton);
    topRow->addWidget(m_fileLabel, 1);
    topRow->addWidget(m_extractButton);
    rootLayout->addLayout(topRow);

    m_capacityLabel = new QLabel(QStringLiteral("PNG LSB (RGB, big-endian 32-bit length)"), this);
    rootLayout->addWidget(m_capacityLabel);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setObjectName(QStringLiteral("stegoErrorLabel"));
    m_errorLabel->setProperty("state", QStringLiteral("error"));
    m_errorLabel->setWordWrap(true);
    m_errorLabel->hide();
    rootLayout->addWidget(m_errorLabel);

    m_previewLabel = new QLabel(QStringLiteral("Image preview"), this);
    m_previewLabel->setAlignment(Qt::AlignCenter);
    m_previewLabel->setMinimumHeight(140);
    m_previewLabel->setMaximumHeight(220);
    m_previewLabel->setProperty("previewFrame", true);
    rootLayout->addWidget(m_previewLabel);

    rootLayout->addWidget(new QLabel(QStringLiteral("Extracted Payload:"), this));
    m_outputEdit = new QPlainTextEdit(this);
    m_outputEdit->setObjectName(QStringLiteral("stegoOutputEdit"));
    m_outputEdit->setReadOnly(true);
    rootLayout->addWidget(m_outputEdit, 1);

    connect(m_openButton, &QPushButton::clicked, this, &StegoExtractorWidget::onOpenClicked);
    connect(m_extractButton, &QPushButton::clicked, this, &StegoExtractorWidget::onExtractClicked);
}

QString StegoExtractorWidget::toolName() const
{
    return QStringLiteral("Stego Extractor");
}

QString StegoExtractorWidget::toolDescription() const
{
    return QStringLiteral("Extract UTF-8 text hidden in the RGB least significant bits of PNG images.");
}

bool StegoExtractorWidget::openFile(const QString &filePath, QString *errorMessage)
{
    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile()) {
        const QString err = QStringLiteral("PNG file '%1' does not exist.").arg(filePath);
        m_errorLabel->setText(err);
        m_errorLabel->show();
        if (errorMessage != nullptr) {
            *errorMessage = err;
        }
        return false;
    }

    QImageReader reader(filePath);
    const QByteArray fmt = reader.format().toLower();
    if (fmt != QByteArrayLiteral("png")) {
        const QString err = QStringLiteral("Stego extractor supports PNG images only.");
        m_errorLabel->setText(err);
        m_errorLabel->show();
        m_extractButton->setEnabled(false);
        if (errorMessage != nullptr) {
            *errorMessage = err;
        }
        return false;
    }

    const QImage image = reader.read();
    if (image.isNull()) {
        const QString err = QStringLiteral("Failed to read PNG '%1': %2").arg(filePath, reader.errorString());
        m_errorLabel->setText(err);
        m_errorLabel->show();
        m_extractButton->setEnabled(false);
        if (errorMessage != nullptr) {
            *errorMessage = err;
        }
        return false;
    }

    m_errorLabel->clear();
    m_errorLabel->hide();
    m_currentFilePath = filePath;
    m_fileLabel->setText(info.fileName());
    m_fileLabel->setToolTip(filePath);
    m_capacityLabel->setText(
        QStringLiteral("%1 x %2 px  |  Max payload: %3 bytes")
            .arg(image.width())
            .arg(image.height())
            .arg(StegoExtractor::maxPayloadBytes(image)));

    const QPixmap pix = QPixmap::fromImage(image);
    m_previewLabel->setPixmap(
        pix.scaled(360, 200, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    m_outputEdit->clear();
    m_extractButton->setEnabled(true);
    return true;
}

void StegoExtractorWidget::clearTool()
{
    m_currentFilePath.clear();
    m_fileLabel->setText(QStringLiteral("No PNG loaded."));
    m_fileLabel->setToolTip(QString());
    m_capacityLabel->setText(QStringLiteral("PNG LSB (RGB, big-endian 32-bit length)"));
    m_previewLabel->setPixmap(QPixmap());
    m_previewLabel->setText(QStringLiteral("Image preview"));
    m_outputEdit->clear();
    m_errorLabel->clear();
    m_errorLabel->hide();
    m_extractButton->setEnabled(false);
}

bool StegoExtractorWidget::extractFromLoadedImage()
{
    if (m_currentFilePath.isEmpty()) {
        m_errorLabel->setText(QStringLiteral("Load a PNG image first."));
        m_errorLabel->show();
        return false;
    }

    const StegoExtractor::ExtractResult res = StegoExtractor::extractTextFromFile(m_currentFilePath);
    if (!res.ok) {
        m_errorLabel->setText(res.errorMessage);
        m_errorLabel->show();
        m_outputEdit->clear();
        return false;
    }

    m_errorLabel->clear();
    m_errorLabel->hide();
    m_outputEdit->setPlainText(res.text);
    return true;
}

QString StegoExtractorWidget::extractedText() const
{
    return m_outputEdit->toPlainText();
}

QLabel *StegoExtractorWidget::errorLabel() const
{
    return m_errorLabel;
}

QPushButton *StegoExtractorWidget::extractButton() const
{
    return m_extractButton;
}

void StegoExtractorWidget::onOpenClicked()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Open PNG Image"),
        m_currentFilePath.isEmpty() ? QString() : QFileInfo(m_currentFilePath).absolutePath(),
        QStringLiteral("PNG Images (*.png)"));
    if (!path.isEmpty()) {
        openFile(path);
    }
}

void StegoExtractorWidget::onExtractClicked()
{
    extractFromLoadedImage();
}
