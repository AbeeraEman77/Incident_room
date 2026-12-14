#include "ui/ChallengeEditorScreen.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QSplitter>
#include <QStyle>
#include <QVBoxLayout>

ChallengeEditorScreen::ChallengeEditorScreen(QWidget *parent)
    : QWidget(parent)
    , m_saveRootDir(ChallengeCreator::defaultCustomChallengesDir())
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(16, 12, 16, 12);
    rootLayout->setSpacing(10);

    auto *topBar = new QHBoxLayout();
    m_backButton = new QPushButton(QStringLiteral("Back"), this);
    m_backButton->setObjectName(QStringLiteral("editorBackButton"));
    auto *titleLabel = new QLabel(QStringLiteral("Challenge Editor (Practice Challenges)"), this);
    titleLabel->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: bold;"));
    topBar->addWidget(m_backButton);
    topBar->addSpacing(12);
    topBar->addWidget(titleLabel, 1);
    rootLayout->addLayout(topBar);

    auto *splitter = new QSplitter(Qt::Horizontal, this);

    auto *formScroll = new QScrollArea(splitter);
    formScroll->setWidgetResizable(true);
    auto *formContainer = new QWidget(formScroll);
    auto *formLayout = new QFormLayout(formContainer);
    formLayout->setSpacing(8);

    m_idEdit = new QLineEdit(formContainer);
    m_idEdit->setObjectName(QStringLiteral("editorIdEdit"));
    m_idEdit->setPlaceholderText(QStringLiteral("e.g. practice-custom-1"));

    m_titleEdit = new QLineEdit(formContainer);
    m_titleEdit->setObjectName(QStringLiteral("editorTitleEdit"));

    auto *typeLabel = new QLabel(QStringLiteral("practice (editor challenges are always practice)"), formContainer);

    m_orderSpin = new QSpinBox(formContainer);
    m_orderSpin->setObjectName(QStringLiteral("editorOrderSpin"));
    m_orderSpin->setRange(1, 999);
    m_orderSpin->setValue(10);

    m_pointsSpin = new QSpinBox(formContainer);
    m_pointsSpin->setObjectName(QStringLiteral("editorPointsSpin"));
    m_pointsSpin->setRange(0, 10000);
    m_pointsSpin->setValue(50);

    m_flagFormatEdit = new QLineEdit(QStringLiteral("FLAG{...}"), formContainer);
    m_flagFormatEdit->setObjectName(QStringLiteral("editorFlagFormatEdit"));

    m_plainFlagEdit = new QLineEdit(formContainer);
    m_plainFlagEdit->setObjectName(QStringLiteral("editorPlainFlagEdit"));
    m_plainFlagEdit->setPlaceholderText(QStringLiteral("FLAG{answer} — hashed before saving"));

    m_storyEdit = new QPlainTextEdit(formContainer);
    m_storyEdit->setObjectName(QStringLiteral("editorStoryEdit"));
    m_storyEdit->setMaximumHeight(80);

    m_questionEdit = new QPlainTextEdit(formContainer);
    m_questionEdit->setObjectName(QStringLiteral("editorQuestionEdit"));
    m_questionEdit->setMaximumHeight(65);

    for (int i = 0; i < 3; ++i) {
        m_hintEdits[i] = new QLineEdit(formContainer);
        m_hintEdits[i]->setObjectName(QStringLiteral("editorHintEdit_%1").arg(i));
        m_hintEdits[i]->setPlaceholderText(QStringLiteral("Optional hint %1").arg(i + 1));
    }

    auto *filesWidget = new QWidget(formContainer);
    auto *filesLayout = new QHBoxLayout(filesWidget);
    filesLayout->setContentsMargins(0, 0, 0, 0);
    m_filesList = new QListWidget(filesWidget);
    m_filesList->setObjectName(QStringLiteral("editorFilesList"));
    m_filesList->setMaximumHeight(80);
    auto *fileButtons = new QVBoxLayout();
    m_addFileButton = new QPushButton(QStringLiteral("Add File..."), filesWidget);
    m_removeFileButton = new QPushButton(QStringLiteral("Remove"), filesWidget);
    fileButtons->addWidget(m_addFileButton);
    fileButtons->addWidget(m_removeFileButton);
    fileButtons->addStretch(1);
    filesLayout->addWidget(m_filesList, 1);
    filesLayout->addLayout(fileButtons);

    m_explanationEdit = new QPlainTextEdit(formContainer);
    m_explanationEdit->setObjectName(QStringLiteral("editorExplanationEdit"));
    m_explanationEdit->setMaximumHeight(80);

    formLayout->addRow(QStringLiteral("ID *:"), m_idEdit);
    formLayout->addRow(QStringLiteral("Title *:"), m_titleEdit);
    formLayout->addRow(QStringLiteral("Type:"), typeLabel);
    formLayout->addRow(QStringLiteral("Order *:"), m_orderSpin);
    formLayout->addRow(QStringLiteral("Points *:"), m_pointsSpin);
    formLayout->addRow(QStringLiteral("Flag Format *:"), m_flagFormatEdit);
    formLayout->addRow(QStringLiteral("Plain Flag *:"), m_plainFlagEdit);
    formLayout->addRow(QStringLiteral("Story *:"), m_storyEdit);
    formLayout->addRow(QStringLiteral("Question *:"), m_questionEdit);
    formLayout->addRow(QStringLiteral("Hint 1:"), m_hintEdits[0]);
    formLayout->addRow(QStringLiteral("Hint 2:"), m_hintEdits[1]);
    formLayout->addRow(QStringLiteral("Hint 3:"), m_hintEdits[2]);
    formLayout->addRow(QStringLiteral("Evidence Files:"), filesWidget);
    formLayout->addRow(QStringLiteral("Explanation *:"), m_explanationEdit);

    formScroll->setWidget(formContainer);

    auto *rightPanel = new QWidget(splitter);
    auto *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(8, 0, 0, 0);
    rightLayout->setSpacing(8);

    auto *btnRow = new QHBoxLayout();
    m_previewButton = new QPushButton(QStringLiteral("Validate & Preview"), rightPanel);
    m_previewButton->setObjectName(QStringLiteral("editorPreviewButton"));
    m_saveButton = new QPushButton(QStringLiteral("Save Challenge"), rightPanel);
    m_saveButton->setObjectName(QStringLiteral("editorSaveButton"));
    m_saveButton->setProperty("accent", QStringLiteral("primary"));
    btnRow->addWidget(m_previewButton);
    btnRow->addWidget(m_saveButton);
    rightLayout->addLayout(btnRow);

    m_statusLabel = new QLabel(rightPanel);
    m_statusLabel->setObjectName(QStringLiteral("editorStatusLabel"));
    m_statusLabel->setWordWrap(true);
    rightLayout->addWidget(m_statusLabel);

    rightLayout->addWidget(new QLabel(QStringLiteral("Preview (flag is hashed, never saved in plain text):"), rightPanel));
    m_previewEdit = new QPlainTextEdit(rightPanel);
    m_previewEdit->setObjectName(QStringLiteral("editorPreviewEdit"));
    m_previewEdit->setReadOnly(true);
    rightLayout->addWidget(m_previewEdit, 1);

    splitter->addWidget(formScroll);
    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    rootLayout->addWidget(splitter, 1);

    connect(m_backButton, &QPushButton::clicked, this, &ChallengeEditorScreen::backRequested);
    connect(m_addFileButton, &QPushButton::clicked, this, &ChallengeEditorScreen::onAddFileClicked);
    connect(m_removeFileButton, &QPushButton::clicked, this, &ChallengeEditorScreen::onRemoveFileClicked);
    connect(m_previewButton, &QPushButton::clicked, this, &ChallengeEditorScreen::onPreviewClicked);
    connect(m_saveButton, &QPushButton::clicked, this, &ChallengeEditorScreen::onSaveClicked);
}

