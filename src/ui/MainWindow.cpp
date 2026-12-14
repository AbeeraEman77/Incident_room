#include "ui/MainWindow.h"

#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QPalette>
#include <QPushButton>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QStyleFactory>
#include <QToolButton>

#include "core/AppInfo.h"
#include "core/ChallengeCreator.h"
#include "core/ChallengeLoader.h"
#include "ui/CaseMapScreen.h"
#include "ui/ChallengeEditorScreen.h"
#include "ui/ChallengeScreen.h"
#include "ui/LogViewer.h"
#include "ui/ScoreboardScreen.h"
#include "ui/StartScreen.h"
#include "ui/ToolboxPanel.h"

namespace {

QString buildThemeStyleSheet(bool dark)
{
    const QString bg = dark ? QStringLiteral("#0B0E14") : QStringLiteral("#F1F5F9");
    const QString surface = dark ? QStringLiteral("#111622") : QStringLiteral("#FFFFFF");
    const QString surfaceAlt = dark ? QStringLiteral("#161E2E") : QStringLiteral("#F8FAFC");
    const QString hoverSurface = dark ? QStringLiteral("#1C273B") : QStringLiteral("#E2E8F0");
    const QString border = dark ? QStringLiteral("#1E293B") : QStringLiteral("#CBD5E1");
    const QString borderHover = dark ? QStringLiteral("#3B82F6") : QStringLiteral("#2563EB");
    const QString text = dark ? QStringLiteral("#E6EDF7") : QStringLiteral("#0F172A");
    const QString muted = dark ? QStringLiteral("#8B9BB4") : QStringLiteral("#475569");
    const QString accent = QStringLiteral("#2563EB");
    const QString accentHover = dark ? QStringLiteral("#3B82F6") : QStringLiteral("#1D4ED8");
    const QString accentPressed = dark ? QStringLiteral("#1D4ED8") : QStringLiteral("#1E40AF");

    const QString okBg = dark ? QStringLiteral("#0F2922") : QStringLiteral("#DCFCE7");
    const QString okBorder = dark ? QStringLiteral("#166534") : QStringLiteral("#86EFAC");
    const QString okText = dark ? QStringLiteral("#4ADE80") : QStringLiteral("#15803D");

    const QString warnBg = dark ? QStringLiteral("#2D220F") : QStringLiteral("#FEF3C7");
    const QString warnBorder = dark ? QStringLiteral("#854D0E") : QStringLiteral("#FCD34D");
    const QString warnText = dark ? QStringLiteral("#FBBF24") : QStringLiteral("#92400E");

    const QString errBg = dark ? QStringLiteral("#2D1418") : QStringLiteral("#FEE2E2");
    const QString errBorder = dark ? QStringLiteral("#991B1B") : QStringLiteral("#FCA5A5");
    const QString errText = dark ? QStringLiteral("#F87171") : QStringLiteral("#B91C1C");

    const QString disabledBg = dark ? QStringLiteral("#0E131D") : QStringLiteral("#E2E8F0");
    const QString disabledText = dark ? QStringLiteral("#475569") : QStringLiteral("#94A3B8");

    return QStringLiteral(
        "QMainWindow, QDialog, QMessageBox { background-color: %1; color: %6; }"
        "QWidget { color: %6; }"
        "QScrollArea, QScrollArea > QWidget > QWidget { background-color: transparent; border: none; }"
        "QSplitter::handle { background-color: %4; width: 2px; }"
        "QSplitter::handle:hover { background-color: %5; }"
        "QStatusBar { background-color: %2; border-top: 1px solid %4; padding: 4px 10px; color: %7; }"
        "QStatusBar::item { border: none; }"

        "QGroupBox {"
        "  background-color: %2;"
        "  border: 1px solid %4;"
        "  border-radius: 10px;"
        "  margin-top: 10px;"
        "  padding: 18px 12px 10px 12px;"
        "  font-weight: bold;"
        "}"
        "QGroupBox::title {"
        "  subcontrol-origin: margin;"
        "  subcontrol-position: top left;"
        "  left: 12px;"
        "  top: 2px;"
        "  padding: 0 6px;"
        "  color: %7;"
        "  background-color: %1;"
        "}"

        "QFrame[card=\"true\"] {"
        "  background-color: %2;"
        "  border: 1px solid %4;"
        "  border-radius: 10px;"
        "}"
        "QFrame[card=\"true\"]:hover {"
        "  border-color: %5;"
        "  background-color: %3;"
        "}"

        "QPushButton, QToolButton {"
        "  background-color: %3;"
        "  color: %6;"
        "  border: 1px solid %4;"
        "  border-radius: 6px;"
        "  padding: 6px 12px;"
        "  font-weight: 600;"
        "}"
        "QPushButton:hover, QToolButton:hover {"
        "  background-color: %18;"
        "  border-color: %5;"
        "}"
        "QPushButton:pressed, QToolButton:pressed {"
        "  background-color: %2;"
        "  border-color: %8;"
        "}"
        "QPushButton:disabled, QToolButton:disabled {"
        "  background-color: %19;"
        "  color: %20;"
        "  border-color: %4;"
        "}"

        "QPushButton[accent=\"primary\"] {"
        "  background-color: %8;"
        "  color: #FFFFFF;"
        "  border: 1px solid %8;"
        "}"
        "QPushButton[accent=\"primary\"]:hover {"
        "  background-color: %9;"
        "  border-color: %9;"
        "}"
        "QPushButton[accent=\"primary\"]:pressed {"
        "  background-color: %10;"
        "  border-color: %10;"
        "}"
        "QPushButton[accent=\"primary\"]:disabled {"
        "  background-color: %19;"
        "  color: %20;"
        "  border-color: %4;"
        "}"

        "QPushButton[accent=\"danger\"] {"
        "  background-color: %15;"
        "  color: %17;"
        "  border: 1px solid %16;"
        "}"
        "QPushButton[accent=\"danger\"]:hover {"
        "  background-color: %16;"
        "  color: #FFFFFF;"
        "}"
        "QPushButton[accent=\"danger\"]:disabled {"
        "  background-color: %19;"
        "  color: %20;"
        "  border-color: %4;"
        "}"

        "QLineEdit, QPlainTextEdit, QTextBrowser, QComboBox, QSpinBox, QListWidget, QTableWidget {"
        "  background-color: %3;"
        "  color: %6;"
        "  border: 1px solid %4;"
        "  border-radius: 6px;"
        "  padding: 5px 8px;"
        "  selection-background-color: %8;"
        "  selection-color: #FFFFFF;"
        "}"
        "QLineEdit:focus, QPlainTextEdit:focus, QComboBox:focus, QSpinBox:focus, QListWidget:focus, QTableWidget:focus {"
        "  border: 1px solid %5;"
        "}"
        "QComboBox QAbstractItemView {"
        "  background-color: %2;"
        "  color: %6;"
        "  border: 1px solid %4;"
        "  selection-background-color: %8;"
        "}"

        "QListWidget::item { padding: 5px 8px; border-radius: 4px; }"
        "QListWidget::item:hover { background-color: %18; }"
        "QListWidget::item:selected { background-color: %8; color: #FFFFFF; }"

        "QTableWidget { gridline-color: %4; alternate-background-color: %2; padding: 0px; }"
        "QTableWidget::item { padding: 4px 6px; }"
        "QTableWidget::item:selected { background-color: %8; color: #FFFFFF; }"
        "QHeaderView::section {"
        "  background-color: %2;"
        "  color: %7;"
        "  border: none;"
        "  border-bottom: 1px solid %4;"
        "  border-right: 1px solid %4;"
        "  padding: 6px 8px;"
        "  font-weight: 600;"
        "}"

        "QTabWidget::pane {"
        "  background-color: %2;"
        "  border: 1px solid %4;"
        "  border-radius: 8px;"
        "  top: -1px;"
        "}"
        "QTabBar::tab {"
        "  background-color: %3;"
        "  color: %7;"
        "  border: 1px solid %4;"
        "  border-bottom: none;"
        "  border-top-left-radius: 6px;"
        "  border-top-right-radius: 6px;"
        "  padding: 6px 9px;"
        "  margin-right: 3px;"
        "  font-weight: 600;"
        "}"
        "QTabBar::tab:hover { background-color: %18; color: %6; }"
        "QTabBar::tab:selected { background-color: %2; color: %6; border-top: 2px solid %5; }"

        "QProgressBar {"
        "  background-color: %3;"
        "  border: 1px solid %4;"
        "  border-radius: 6px;"
        "  text-align: center;"
        "  color: %6;"
        "  min-height: 18px;"
        "}"
        "QProgressBar::chunk { background-color: %8; border-radius: 5px; }"

        "QScrollBar:vertical { background: %1; width: 10px; margin: 0; }"
        "QScrollBar::handle:vertical { background: %4; border-radius: 5px; min-height: 24px; }"
        "QScrollBar::handle:vertical:hover { background: %5; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
        "QScrollBar:horizontal { background: %1; height: 10px; margin: 0; }"
        "QScrollBar::handle:horizontal { background: %4; border-radius: 5px; min-width: 24px; }"
        "QScrollBar::handle:horizontal:hover { background: %5; }"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }"

        "QLabel[muted=\"true\"] { color: %7; }"
        "QLabel[state=\"error\"] { color: %17; font-weight: bold; }"
        "QLabel[state=\"success\"] { color: %13; font-weight: bold; }"
        "QLabel[state=\"warning\"] { color: %14; font-weight: bold; }"

        "QLabel[statusBadge=\"solved\"] {"
        "  background-color: %11; color: %13; border: 1px solid %12;"
        "  border-radius: 6px; padding: 3px 10px; font-weight: bold;"
        "}"
        "QLabel[statusBadge=\"unlocked\"] {"
        "  background-color: %21; color: %14; border: 1px solid %22;"
        "  border-radius: 6px; padding: 3px 10px; font-weight: bold;"
        "}"
        "QLabel[statusBadge=\"locked\"] {"
        "  background-color: %3; color: %7; border: 1px solid %4;"
        "  border-radius: 6px; padding: 3px 10px; font-weight: 600;"
        "}"
        "QLabel[banner=\"warning\"] {"
        "  background-color: %21; color: %14; border: 1px solid %22;"
        "  border-radius: 8px; padding: 8px 12px;"
        "}"
        "QLabel[hintCard=\"true\"] {"
        "  background-color: %3; color: %6; border: 1px solid %4;"
        "  border-radius: 6px; padding: 8px 10px;"
        "}"
        "QLabel[tableHeaderBar=\"true\"] {"
        "  background-color: %3; color: %7; border: 1px solid %4;"
        "  border-radius: 6px; padding: 6px 8px; font-weight: bold;"
        "}"
        "QLabel[previewFrame=\"true\"] {"
        "  background-color: %1; color: %7; border: 1px solid %4; border-radius: 8px;"
        "}"
        "QLabel[statusPill=\"online\"] {"
        "  background-color: %11; color: %13; border: 1px solid %12;"
        "  border-radius: 10px; padding: 2px 10px; font-weight: 600;"
        "}")
        .arg(bg,            // %1
             surface,       // %2
             surfaceAlt,    // %3
             border,        // %4
             borderHover,   // %5
             text,          // %6
             muted,         // %7
             accent,        // %8
             accentHover,   // %9
             accentPressed, // %10
             okBg,          // %11
             okBorder,      // %12
             okText,        // %13
             warnText,      // %14
             errBg,         // %15
             errBorder,     // %16
             errText,       // %17
             hoverSurface,  // %18
             disabledBg,    // %19
             disabledText,  // %20
             warnBg,        // %21
             warnBorder);   // %22
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    init(DatabaseManager::defaultDatabasePath(), QString());
}

