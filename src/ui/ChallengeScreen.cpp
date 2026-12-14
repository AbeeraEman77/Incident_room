#include "ui/ChallengeScreen.h"

#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QTextBrowser>
#include <QTimer>
#include <QVBoxLayout>

#include "core/ScoreManager.h"

namespace {

QString formatDurationSeconds(qint64 totalSeconds)
{
    const qint64 mins = totalSeconds / 60;
    const qint64 secs = totalSeconds % 60;
    return QStringLiteral("%1:%2")
        .arg(mins, 2, 10, QLatin1Char('0'))
        .arg(secs, 2, 10, QLatin1Char('0'));
}

} // namespace

ChallengeScreen::ChallengeScreen(QWidget *parent)
    : QWidget(parent)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &ChallengeScreen::updateTimerLabel);

    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(16, 12, 16, 12);
    rootLayout->setSpacing(10);

    auto *topBar = new QHBoxLayout();
    m_backButton = new QPushButton(QStringLiteral("Back to Case Map"), this);
    m_backButton->setObjectName(QStringLiteral("challengeBackButton"));
    m_titleLabel = new QLabel(this);
    m_titleLabel->setObjectName(QStringLiteral("challengeTitleLabel"));
    m_titleLabel->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: bold;"));
    m_pointsLabel = new QLabel(this);
    m_pointsLabel->setObjectName(QStringLiteral("challengePointsLabel"));
    m_attemptsLabel = new QLabel(this);
    m_attemptsLabel->setObjectName(QStringLiteral("challengeAttemptsLabel"));
    m_timerLabel = new QLabel(this);
    m_timerLabel->setObjectName(QStringLiteral("challengeTimerLabel"));
    m_toolboxButton = new QPushButton(QStringLiteral("Toggle Toolbox"), this);
    m_toolboxButton->setObjectName(QStringLiteral("challengeToolboxButton"));

    topBar->addWidget(m_backButton);
    topBar->addWidget(m_titleLabel, 1);
    topBar->addWidget(m_pointsLabel);
    topBar->addSpacing(10);
    topBar->addWidget(m_attemptsLabel);
    topBar->addSpacing(10);
    topBar->addWidget(m_timerLabel);
    topBar->addSpacing(10);
    topBar->addWidget(m_toolboxButton);
    rootLayout->addLayout(topBar);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    auto *body = new QWidget(scrollArea);
    auto *bodyLayout = new QVBoxLayout(body);
    bodyLayout->setSpacing(10);

    auto *storyGroup = new QGroupBox(QStringLiteral("Incident Briefing"), body);
    auto *storyLayout = new QVBoxLayout(storyGroup);
    m_storyBrowser = new QTextBrowser(storyGroup);
    m_storyBrowser->setObjectName(QStringLiteral("challengeStoryBrowser"));
    m_storyBrowser->setMaximumHeight(130);
    storyLayout->addWidget(m_storyBrowser);
    m_questionLabel = new QLabel(storyGroup);
    m_questionLabel->setObjectName(QStringLiteral("challengeQuestionLabel"));
    m_questionLabel->setWordWrap(true);
    m_questionLabel->setStyleSheet(QStringLiteral("font-weight: bold;"));
    storyLayout->addWidget(m_questionLabel);
    bodyLayout->addWidget(storyGroup);

    auto *filesGroup = new QGroupBox(QStringLiteral("Evidence Files"), body);
    auto *filesLayout = new QHBoxLayout(filesGroup);
    m_filesList = new QListWidget(filesGroup);
    m_filesList->setObjectName(QStringLiteral("challengeFilesList"));
    m_filesList->setMaximumHeight(90);
    m_openFileButton = new QPushButton(QStringLiteral("Open in Toolbox"), filesGroup);
    m_openFileButton->setObjectName(QStringLiteral("challengeOpenFileButton"));
    filesLayout->addWidget(m_filesList, 1);
    filesLayout->addWidget(m_openFileButton);
    bodyLayout->addWidget(filesGroup);

    auto *hintsGroup = new QGroupBox(QStringLiteral("Hints"), body);
    m_hintsLayout = new QVBoxLayout(hintsGroup);
    bodyLayout->addWidget(hintsGroup);

    auto *flagGroup = new QGroupBox(QStringLiteral("Submit Flag"), body);
    auto *flagOuter = new QVBoxLayout(flagGroup);
    auto *flagRow = new QHBoxLayout();
    m_flagInput = new QLineEdit(flagGroup);
    m_flagInput->setObjectName(QStringLiteral("challengeFlagInput"));
    m_submitButton = new QPushButton(QStringLiteral("Submit Flag"), flagGroup);
    m_submitButton->setObjectName(QStringLiteral("challengeSubmitButton"));
    m_submitButton->setProperty("accent", QStringLiteral("primary"));
    flagRow->addWidget(m_flagInput, 1);
    flagRow->addWidget(m_submitButton);
    flagOuter->addLayout(flagRow);
    m_feedbackLabel = new QLabel(flagGroup);
    m_feedbackLabel->setObjectName(QStringLiteral("challengeFeedbackLabel"));
    m_feedbackLabel->setWordWrap(true);
    flagOuter->addWidget(m_feedbackLabel);
    bodyLayout->addWidget(flagGroup);

    m_explanationGroup = new QGroupBox(QStringLiteral("Case Resolution & Prevention"), body);
    m_explanationGroup->setObjectName(QStringLiteral("challengeExplanationGroup"));
    auto *expLayout = new QVBoxLayout(m_explanationGroup);
    m_explanationBrowser = new QTextBrowser(m_explanationGroup);
    m_explanationBrowser->setMaximumHeight(130);
    expLayout->addWidget(m_explanationBrowser);
    m_explanationGroup->hide();
    bodyLayout->addWidget(m_explanationGroup);

    bodyLayout->addStretch(1);
    scrollArea->setWidget(body);
    rootLayout->addWidget(scrollArea, 1);

    connect(m_backButton, &QPushButton::clicked, this, [this]() {
        stopTimer();
        emit backRequested();
    });
    connect(m_toolboxButton, &QPushButton::clicked,
            this, &ChallengeScreen::toggleToolboxRequested);
    connect(m_openFileButton, &QPushButton::clicked,
            this, &ChallengeScreen::onOpenSelectedFile);
    connect(m_filesList, &QListWidget::itemDoubleClicked,
            this, [this](QListWidgetItem *) { onOpenSelectedFile(); });
    connect(m_submitButton, &QPushButton::clicked,
            this, &ChallengeScreen::onSubmitClicked);
    connect(m_flagInput, &QLineEdit::returnPressed,
            this, &ChallengeScreen::onSubmitClicked);
}

