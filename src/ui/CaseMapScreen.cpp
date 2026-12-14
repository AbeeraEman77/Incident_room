#include "ui/CaseMapScreen.h"

#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace {

QString statusLabelText(GameManager::ChallengeStatus status)
{
    switch (status) {
    case GameManager::ChallengeStatus::Locked:
        return QStringLiteral("Locked");
    case GameManager::ChallengeStatus::Unlocked:
        return QStringLiteral("Unlocked");
    case GameManager::ChallengeStatus::Solved:
        return QStringLiteral("Solved");
    }
    return QStringLiteral("Locked");
}

QString statusBadgeKey(GameManager::ChallengeStatus status)
{
    switch (status) {
    case GameManager::ChallengeStatus::Locked:
        return QStringLiteral("locked");
    case GameManager::ChallengeStatus::Unlocked:
        return QStringLiteral("unlocked");
    case GameManager::ChallengeStatus::Solved:
        return QStringLiteral("solved");
    }
    return QStringLiteral("locked");
}

} // namespace

CaseMapScreen::CaseMapScreen(QWidget *parent)
    : QWidget(parent)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(20, 16, 20, 16);
    rootLayout->setSpacing(12);

    auto *headerRow = new QHBoxLayout();
    auto *titleLabel = new QLabel(QStringLiteral("Case Map"), this);
    titleLabel->setStyleSheet(QStringLiteral("font-size: 22px; font-weight: bold;"));
    m_playerSummaryLabel = new QLabel(this);
    m_playerSummaryLabel->setObjectName(QStringLiteral("caseMapPlayerSummary"));
    m_playerSummaryLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    headerRow->addWidget(titleLabel);
    headerRow->addSpacing(12);
    headerRow->addWidget(m_playerSummaryLabel, 1);
    rootLayout->addLayout(headerRow);

    auto *actionsRow = new QHBoxLayout();
    m_scoreboardButton = new QPushButton(QStringLiteral("Scoreboard"), this);
    m_scoreboardButton->setObjectName(QStringLiteral("caseMapScoreboardButton"));
    m_editorButton = new QPushButton(QStringLiteral("Challenge Editor"), this);
    m_editorButton->setObjectName(QStringLiteral("caseMapEditorButton"));
    m_toolboxButton = new QPushButton(QStringLiteral("Toggle Toolbox"), this);
    m_toolboxButton->setObjectName(QStringLiteral("caseMapToolboxButton"));
    m_switchPlayerButton = new QPushButton(QStringLiteral("Switch Player"), this);
    m_switchPlayerButton->setObjectName(QStringLiteral("caseMapSwitchPlayerButton"));

    actionsRow->addWidget(m_scoreboardButton);
    actionsRow->addWidget(m_editorButton);
    actionsRow->addWidget(m_toolboxButton);
    actionsRow->addStretch(1);
    actionsRow->addWidget(m_switchPlayerButton);
    rootLayout->addLayout(actionsRow);

    m_loadWarningLabel = new QLabel(this);
    m_loadWarningLabel->setObjectName(QStringLiteral("caseMapLoadWarning"));
    m_loadWarningLabel->setProperty("banner", QStringLiteral("warning"));
    m_loadWarningLabel->setWordWrap(true);
    m_loadWarningLabel->hide();
    rootLayout->addWidget(m_loadWarningLabel);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    auto *scrollContent = new QWidget(scrollArea);
    auto *contentLayout = new QVBoxLayout(scrollContent);
    contentLayout->setContentsMargins(0, 6, 4, 4);
    contentLayout->setSpacing(14);

    auto *storyGroup = new QGroupBox(QStringLiteral("Story Chapters"), scrollContent);
    m_storyLayout = new QVBoxLayout(storyGroup);
    m_storyLayout->setSpacing(8);
    contentLayout->addWidget(storyGroup);

    auto *practiceGroup = new QGroupBox(QStringLiteral("Practice Challenges"), scrollContent);
    m_practiceLayout = new QVBoxLayout(practiceGroup);
    m_practiceLayout->setSpacing(8);
    contentLayout->addWidget(practiceGroup);

    contentLayout->addStretch(1);
    scrollArea->setWidget(scrollContent);
    rootLayout->addWidget(scrollArea, 1);

    connect(m_scoreboardButton, &QPushButton::clicked,
            this, &CaseMapScreen::scoreboardRequested);
    connect(m_editorButton, &QPushButton::clicked,
            this, &CaseMapScreen::editorRequested);
    connect(m_switchPlayerButton, &QPushButton::clicked,
            this, &CaseMapScreen::switchPlayerRequested);
    connect(m_toolboxButton, &QPushButton::clicked,
            this, &CaseMapScreen::toggleToolboxRequested);
}