MainWindow::MainWindow(const QString &dbPath,
                       const QString &challengesOverrideDir,
                       QWidget *parent)
    : QMainWindow(parent)
{
    init(dbPath, challengesOverrideDir);
}

void MainWindow::init(const QString &dbPath, const QString &challengesOverrideDir)
{
    setWindowTitle(AppInfo::appName());
    setMinimumSize(960, 620);
    resize(1220, 760);

    // Use Fusion so QPalette and QSS styles render consistently across Windows and offscreen platforms.
    if (QApplication::style() == nullptr
        || QApplication::style()->objectName().compare(QStringLiteral("fusion"), Qt::CaseInsensitive) != 0) {
        if (QStyle *fusion = QStyleFactory::create(QStringLiteral("Fusion"))) {
            QApplication::setStyle(fusion);
        }
    }

    auto *offlinePill = new QLabel(QStringLiteral("● Offline & Local-First"), this);
    offlinePill->setObjectName(QStringLiteral("offlineStatusPill"));
    offlinePill->setProperty("statusPill", QStringLiteral("online"));
    statusBar()->addWidget(offlinePill);

    m_themeAction = new QAction(QStringLiteral("☀ Light mode"), this);
    m_themeAction->setObjectName(QStringLiteral("themeToggleAction"));
    m_themeAction->setToolTip(QStringLiteral("Switch between dark and light appearance"));
    auto *themeButton = new QToolButton(this);
    themeButton->setObjectName(QStringLiteral("themeToggleButton"));
    themeButton->setDefaultAction(m_themeAction);
    statusBar()->addPermanentWidget(themeButton);
    connect(m_themeAction, &QAction::triggered, this, [this]() {
        applyTheme(!m_darkTheme);
    });

    m_gameManager = new GameManager(&m_db, this);

    m_splitter = new QSplitter(Qt::Horizontal, this);
    m_stack = new QStackedWidget(m_splitter);
    m_startScreen = new StartScreen(m_stack);
    m_caseMapScreen = new CaseMapScreen(m_stack);
    m_challengeScreen = new ChallengeScreen(m_stack);
    m_scoreboardScreen = new ScoreboardScreen(m_stack);
    m_editorScreen = new ChallengeEditorScreen(m_stack);

    m_stack->addWidget(m_startScreen);
    m_stack->addWidget(m_caseMapScreen);
    m_stack->addWidget(m_challengeScreen);
    m_stack->addWidget(m_scoreboardScreen);
    m_stack->addWidget(m_editorScreen);
    m_scoreboardReturnScreen = m_startScreen;

    m_toolboxPanel = new ToolboxPanel(m_splitter);
    m_toolboxPanel->hide();

    m_splitter->addWidget(m_stack);
    m_splitter->addWidget(m_toolboxPanel);
    m_splitter->setStretchFactor(0, 3);
    m_splitter->setStretchFactor(1, 2);
    setCentralWidget(m_splitter);
    applyTheme(true);

    connect(m_startScreen, &StartScreen::createPlayerRequested,
            this, &MainWindow::handleCreatePlayer);
    connect(m_startScreen, &StartScreen::selectPlayerRequested,
            this, &MainWindow::handleSelectPlayer);
    connect(m_startScreen, &StartScreen::renamePlayerRequested,
            this, &MainWindow::handleRenamePlayer);
    connect(m_startScreen, &StartScreen::deletePlayerRequested,
            this, &MainWindow::handleDeletePlayer);
    connect(m_startScreen, &StartScreen::scoreboardRequested,
            this, &MainWindow::handleOpenScoreboard);

    connect(m_caseMapScreen, &CaseMapScreen::openChallengeRequested,
            this, &MainWindow::handleOpenChallenge);
    connect(m_caseMapScreen, &CaseMapScreen::scoreboardRequested,
            this, &MainWindow::handleOpenScoreboard);
    connect(m_caseMapScreen, &CaseMapScreen::editorRequested,
            this, &MainWindow::handleOpenEditor);
    connect(m_caseMapScreen, &CaseMapScreen::switchPlayerRequested,
            this, &MainWindow::handleSwitchPlayer);
    connect(m_caseMapScreen, &CaseMapScreen::toggleToolboxRequested,
            this, &MainWindow::handleToggleToolbox);

    connect(m_scoreboardScreen, &ScoreboardScreen::backRequested,
            this, &MainWindow::handleScoreboardBack);
    connect(m_scoreboardScreen->refreshButton(), &QPushButton::clicked,
            this, [this]() { m_scoreboardScreen->refresh(*m_gameManager); });

    connect(m_editorScreen, &ChallengeEditorScreen::backRequested,
            this, &MainWindow::handleBackToCaseMap);
    connect(m_editorScreen, &ChallengeEditorScreen::challengeSaved,
            this, &MainWindow::handleChallengeSaved);

    connect(m_challengeScreen, &ChallengeScreen::backRequested,
            this, &MainWindow::handleBackToCaseMap);
    connect(m_challengeScreen, &ChallengeScreen::openFileRequested,
            this, &MainWindow::handleOpenFileInToolbox);
    connect(m_challengeScreen, &ChallengeScreen::hintRevealRequested,
            this, &MainWindow::handleRevealHint);
    connect(m_challengeScreen, &ChallengeScreen::flagSubmitRequested,
            this, &MainWindow::handleSubmitFlag);
    connect(m_challengeScreen, &ChallengeScreen::toggleToolboxRequested,
            this, &MainWindow::handleToggleToolbox);
    connect(m_toolboxPanel, &ToolboxPanel::closeRequested,
            m_toolboxPanel, &QWidget::hide);

    QString dbError;
    if (!m_db.open(dbPath, &dbError)) {
        m_initialized = false;
        m_initError = dbError;
        m_startScreen->showError(dbError);
        return;
    }

    if (!challengesOverrideDir.trimmed().isEmpty()) {
        m_challengeDirectories = {challengesOverrideDir};
        m_editorSaveDirectory = challengesOverrideDir;
    } else {
        m_challengeDirectories = ChallengeLoader::defaultDirectories();
        m_editorSaveDirectory = ChallengeCreator::defaultCustomChallengesDir();
    }
    m_editorScreen->setSaveRootDirectory(m_editorSaveDirectory);
    reloadChallenges();

    m_initialized = true;
    refreshStartPlayers();
    m_stack->setCurrentWidget(m_startScreen);
}

