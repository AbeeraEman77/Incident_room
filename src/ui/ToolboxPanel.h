#pragma once

#include <QWidget>

class DecoderWidget;
class HexViewerWidget;
class LogViewer;
class QLabel;
class QPushButton;
class QTabWidget;
class StegoExtractorWidget;
class Tool;
class WordlistTesterWidget;

class ToolboxPanel : public QWidget
{
    Q_OBJECT

public:
    explicit ToolboxPanel(QWidget *parent = nullptr);

    LogViewer *logViewer() const;
    DecoderWidget *decoderWidget() const;
    StegoExtractorWidget *stegoExtractorWidget() const;
    HexViewerWidget *hexViewerWidget() const;
    WordlistTesterWidget *wordlistTesterWidget() const;
    QPushButton *closeButton() const;
    bool openFileInAppropriateTool(const QString &filePath, QString *errorMessage = nullptr);
    void showTool(Tool *tool);

signals:
    void closeRequested();

private:
    QTabWidget *m_tabs = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_closeButton = nullptr;
    LogViewer *m_logViewer = nullptr;
    DecoderWidget *m_decoderWidget = nullptr;
    StegoExtractorWidget *m_stegoWidget = nullptr;
    HexViewerWidget *m_hexWidget = nullptr;
    WordlistTesterWidget *m_wordlistWidget = nullptr;
};
