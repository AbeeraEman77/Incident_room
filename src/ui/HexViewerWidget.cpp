#include "ui/HexViewerWidget.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "core/HexInspector.h"

HexViewerWidget::HexViewerWidget(QWidget *parent)
    : Tool(parent)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(8, 8, 8, 8);
    rootLayout->setSpacing(8);

    auto *topRow = new QHBoxLayout();
    m_openButton = new QPushButton(QStringLiteral("Open File..."), this);
    m_openButton->setObjectName(QStringLiteral("hexOpenButton"));
    m_fileLabel = new QLabel(QStringLiteral("No file loaded."), this);
    m_sizeLabel = new QLabel(QStringLiteral("0 bytes"), this);
    topRow->addWidget(m_openButton);
    topRow->addWidget(m_fileLabel, 1);
    topRow->addWidget(m_sizeLabel);
    rootLayout->addLayout(topRow);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setObjectName(QStringLiteral("hexErrorLabel"));
    m_errorLabel->setProperty("state", QStringLiteral("error"));
    m_errorLabel->setWordWrap(true);
    m_errorLabel->hide();
    rootLayout->addWidget(m_errorLabel);

    QFont monoFont(QStringLiteral("Consolas"));
    monoFont.setStyleHint(QFont::Monospace);

    auto *columnHeader = new QLabel(
        QStringLiteral("Offset    00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F   ASCII"), this);
    columnHeader->setFont(monoFont);
    columnHeader->setProperty("tableHeaderBar", true);
    rootLayout->addWidget(columnHeader);

    m_hexView = new QPlainTextEdit(this);
    m_hexView->setObjectName(QStringLiteral("hexDumpView"));
    m_hexView->setFont(monoFont);
    m_hexView->setReadOnly(true);
    m_hexView->setLineWrapMode(QPlainTextEdit::NoWrap);
    rootLayout->addWidget(m_hexView, 1);

    connect(m_openButton, &QPushButton::clicked, this, &HexViewerWidget::onOpenClicked);
}

QString HexViewerWidget::toolName() const
{
    return QStringLiteral("Hex Viewer");
}

QString HexViewerWidget::toolDescription() const
{
    return QStringLiteral("Inspect raw file bytes in Offset, Hex, and ASCII columns (max 5 MB).");
}

bool HexViewerWidget::openFile(const QString &filePath, QString *errorMessage)
{
    const HexInspector::LoadResult loaded = HexInspector::loadFile(filePath);
    if (!loaded.ok) {
        m_errorLabel->setText(loaded.errorMessage);
        m_errorLabel->show();
        m_hexView->clear();
        if (errorMessage != nullptr) {
            *errorMessage = loaded.errorMessage;
        }
        return false;
    }

    m_errorLabel->clear();
    m_errorLabel->hide();
    m_currentFilePath = filePath;

    const QFileInfo info(filePath);
    m_fileLabel->setText(info.fileName());
    m_fileLabel->setToolTip(filePath);
    m_sizeLabel->setText(QStringLiteral("%1 bytes").arg(loaded.data.size()));
    m_hexView->setPlainText(HexInspector::formatDump(loaded.data));
    return true;
}

void HexViewerWidget::clearTool()
{
    m_currentFilePath.clear();
    m_fileLabel->setText(QStringLiteral("No file loaded."));
    m_fileLabel->setToolTip(QString());
    m_sizeLabel->setText(QStringLiteral("0 bytes"));
    m_errorLabel->clear();
    m_errorLabel->hide();
    m_hexView->clear();
}

QString HexViewerWidget::dumpText() const
{
    return m_hexView->toPlainText();
}

QLabel *HexViewerWidget::errorLabel() const
{
    return m_errorLabel;
}

void HexViewerWidget::onOpenClicked()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Open Binary File"),
        m_currentFilePath.isEmpty() ? QString() : QFileInfo(m_currentFilePath).absolutePath(),
        QStringLiteral("All Files (*)"));
    if (!path.isEmpty()) {
        openFile(path);
    }
}