void MainWindow::applyTheme(bool darkTheme)
{
    m_darkTheme = darkTheme;
    if (m_themeAction != nullptr) {
        m_themeAction->setText(darkTheme ? QStringLiteral("☀ Light mode")
                                         : QStringLiteral("☾ Dark mode"));
    }

    const QColor background(darkTheme ? QStringLiteral("#0B0E14") : QStringLiteral("#F1F5F9"));
    const QColor surface(darkTheme ? QStringLiteral("#111622") : QStringLiteral("#FFFFFF"));
    const QColor surfaceAlt(darkTheme ? QStringLiteral("#161E2E") : QStringLiteral("#F8FAFC"));
    const QColor text(darkTheme ? QStringLiteral("#E6EDF7") : QStringLiteral("#0F172A"));
    const QColor muted(darkTheme ? QStringLiteral("#8B9BB4") : QStringLiteral("#475569"));
    QPalette themePalette = palette();
    themePalette.setColor(QPalette::Window, background);
    themePalette.setColor(QPalette::Base, surfaceAlt);
    themePalette.setColor(QPalette::AlternateBase, surface);
    themePalette.setColor(QPalette::Button, surfaceAlt);
    themePalette.setColor(QPalette::WindowText, text);
    themePalette.setColor(QPalette::Text, text);
    themePalette.setColor(QPalette::ButtonText, text);
    themePalette.setColor(QPalette::PlaceholderText, muted);
    themePalette.setColor(QPalette::Highlight, QColor(QStringLiteral("#2563EB")));
    themePalette.setColor(QPalette::HighlightedText, QColor(Qt::white));
    setPalette(themePalette);
    setStyleSheet(buildThemeStyleSheet(darkTheme));

    if (m_toolboxPanel != nullptr && m_toolboxPanel->logViewer() != nullptr) {
        m_toolboxPanel->logViewer()->refreshStatusColors();
    }
    if (m_scoreboardScreen != nullptr && m_gameManager != nullptr && m_db.isOpen()) {
        m_scoreboardScreen->refresh(*m_gameManager);
    }
}