void ChallengeScreen::displayChallenge(const GameManager &game, const QString &challengeId)
{
    m_game = &game;
    const Challenge *ch = game.findChallenge(challengeId);
    if (ch == nullptr) {
        stopTimer();
        return;
    }

    const bool sameChallenge = (m_challenge.id() == challengeId);
    m_challenge = *ch;

    const GameManager::ChallengeStatus status = game.challengeStatus(challengeId);
    const int hintsUsed = game.hintsUsedForChallenge(challengeId);
    const int attempts = game.attemptsForChallenge(challengeId);
    const int availPts = game.availablePointsForChallenge(challengeId);

    m_titleLabel->setText(m_challenge.title());
    m_pointsLabel->setText(
        QStringLiteral("Points: %1 / %2").arg(availPts).arg(m_challenge.points()));
    m_attemptsLabel->setText(QStringLiteral("Attempts: %1").arg(attempts));

    m_storyBrowser->setPlainText(m_challenge.story());
    m_questionLabel->setText(
        QStringLiteral("Objective: %1  (Format: %2)")
            .arg(m_challenge.question(), m_challenge.flagFormat()));

    m_filesList->clear();
    for (const QString &rel : m_challenge.files()) {
        auto *item = new QListWidgetItem(rel, m_filesList);
        item->setData(Qt::UserRole, m_challenge.resolvedFilePath(rel));
    }
    if (m_filesList->count() > 0) {
        m_filesList->setCurrentRow(0);
    }
    m_openFileButton->setEnabled(m_filesList->count() > 0);

    m_flagInput->setPlaceholderText(m_challenge.flagFormat());
    if (!sameChallenge) {
        m_flagInput->clear();
        m_feedbackLabel->clear();
    }

    rebuildHintsUi(m_challenge, hintsUsed, status);

    if (status == GameManager::ChallengeStatus::Solved) {
        m_explanationBrowser->setPlainText(m_challenge.explanation());
        m_explanationGroup->show();
        m_timer->stop();
    } else {
        m_explanationBrowser->clear();
        m_explanationGroup->hide();
        m_timer->start();
    }

    updateTimerLabel();
}