void CaseMapScreen::refresh(const GameManager &game)
{
    clearCards();

    const DatabaseManager::PlayerRecord player = game.currentPlayer();
    const int totalPoints = game.hasCurrentPlayer() ? game.currentPlayerTotalPoints() : 0;
    m_playerSummaryLabel->setText(
        QStringLiteral("Analyst: %1  |  Total Score: %2 pts")
            .arg(player.name)
            .arg(totalPoints));

    const QStringList loadErrors = game.loadErrors();
    if (loadErrors.isEmpty()) {
        m_loadWarningLabel->clear();
        m_loadWarningLabel->hide();
    } else {
        m_loadWarningLabel->setText(
            QStringLiteral("Some challenge folders failed validation and were skipped:\n%1")
                .arg(loadErrors.join(QLatin1Char('\n'))));
        m_loadWarningLabel->show();
    }

    int storyCount = 0;
    int practiceCount = 0;
    const QList<Challenge> all = game.challenges();
    for (const Challenge &ch : all) {
        const GameManager::ChallengeStatus status = game.challengeStatus(ch.id());
        const int availPts = game.availablePointsForChallenge(ch.id());
        QWidget *card = buildChallengeCard(ch, status, availPts);
        if (ch.isStory()) {
            m_storyLayout->addWidget(card);
            ++storyCount;
        } else {
            m_practiceLayout->addWidget(card);
            ++practiceCount;
        }
    }

    if (storyCount == 0) {
        m_storyLayout->addWidget(new QLabel(QStringLiteral("No story chapters loaded."), this));
    }
    if (practiceCount == 0) {
        m_practiceLayout->addWidget(new QLabel(QStringLiteral("No practice challenges loaded."), this));
    }
}

QString CaseMapScreen::statusTextForChallenge(const QString &challengeId) const
{
    return m_statusById.value(challengeId);
}

QPushButton *CaseMapScreen::openButtonForChallenge(const QString &challengeId) const
{
    return m_openButtonsById.value(challengeId, nullptr);
}

QPushButton *CaseMapScreen::scoreboardButton() const
{
    return m_scoreboardButton;
}

QPushButton *CaseMapScreen::editorButton() const
{
    return m_editorButton;
}

QPushButton *CaseMapScreen::switchPlayerButton() const
{
    return m_switchPlayerButton;
}

QLabel *CaseMapScreen::playerSummaryLabel() const
{
    return m_playerSummaryLabel;
}

QLabel *CaseMapScreen::loadWarningLabel() const
{
    return m_loadWarningLabel;
}

void CaseMapScreen::clearCards()
{
    m_statusById.clear();
    m_openButtonsById.clear();

    auto clearLayout = [](QVBoxLayout *layout) {
        while (QLayoutItem *item = layout->takeAt(0)) {
            if (QWidget *w = item->widget()) {
                delete w;
            }
            delete item;
        }
    };
    clearLayout(m_storyLayout);
    clearLayout(m_practiceLayout);
}

QWidget *CaseMapScreen::buildChallengeCard(const Challenge &challenge,
                                           GameManager::ChallengeStatus status,
                                           int availablePoints)
{
    auto *card = new QFrame(this);
    card->setFrameShape(QFrame::StyledPanel);
    card->setObjectName(QStringLiteral("card_%1").arg(challenge.id()));
    card->setProperty("card", true);

    auto *layout = new QHBoxLayout(card);
    layout->setContentsMargins(14, 12, 14, 12);

    auto *infoLayout = new QVBoxLayout();
    auto *title = new QLabel(challenge.title(), card);
    title->setStyleSheet(QStringLiteral("font-size: 15px; font-weight: bold;"));
    auto *meta = new QLabel(
        QStringLiteral("%1  |  Base: %2 pts (Available: %3 pts)")
            .arg(challenge.id())
            .arg(challenge.points())
            .arg(availablePoints),
        card);
    meta->setProperty("muted", true);
    infoLayout->addWidget(title);
    infoLayout->addWidget(meta);

    const QString statusStr = statusLabelText(status);
    m_statusById.insert(challenge.id(), statusStr);

    auto *badge = new QLabel(statusStr, card);
    badge->setObjectName(QStringLiteral("badge_%1").arg(challenge.id()));
    badge->setProperty("statusBadge", statusBadgeKey(status));

    auto *openBtn = new QPushButton(
        status == GameManager::ChallengeStatus::Solved ? QStringLiteral("Review")
                                                       : QStringLiteral("Open Case"),
        card);
    openBtn->setObjectName(QStringLiteral("open_%1").arg(challenge.id()));
    openBtn->setEnabled(status != GameManager::ChallengeStatus::Locked);
    if (status == GameManager::ChallengeStatus::Unlocked) {
        openBtn->setProperty("accent", QStringLiteral("primary"));
    }
    m_openButtonsById.insert(challenge.id(), openBtn);

    const QString challengeId = challenge.id();
    connect(openBtn, &QPushButton::clicked, this, [this, challengeId]() {
        emit openChallengeRequested(challengeId);
    });

    layout->addLayout(infoLayout, 1);
    layout->addWidget(badge);
    layout->addWidget(openBtn);
    return card;
}