bool MainWindow::isDarkTheme() const
{
    return m_darkTheme;
}

void MainWindow::reloadChallenges()
{
    m_gameManager->loadChallenges(m_challengeDirectories, true);
}

bool MainWindow::isInitialized() const
{
    return m_initialized;
}

QString MainWindow::initError() const
{
    return m_initError;
}

StartScreen *MainWindow::startScreen() const
{
    return m_startScreen;
}

CaseMapScreen *MainWindow::caseMapScreen() const
{
    return m_caseMapScreen;
}

ChallengeScreen *MainWindow::challengeScreen() const
{
    return m_challengeScreen;
}

ScoreboardScreen *MainWindow::scoreboardScreen() const
{
    return m_scoreboardScreen;
}

ChallengeEditorScreen *MainWindow::challengeEditorScreen() const
{
    return m_editorScreen;
}

ToolboxPanel *MainWindow::toolboxPanel() const
{
    return m_toolboxPanel;
}

QWidget *MainWindow::activeScreen() const
{
    return m_stack->currentWidget();
}

GameManager *MainWindow::gameManager()
{
    return m_gameManager;
}

void MainWindow::refreshStartPlayers()
{
    QString err;
    const QList<DatabaseManager::PlayerRecord> players = m_gameManager->listPlayers(&err);
    m_startScreen->setPlayers(players);
    if (!err.isEmpty()) {
        m_startScreen->showError(err);
    }
}