void ChallengeScreen::stopTimer()
{
    if (m_timer != nullptr) {
        m_timer->stop();
    }
}

void ChallengeScreen::showSubmitFeedback(const QString &message, bool isSuccess)
{
    m_feedbackLabel->setText(message);
    m_feedbackLabel->setProperty("state", isSuccess ? QStringLiteral("success") : QStringLiteral("error"));
    m_feedbackLabel->style()->unpolish(m_feedbackLabel);
    m_feedbackLabel->style()->polish(m_feedbackLabel);
}

QString ChallengeScreen::currentChallengeId() const
{
    return m_challenge.id();
}

QLineEdit *ChallengeScreen::flagInput() const
{
    return m_flagInput;
}

QPushButton *ChallengeScreen::submitButton() const
{
    return m_submitButton;
}

QPushButton *ChallengeScreen::backButton() const
{
    return m_backButton;
}

QListWidget *ChallengeScreen::filesList() const
{
    return m_filesList;
}

QPushButton *ChallengeScreen::openFileButton() const
{
    return m_openFileButton;
}

QLabel *ChallengeScreen::feedbackLabel() const
{
    return m_feedbackLabel;
}

QLabel *ChallengeScreen::timerLabel() const
{
    return m_timerLabel;
}

QLabel *ChallengeScreen::pointsLabel() const
{
    return m_pointsLabel;
}

QGroupBox *ChallengeScreen::explanationGroup() const
{
    return m_explanationGroup;
}

QList<QPushButton *> ChallengeScreen::hintButtons() const
{
    return m_hintButtons;
}

void ChallengeScreen::onOpenSelectedFile()
{
    const QListWidgetItem *item = m_filesList->currentItem();
    if (item == nullptr) {
        return;
    }
    emit openFileRequested(item->data(Qt::UserRole).toString());
}

void ChallengeScreen::onSubmitClicked()
{
    emit flagSubmitRequested(m_challenge.id(), m_flagInput->text());
}

void ChallengeScreen::updateTimerLabel()
{
    if (m_game == nullptr || m_challenge.id().isEmpty()) {
        m_timerLabel->setText(QStringLiteral("Time: 00:00"));
        return;
    }
    const qint64 secs = m_game->elapsedSecondsForChallenge(m_challenge.id());
    m_timerLabel->setText(QStringLiteral("Time: %1").arg(formatDurationSeconds(secs)));
}

void ChallengeScreen::rebuildHintsUi(const Challenge &challenge,
                                     int hintsUsed,
                                     GameManager::ChallengeStatus status)
{
    m_hintButtons.clear();
    while (QLayoutItem *item = m_hintsLayout->takeAt(0)) {
        if (QWidget *w = item->widget()) {
            delete w;
        }
        delete item;
    }

    const QStringList hints = challenge.hints();
    if (hints.isEmpty()) {
        m_hintsLayout->addWidget(new QLabel(QStringLiteral("No hints available for this challenge."), this));
        return;
    }

    const int cost = ScoreManager::hintCost(challenge.points());
    const bool alreadySolved = (status == GameManager::ChallengeStatus::Solved);

    for (int i = 0; i < hints.size(); ++i) {
        const bool isRevealed = alreadySolved || (i < hintsUsed);
        if (isRevealed) {
            auto *hintLabel = new QLabel(
                QStringLiteral("Hint %1: %2").arg(i + 1).arg(hints.at(i)), this);
            hintLabel->setWordWrap(true);
            hintLabel->setProperty("hintCard", true);
            m_hintsLayout->addWidget(hintLabel);
        } else {
            auto *btn = new QPushButton(
                QStringLiteral("Reveal Hint %1 (-%2 pts)").arg(i + 1).arg(cost), this);
            btn->setObjectName(QStringLiteral("hintButton_%1").arg(i));
            btn->setEnabled(i == hintsUsed);
            const QString chId = challenge.id();
            connect(btn, &QPushButton::clicked, this, [this, chId, i, cost]() {
                const QMessageBox::StandardButton choice = QMessageBox::question(
                    this,
                    QStringLiteral("Confirm Hint"),
                    QStringLiteral("Reveal Hint %1? This will deduct %2 points from this challenge.")
                        .arg(i + 1)
                        .arg(cost));
                if (choice == QMessageBox::Yes) {
                    emit hintRevealRequested(chId, i);
                }
            });
            m_hintsLayout->addWidget(btn);
            m_hintButtons.append(btn);
        }
    }
}
