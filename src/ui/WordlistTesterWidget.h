#pragma once

#include "core/WordlistTester.h"
#include "ui/Tool.h"

class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;

class WordlistTesterWidget : public Tool
{
    Q_OBJECT

public:
    explicit WordlistTesterWidget(QWidget *parent = nullptr);

    QString toolName() const override;
    QString toolDescription() const override;
    bool openFile(const QString &filePath, QString *errorMessage = nullptr) override;
    void clearTool() override;

    void setTargetHash(const QString &hashHex);
    void setWordlistPath(const QString &filePath);
    bool startSearch();
    void cancelSearch();

    QLineEdit *hashInput() const;
    QLabel *wordlistLabel() const;
    QPushButton *startButton() const;
    QPushButton *cancelButton() const;
    QProgressBar *progressBar() const;
    QLabel *statusLabel() const;
    QLineEdit *resultOutput() const;
    WordlistTester *tester();

private slots:
    void onLoadHashFileClicked();
    void onChooseWordlistClicked();
    void onStartClicked();
    void onCancelClicked();
    void onProgressChanged(int processed, int total);
    void onSearchFinished(const WordlistTester::Result &result);

private:
    WordlistTester m_tester;
    QString m_wordlistPath;

    QLineEdit *m_hashEdit = nullptr;
    QPushButton *m_loadHashButton = nullptr;
    QPushButton *m_chooseWordlistButton = nullptr;
    QLabel *m_wordlistLabel = nullptr;
    QPushButton *m_startButton = nullptr;
    QPushButton *m_cancelButton = nullptr;
    QProgressBar *m_progressBar = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLineEdit *m_resultEdit = nullptr;
};