void ChallengeEditorScreen::setExistingIds(const QSet<QString> &ids)
{
    m_existingIds = ids;
}

void ChallengeEditorScreen::setSaveRootDirectory(const QString &dirPath)
{
    m_saveRootDir = dirPath;
}

void ChallengeEditorScreen::clearForm()
{
    m_idEdit->clear();
    m_titleEdit->clear();
    m_orderSpin->setValue(10);
    m_pointsSpin->setValue(50);
    m_flagFormatEdit->setText(QStringLiteral("FLAG{...}"));
    m_plainFlagEdit->clear();
    m_storyEdit->clear();
    m_questionEdit->clear();
    for (QLineEdit *edit : m_hintEdits) {
        edit->clear();
    }
    m_filesList->clear();
    m_explanationEdit->clear();
    m_statusLabel->clear();
    m_previewEdit->clear();
}

void ChallengeEditorScreen::addEvidenceFile(const QString &filePath)
{
    if (filePath.trimmed().isEmpty()) {
        return;
    }
    const QFileInfo info(filePath);
    auto *item = new QListWidgetItem(info.fileName(), m_filesList);
    item->setData(Qt::UserRole, filePath);
    item->setToolTip(filePath);
}

ChallengeCreator::Draft ChallengeEditorScreen::buildDraft() const
{
    ChallengeCreator::Draft draft;
    draft.id = m_idEdit->text().trimmed();
    draft.title = m_titleEdit->text().trimmed();
    draft.order = m_orderSpin->value();
    draft.points = m_pointsSpin->value();
    draft.flagFormat = m_flagFormatEdit->text().trimmed();
    draft.plainFlag = m_plainFlagEdit->text();
    draft.story = m_storyEdit->toPlainText().trimmed();
    draft.question = m_questionEdit->toPlainText().trimmed();
    draft.explanation = m_explanationEdit->toPlainText().trimmed();

    for (QLineEdit *edit : m_hintEdits) {
        const QString text = edit->text().trimmed();
        if (!text.isEmpty()) {
            draft.hints.append(text);
        }
    }

    for (int i = 0; i < m_filesList->count(); ++i) {
        draft.sourceFilePaths.append(m_filesList->item(i)->data(Qt::UserRole).toString());
    }

    return draft;
}

