#pragma once

#include <QList>
#include <QPointer>
#include <QString>
#include <QWidget>

#include "core/Challenge.h"
#include "core/GameManager.h"

class QGroupBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTextBrowser;
class QTimer;
class QVBoxLayout;

class ChallengeScreen : public QWidget
{
    Q_OBJECT

public:
    explicit ChallengeScreen(QWidget *parent = nullptr);

    void displayChallenge(const GameManager &game, const QString &challengeId);
    void stopTimer();

    void showSubmitFeedback(const QString &message, bool isSuccess);

    QString currentChallengeId() const;
    QLineEdit *flagInput() const;
    QPushButton *submitButton() const;
    QPushButton *backButton() const;
    QListWidget *filesList() const;
    QPushButton *openFileButton() const;
    QLabel *feedbackLabel() const;
    QLabel *timerLabel() const;
    QLabel *pointsLabel() const;
    QGroupBox *explanationGroup() const;
    QList<QPushButton *> hintButtons() const;

signals:
    void backRequested();
    void openFileRequested(const QString &resolvedFilePath);
    void hintRevealRequested(const QString &challengeId, int hintIndex);
    void flagSubmitRequested(const QString &challengeId, const QString &flagText);
    void toggleToolboxRequested();

private slots:
    void onOpenSelectedFile();
    void onSubmitClicked();
    void updateTimerLabel();

private:
    void rebuildHintsUi(const Challenge &challenge,
                        int hintsUsed,
                        GameManager::ChallengeStatus status);

    QPointer<const GameManager> m_game;
    Challenge m_challenge;
    QTimer *m_timer = nullptr;

    QPushButton *m_backButton = nullptr;
    QPushButton *m_toolboxButton = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_pointsLabel = nullptr;
    QLabel *m_attemptsLabel = nullptr;
    QLabel *m_timerLabel = nullptr;

    QTextBrowser *m_storyBrowser = nullptr;
    QLabel *m_questionLabel = nullptr;
    QListWidget *m_filesList = nullptr;
    QPushButton *m_openFileButton = nullptr;

    QVBoxLayout *m_hintsLayout = nullptr;
    QList<QPushButton *> m_hintButtons;

    QLineEdit *m_flagInput = nullptr;
    QPushButton *m_submitButton = nullptr;
    QLabel *m_feedbackLabel = nullptr;

    QGroupBox *m_explanationGroup = nullptr;
    QTextBrowser *m_explanationBrowser = nullptr;
};
