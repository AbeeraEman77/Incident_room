#pragma once

#include <QMap>
#include <QString>
#include <QWidget>

#include "core/GameManager.h"

class QLabel;
class QPushButton;
class QVBoxLayout;

class CaseMapScreen : public QWidget
{
    Q_OBJECT

public:
    explicit CaseMapScreen(QWidget *parent = nullptr);

    void refresh(const GameManager &game);

    QString statusTextForChallenge(const QString &challengeId) const;
    QPushButton *openButtonForChallenge(const QString &challengeId) const;
    QPushButton *scoreboardButton() const;
    QPushButton *editorButton() const;
    QPushButton *switchPlayerButton() const;
    QLabel *playerSummaryLabel() const;
    QLabel *loadWarningLabel() const;

signals:
    void openChallengeRequested(const QString &challengeId);
    void scoreboardRequested();
    void editorRequested();
    void switchPlayerRequested();
    void toggleToolboxRequested();

private:
    void clearCards();
    QWidget *buildChallengeCard(const Challenge &challenge,
                                GameManager::ChallengeStatus status,
                                int availablePoints);

    QLabel *m_playerSummaryLabel = nullptr;
    QLabel *m_loadWarningLabel = nullptr;
    QPushButton *m_scoreboardButton = nullptr;
    QPushButton *m_editorButton = nullptr;
    QPushButton *m_switchPlayerButton = nullptr;
    QPushButton *m_toolboxButton = nullptr;
    QVBoxLayout *m_storyLayout = nullptr;
    QVBoxLayout *m_practiceLayout = nullptr;

    QMap<QString, QString> m_statusById;
    QMap<QString, QPushButton *> m_openButtonsById;
};
