#include "ui/ToolboxPanel.h"

#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

#include "ui/DecoderWidget.h"
#include "ui/HexViewerWidget.h"
#include "ui/LogViewer.h"
#include "ui/StegoExtractorWidget.h"
#include "ui/Tool.h"
#include "ui/WordlistTesterWidget.h"

ToolboxPanel::ToolboxPanel(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(6);

    auto *headerRow = new QHBoxLayout();
    auto *title = new QLabel(QStringLiteral("Investigation Toolbox"), this);
    title->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 14px;"));
    m_closeButton = new QPushButton(QStringLiteral("Close"), this);
    m_closeButton->setObjectName(QStringLiteral("toolboxCloseButton"));
    m_closeButton->setToolTip(QStringLiteral("Hide the Investigation Toolbox"));
    headerRow->addWidget(title, 1);
    headerRow->addWidget(m_closeButton);
    layout->addLayout(headerRow);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setProperty("state", QStringLiteral("error"));
    m_statusLabel->setWordWrap(true);
    m_statusLabel->hide();
    layout->addWidget(m_statusLabel);

    m_tabs = new QTabWidget(this);
    m_tabs->setObjectName(QStringLiteral("toolboxTabs"));
    m_tabs->setUsesScrollButtons(true);
    m_tabs->setElideMode(Qt::ElideNone);

    m_logViewer = new LogViewer(m_tabs);
    m_decoderWidget = new DecoderWidget(m_tabs);
    m_stegoWidget = new StegoExtractorWidget(m_tabs);
    m_hexWidget = new HexViewerWidget(m_tabs);
    m_wordlistWidget = new WordlistTesterWidget(m_tabs);
    m_tabs->addTab(m_logViewer, m_logViewer->toolName());
    m_tabs->addTab(m_decoderWidget, m_decoderWidget->toolName());
    m_tabs->addTab(m_stegoWidget, m_stegoWidget->toolName());
    m_tabs->addTab(m_hexWidget, m_hexWidget->toolName());
    m_tabs->addTab(m_wordlistWidget, m_wordlistWidget->toolName());

    layout->addWidget(m_tabs, 1);

    connect(m_closeButton, &QPushButton::clicked, this, &ToolboxPanel::closeRequested);
}

LogViewer *ToolboxPanel::logViewer() const
{
    return m_logViewer;
}

DecoderWidget *ToolboxPanel::decoderWidget() const
{
    return m_decoderWidget;
}

StegoExtractorWidget *ToolboxPanel::stegoExtractorWidget() const
{
    return m_stegoWidget;
}

HexViewerWidget *ToolboxPanel::hexViewerWidget() const
{
    return m_hexWidget;
}

WordlistTesterWidget *ToolboxPanel::wordlistTesterWidget() const
{
    return m_wordlistWidget;
}

QPushButton *ToolboxPanel::closeButton() const
{
    return m_closeButton;
}

bool ToolboxPanel::openFileInAppropriateTool(const QString &filePath, QString *errorMessage)
{
    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile()) {
        const QString err = QStringLiteral("Evidence file '%1' does not exist.").arg(filePath);
        m_statusLabel->setText(err);
        m_statusLabel->show();
        if (errorMessage != nullptr) {
            *errorMessage = err;
        }
        return false;
    }

    m_statusLabel->clear();
    m_statusLabel->hide();

    const QString ext = info.suffix().toLower();
    const QString baseLower = info.fileName().toLower();
    if (ext == QStringLiteral("log")) {
        showTool(m_logViewer);
        return m_logViewer->openFile(filePath, errorMessage);
    }
    if (ext == QStringLiteral("png")) {
        showTool(m_stegoWidget);
        return m_stegoWidget->openFile(filePath, errorMessage);
    }
    if (baseLower.contains(QStringLiteral("wordlist")) || baseLower.contains(QStringLiteral("hash"))) {
        showTool(m_wordlistWidget);
        return m_wordlistWidget->openFile(filePath, errorMessage);
    }
    if (ext == QStringLiteral("txt") || ext == QStringLiteral("b64")) {
        showTool(m_decoderWidget);
        return m_decoderWidget->openFile(filePath, errorMessage);
    }

    showTool(m_hexWidget);
    return m_hexWidget->openFile(filePath, errorMessage);
}

void ToolboxPanel::showTool(Tool *tool)
{
    if (tool != nullptr) {
        m_tabs->setCurrentWidget(tool);
    }
}