bool ChallengeEditorScreen::validateAndPreview()
{
    const ChallengeCreator::ValidationResult res =
        ChallengeCreator::validateAndBuildPreview(buildDraft(), m_existingIds);
    if (!res.ok) {
        m_statusLabel->setProperty("state", QStringLiteral("error"));
        m_statusLabel->style()->unpolish(m_statusLabel);
        m_statusLabel->style()->polish(m_statusLabel);
        m_statusLabel->setText(res.errorMessage);
        m_previewEdit->clear();
        return false;
    }

    m_statusLabel->setProperty("state", QStringLiteral("success"));
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
    m_statusLabel->setText(QStringLiteral("Validation passed. Ready to save."));
    m_previewEdit->setPlainText(res.previewText);
    return true;
}

bool ChallengeEditorScreen::saveCurrentChallenge()
{
    const ChallengeCreator::Draft draft = buildDraft();
    const ChallengeCreator::SaveResult res =
        ChallengeCreator::saveChallenge(draft, m_existingIds, m_saveRootDir);
    if (!res.ok) {
        m_statusLabel->setProperty("state", QStringLiteral("error"));
        m_statusLabel->style()->unpolish(m_statusLabel);
        m_statusLabel->style()->polish(m_statusLabel);
        m_statusLabel->setText(res.errorMessage);
        return false;
    }

    m_existingIds.insert(res.challenge.id());
    m_statusLabel->setProperty("state", QStringLiteral("success"));
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
    m_statusLabel->setText(
        QStringLiteral("Saved challenge '%1' to %2 and loaded into Case Map.")
            .arg(res.challenge.id(), res.challengeDirectory));
    emit challengeSaved(res.challenge.id());
    return true;
}

QLineEdit *ChallengeEditorScreen::idInput() const
{
    return m_idEdit;
}

QLineEdit *ChallengeEditorScreen::titleInput() const
{
    return m_titleEdit;
}

QSpinBox *ChallengeEditorScreen::orderInput() const
{
    return m_orderSpin;
}

QSpinBox *ChallengeEditorScreen::pointsInput() const
{
    return m_pointsSpin;
}

QLineEdit *ChallengeEditorScreen::flagFormatInput() const
{
    return m_flagFormatEdit;
}

QLineEdit *ChallengeEditorScreen::plainFlagInput() const
{
    return m_plainFlagEdit;
}

QPlainTextEdit *ChallengeEditorScreen::storyInput() const
{
    return m_storyEdit;
}

QPlainTextEdit *ChallengeEditorScreen::questionInput() const
{
    return m_questionEdit;
}

QLineEdit *ChallengeEditorScreen::hintInput(int index) const
{
    if (index < 0 || index >= 3) {
        return nullptr;
    }
    return m_hintEdits[index];
}

QListWidget *ChallengeEditorScreen::filesList() const
{
    return m_filesList;
}

QPlainTextEdit *ChallengeEditorScreen::explanationInput() const
{
    return m_explanationEdit;
}

QPlainTextEdit *ChallengeEditorScreen::previewOutput() const
{
    return m_previewEdit;
}

QLabel *ChallengeEditorScreen::statusLabel() const
{
    return m_statusLabel;
}

QPushButton *ChallengeEditorScreen::previewButton() const
{
    return m_previewButton;
}

QPushButton *ChallengeEditorScreen::saveButton() const
{
    return m_saveButton;
}

QPushButton *ChallengeEditorScreen::backButton() const
{
    return m_backButton;
}

void ChallengeEditorScreen::onAddFileClicked()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Select Evidence File"), QString(), QStringLiteral("All Files (*)"));
    if (!path.isEmpty()) {
        addEvidenceFile(path);
    }
}

void ChallengeEditorScreen::onRemoveFileClicked()
{
    const int row = m_filesList->currentRow();
    if (row >= 0) {
        delete m_filesList->takeItem(row);
    }
}

void ChallengeEditorScreen::onPreviewClicked()
{
    validateAndPreview();
}

void ChallengeEditorScreen::onSaveClicked()
{
    saveCurrentChallenge();
}
