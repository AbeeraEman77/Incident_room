#pragma once

#include <QMainWindow>
#include <QString>
#include <QStringList>

#include "core/DatabaseManager.h"
#include "core/GameManager.h"

class CaseMapScreen;
class ChallengeEditorScreen;
class ChallengeScreen;
class QAction;
class QSplitter;
class QStackedWidget;
class ScoreboardScreen;
class StartScreen;
class ToolboxPanel;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    MainWindow(const QString &dbPath,
               const QString &challengesOverrideDir,
               QWidget *parent = nullptr);

    bool isInitialized() const;
    QString initError() const;
    bool isDarkTheme() const;

    StartScreen *startScreen() const;
    CaseMapScreen *caseMapScreen() const;
    ChallengeScreen *challengeScreen() const;
    ScoreboardScreen *scoreboardScreen() const;
    ChallengeEditorScreen *challengeEditorScreen() const;
    ToolboxPanel *toolboxPanel() const;
    QWidget *activeScreen() const;
    GameManager *gameManager();

private slots:
    void handleCreatePlayer(const QString &name);
    void handleSelectPlayer(qint64 playerId);
    void handleRenamePlayer(qint64 playerId, const QString &newName);
    void handleDeletePlayer(qint64 playerId);
    void handleSwitchPlayer();
    void handleOpenChallenge(const QString &challengeId);
    void handleBackToCaseMap();
    void handleOpenScoreboard();
    void handleScoreboardBack();
    void handleOpenEditor();
    void handleChallengeSaved(const QString &challengeId);
    void handleOpenFileInToolbox(const QString &resolvedFilePath);
    void handleRevealHint(const QString &challengeId, int hintIndex);
    void handleSubmitFlag(const QString &challengeId, const QString &flagText);
    void handleToggleToolbox();

private:
    void init(const QString &dbPath, const QString &challengesOverrideDir);
    void reloadChallenges();
    void refreshStartPlayers();
    void applyTheme(bool darkTheme);
    void activateScreen(QWidget *screen);

    DatabaseManager m_db;
    GameManager *m_gameManager = nullptr;
    QStringList m_challengeDirectories;
    QString m_editorSaveDirectory;

    QSplitter *m_splitter = nullptr;
    QStackedWidget *m_stack = nullptr;
    StartScreen *m_startScreen = nullptr;
    CaseMapScreen *m_caseMapScreen = nullptr;
    ChallengeScreen *m_challengeScreen = nullptr;
    ScoreboardScreen *m_scoreboardScreen = nullptr;
    ChallengeEditorScreen *m_editorScreen = nullptr;
    ToolboxPanel *m_toolboxPanel = nullptr;
    QWidget *m_scoreboardReturnScreen = nullptr;
    QAction *m_themeAction = nullptr;
    bool m_darkTheme = true;

    bool m_initialized = false;
    QString m_initError;
};
