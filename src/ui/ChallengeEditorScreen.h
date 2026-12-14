#pragma once

#include <QSet>
#include <QString>
#include <QStringList>
#include <QWidget>

#include "core/ChallengeCreator.h"

class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

class ChallengeEditorScreen : public QWidget
{
    Q_OBJECT

public:
    explicit ChallengeEditorScreen(QWidget *parent = nullptr);

    void setExistingIds(const QSet<QString> &ids);
    void setSaveRootDirectory(const QString &dirPath);
    void clearForm();

    void addEvidenceFile(const QString &filePath);
    ChallengeCreator::Draft buildDraft() const;

    bool validateAndPreview();
    bool saveCurrentChallenge();

    QLineEdit *idInput() const;
    QLineEdit *titleInput() const;
    QSpinBox *orderInput() const;
    QSpinBox *pointsInput() const;
    QLineEdit *flagFormatInput() const;
    QLineEdit *plainFlagInput() const;
    QPlainTextEdit *storyInput() const;
    QPlainTextEdit *questionInput() const;
    QLineEdit *hintInput(int index) const;
    QListWidget *filesList() const;
    QPlainTextEdit *explanationInput() const;
    QPlainTextEdit *previewOutput() const;
    QLabel *statusLabel() const;
    QPushButton *previewButton() const;
    QPushButton *saveButton() const;
    QPushButton *backButton() const;

signals:
    void backRequested();
    void challengeSaved(const QString &challengeId);

private slots:
    void onAddFileClicked();
    void onRemoveFileClicked();
    void onPreviewClicked();
    void onSaveClicked();

private:
    QSet<QString> m_existingIds;
    QString m_saveRootDir;

    QPushButton *m_backButton = nullptr;
    QLineEdit *m_idEdit = nullptr;
    QLineEdit *m_titleEdit = nullptr;
    QSpinBox *m_orderSpin = nullptr;
    QSpinBox *m_pointsSpin = nullptr;
    QLineEdit *m_flagFormatEdit = nullptr;
    QLineEdit *m_plainFlagEdit = nullptr;
    QPlainTextEdit *m_storyEdit = nullptr;
    QPlainTextEdit *m_questionEdit = nullptr;
    QLineEdit *m_hintEdits[3] = {nullptr, nullptr, nullptr};
    QListWidget *m_filesList = nullptr;
    QPushButton *m_addFileButton = nullptr;
    QPushButton *m_removeFileButton = nullptr;
    QPlainTextEdit *m_explanationEdit = nullptr;

    QPushButton *m_previewButton = nullptr;
    QPushButton *m_saveButton = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPlainTextEdit *m_previewEdit = nullptr;
};