void MainWindow::handleCreatePlayer(const QString &name)
{
    const DatabaseManager::PlayerResult res = m_gameManager->createAndSelectPlayer(name);
    if (!res.ok) {
        m_startScreen->showError(res.errorMessage);
        return;
    }
    m_caseMapScreen->refresh(*m_gameManager);
    activateScreen(m_caseMapScreen);
}

void MainWindow::handleSelectPlayer(qint64 playerId)
{
    const DatabaseManager::PlayerResult res = m_gameManager->selectPlayerById(playerId);
    if (!res.ok) {
        m_startScreen->showError(res.errorMessage);
        return;
    }
    m_caseMapScreen->refresh(*m_gameManager);
    activateScreen(m_caseMapScreen);
}

void MainWindow::handleRenamePlayer(qint64 playerId, const QString &newName)
{
    const DatabaseManager::PlayerResult res = m_gameManager->renamePlayer(playerId, newName);
    if (!res.ok) {
        m_startScreen->showError(res.errorMessage);
        return;
    }
    m_startScreen->clearError();
    refreshStartPlayers();
    m_startScreen->selectPlayerRowById(playerId);
}

void MainWindow::handleDeletePlayer(qint64 playerId)
{
    QString err;
    if (!m_gameManager->deletePlayer(playerId, &err)) {
        m_startScreen->showError(err);
        return;
    }
    m_startScreen->clearError();
    refreshStartPlayers();
}

