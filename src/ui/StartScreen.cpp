#include "ui/StartScreen.h"

#include <QDateTime>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QVBoxLayout>

StartScreen::StartScreen(QWidget *parent)
    : QWidget(parent)
{
    auto *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(32, 24, 32, 24);
    outerLayout->setSpacing(16);

    auto *titleLabel = new QLabel(QStringLiteral("Incident Room"), this);
    titleLabel->setStyleSheet(QStringLiteral("font-size: 26px; font-weight: bold;"));
    outerLayout->addWidget(titleLabel);

    auto *subtitleLabel = new QLabel(
        QStringLiteral("Offline Cybersecurity Incident Investigation — Investigate the breach chapter by chapter."),
        this);
    subtitleLabel->setWordWrap(true);
    outerLayout->addWidget(subtitleLabel);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setObjectName(QStringLiteral("startErrorLabel"));
    m_errorLabel->setProperty("state", QStringLiteral("error"));
    m_errorLabel->setWordWrap(true);
    m_errorLabel->hide();
    outerLayout->addWidget(m_errorLabel);

    auto *createBox = new QGroupBox(QStringLiteral("New Analyst Profile"), this);
    auto *createLayout = new QHBoxLayout(createBox);
    m_nameEdit = new QLineEdit(createBox);
    m_nameEdit->setObjectName(QStringLiteral("startNameEdit"));
    m_nameEdit->setPlaceholderText(QStringLiteral("Enter analyst name..."));
    m_createButton = new QPushButton(QStringLiteral("Create & Start"), createBox);
    m_createButton->setObjectName(QStringLiteral("startCreateButton"));
    m_createButton->setProperty("accent", QStringLiteral("primary"));
    createLayout->addWidget(m_nameEdit, 1);
    createLayout->addWidget(m_createButton);
    outerLayout->addWidget(createBox);

    auto *resumeBox = new QGroupBox(QStringLiteral("Resume Existing Analyst"), this);
    auto *resumeLayout = new QVBoxLayout(resumeBox);
    m_playersList = new QListWidget(resumeBox);
    m_playersList->setObjectName(QStringLiteral("startPlayersList"));
    auto *resumeButtonsLayout = new QHBoxLayout();
    m_scoreboardButton = new QPushButton(QStringLiteral("View Scoreboard"), resumeBox);
    m_scoreboardButton->setObjectName(QStringLiteral("startScoreboardButton"));
    m_selectButton = new QPushButton(QStringLiteral("Continue Selected"), resumeBox);
    m_selectButton->setObjectName(QStringLiteral("startSelectButton"));
    m_selectButton->setEnabled(false);
    resumeButtonsLayout->addWidget(m_scoreboardButton);
    resumeButtonsLayout->addStretch(1);
    resumeButtonsLayout->addWidget(m_selectButton);
    resumeLayout->addWidget(m_playersList, 1);
    resumeLayout->addLayout(resumeButtonsLayout);
    outerLayout->addWidget(resumeBox, 1);

    connect(m_createButton, &QPushButton::clicked, this, &StartScreen::onCreateClicked);
    connect(m_nameEdit, &QLineEdit::returnPressed, this, &StartScreen::onCreateClicked);
    connect(m_selectButton, &QPushButton::clicked, this, &StartScreen::onSelectClicked);
    connect(m_scoreboardButton, &QPushButton::clicked, this, &StartScreen::scoreboardRequested);
    connect(m_playersList, &QListWidget::itemSelectionChanged,
            this, &StartScreen::onPlayerSelectionChanged);
    connect(m_playersList, &QListWidget::itemDoubleClicked,
            this, [this](QListWidgetItem *) { onSelectClicked(); });
}

void StartScreen::setPlayers(const QList<DatabaseManager::PlayerRecord> &players)
{
    m_playersList->clear();
    for (const DatabaseManager::PlayerRecord &player : players) {
        const QString createdStr =
            QDateTime::fromMSecsSinceEpoch(player.createdAtMs).toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm"));
        auto *item = new QListWidgetItem(
            QStringLiteral("%1  (created %2)").arg(player.name, createdStr), m_playersList);
        item->setData(Qt::UserRole, player.id);
    }
    onPlayerSelectionChanged();
}

void StartScreen::showError(const QString &message)
{
    m_errorLabel->setText(message);
    m_errorLabel->show();
}

void StartScreen::clearError()
{
    m_errorLabel->clear();
    m_errorLabel->hide();
}

QLineEdit *StartScreen::nameInput() const
{
    return m_nameEdit;
}

QPushButton *StartScreen::createButton() const
{
    return m_createButton;
}

QListWidget *StartScreen::playersList() const
{
    return m_playersList;
}

QPushButton *StartScreen::selectButton() const
{
    return m_selectButton;
}

QPushButton *StartScreen::scoreboardButton() const
{
    return m_scoreboardButton;
}

QLabel *StartScreen::errorLabel() const
{
    return m_errorLabel;
}

void StartScreen::onCreateClicked()
{
    clearError();
    emit createPlayerRequested(m_nameEdit->text());
}

void StartScreen::onSelectClicked()
{
    clearError();
    const QListWidgetItem *item = m_playersList->currentItem();
    if (item == nullptr) {
        showError(QStringLiteral("Please select a player profile."));
        return;
    }
    emit selectPlayerRequested(item->data(Qt::UserRole).toLongLong());
}

void StartScreen::onPlayerSelectionChanged()
{
    m_selectButton->setEnabled(m_playersList->currentItem() != nullptr);
}