void MainWindow::handleSwitchPlayer()
{
    m_challengeScreen->stopTimer();
    m_toolboxPanel->hide();
    refreshStartPlayers();
    m_startScreen->clearError();
    activateScreen(m_startScreen);
}

void MainWindow::handleOpenChallenge(const QString &challengeId)
{
    const GameManager::OpenResult res = m_gameManager->openChallenge(challengeId);
    if (!res.ok) {
        m_caseMapScreen->refresh(*m_gameManager);
        return;
    }
    m_challengeScreen->displayChallenge(*m_gameManager, challengeId);
    activateScreen(m_challengeScreen);
}

void MainWindow::handleBackToCaseMap()
{
    m_challengeScreen->stopTimer();
    m_caseMapScreen->refresh(*m_gameManager);
    activateScreen(m_caseMapScreen);
}

void MainWindow::handleOpenScoreboard()
{
    if (m_stack->currentWidget() != m_scoreboardScreen) {
        m_scoreboardReturnScreen = m_stack->currentWidget();
    }
    m_scoreboardScreen->refresh(*m_gameManager);
    activateScreen(m_scoreboardScreen);
}

void MainWindow::handleScoreboardBack()
{
    if (m_scoreboardReturnScreen == m_caseMapScreen && m_gameManager->hasCurrentPlayer()) {
        m_caseMapScreen->refresh(*m_gameManager);
        activateScreen(m_caseMapScreen);
    } else {
        refreshStartPlayers();
        activateScreen(m_startScreen);
    }
}

void MainWindow::handleOpenEditor()
{
    QSet<QString> ids;
    const QList<Challenge> all = m_gameManager->challenges();
    for (const Challenge &ch : all) {
        ids.insert(ch.id());
    }
    m_editorScreen->clearForm();
    m_editorScreen->setExistingIds(ids);
    m_editorScreen->setSaveRootDirectory(m_editorSaveDirectory);
    activateScreen(m_editorScreen);
}

void MainWindow::activateScreen(QWidget *screen)
{
    m_stack->setCurrentWidget(screen);
    if (isVisible()) {
        // Flush deferred QScrollArea/QSS layout events so newly populated child controls are positioned immediately.
        QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    }
}

void MainWindow::handleChallengeSaved(const QString &challengeId)
{
    Q_UNUSED(challengeId);
    reloadChallenges();
    m_caseMapScreen->refresh(*m_gameManager);
}

void MainWindow::handleOpenFileInToolbox(const QString &resolvedFilePath)
{
    m_toolboxPanel->show();
    m_toolboxPanel->openFileInAppropriateTool(resolvedFilePath);
}

void MainWindow::handleRevealHint(const QString &challengeId, int hintIndex)
{
    const GameManager::HintResult res = m_gameManager->revealHint(challengeId, hintIndex);
    if (!res.ok) {
        m_challengeScreen->showSubmitFeedback(res.errorMessage, false);
        return;
    }
    m_challengeScreen->displayChallenge(*m_gameManager, challengeId);
}

void MainWindow::handleSubmitFlag(const QString &challengeId, const QString &flagText)
{
    const GameManager::SubmitResult res = m_gameManager->submitFlag(challengeId, flagText);
    m_challengeScreen->displayChallenge(*m_gameManager, challengeId);
    m_challengeScreen->showSubmitFeedback(res.message, res.ok && res.correct);
}

void MainWindow::handleToggleToolbox()
{
    m_toolboxPanel->setVisible(!m_toolboxPanel->isVisible());
}
