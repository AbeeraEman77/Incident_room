#include "ui/ScoreboardScreen.h"

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QDateTime>
#include <QFont>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

ScoreboardScreen::ScoreboardScreen(QWidget *parent)
    : QWidget(parent)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(20, 16, 20, 16);
    rootLayout->setSpacing(12);

    auto *topBar = new QHBoxLayout();
    m_backButton = new QPushButton(QStringLiteral("Back"), this);
    m_backButton->setObjectName(QStringLiteral("scoreboardBackButton"));

    auto *titleLabel = new QLabel(QStringLiteral("Scoreboard"), this);
    titleLabel->setStyleSheet(QStringLiteral("font-size: 22px; font-weight: bold;"));

    m_refreshButton = new QPushButton(QStringLiteral("Refresh"), this);
    m_refreshButton->setObjectName(QStringLiteral("scoreboardRefreshButton"));

    topBar->addWidget(m_backButton);
    topBar->addSpacing(12);
    topBar->addWidget(titleLabel, 1);
    topBar->addWidget(m_refreshButton);
    rootLayout->addLayout(topBar);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setProperty("state", QStringLiteral("error"));
    m_errorLabel->setWordWrap(true);
    m_errorLabel->hide();
    rootLayout->addWidget(m_errorLabel);

    m_table = new QTableWidget(0, 6, this);
    m_table->setObjectName(QStringLiteral("scoreboardTable"));
    m_table->setHorizontalHeaderLabels({
        QStringLiteral("Rank"),
        QStringLiteral("Analyst"),
        QStringLiteral("Total Points"),
        QStringLiteral("Solved"),
        QStringLiteral("Latest Solve"),
        QStringLiteral("Created")
    });
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setColumnWidth(0, 60);
    m_table->setColumnWidth(1, 180);
    m_table->setColumnWidth(2, 100);
    m_table->setColumnWidth(3, 80);
    m_table->setColumnWidth(4, 160);
    rootLayout->addWidget(m_table, 1);

    connect(m_backButton, &QPushButton::clicked, this, &ScoreboardScreen::backRequested);
}

void ScoreboardScreen::refresh(const GameManager &game)
{
    QString err;
    const QList<DatabaseManager::ScoreboardEntry> entries = game.scoreboard(&err);
    if (!err.isEmpty()) {
        m_errorLabel->setText(err);
        m_errorLabel->show();
    } else {
        m_errorLabel->clear();
        m_errorLabel->hide();
    }

    const qint64 activePlayerId = game.hasCurrentPlayer() ? game.currentPlayer().id : -1;
    const bool isDark = palette().color(QPalette::Window).lightness() < 128;

    m_table->setRowCount(static_cast<int>(entries.size()));
    for (int i = 0; i < entries.size(); ++i) {
        const DatabaseManager::ScoreboardEntry &entry = entries.at(i);
        const QString latestStr = (entry.solvedCount > 0 && entry.latestSolvedAtMs > 0)
            ? QDateTime::fromMSecsSinceEpoch(entry.latestSolvedAtMs)
                  .toLocalTime()
                  .toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
            : QStringLiteral("-");
        const QString createdStr = QDateTime::fromMSecsSinceEpoch(entry.createdAtMs)
                                       .toLocalTime()
                                       .toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));

        auto *rankItem = new QTableWidgetItem(QString::number(i + 1));
        auto *nameItem = new QTableWidgetItem(entry.playerName);
        auto *ptsItem = new QTableWidgetItem(QString::number(entry.totalPoints));
        auto *solvedItem = new QTableWidgetItem(QString::number(entry.solvedCount));
        auto *latestItem = new QTableWidgetItem(latestStr);
        auto *createdItem = new QTableWidgetItem(createdStr);

        if (entry.playerId == activePlayerId) {
            QFont boldFont = nameItem->font();
            boldFont.setBold(true);
            const QBrush highlight(QColor(isDark ? QStringLiteral("#172554") : QStringLiteral("#DBEAFE")));
            const QBrush fg(QColor(isDark ? QStringLiteral("#E6EDF7") : QStringLiteral("#0F172A")));
            for (QTableWidgetItem *cell : {rankItem, nameItem, ptsItem, solvedItem, latestItem, createdItem}) {
                cell->setFont(boldFont);
                cell->setBackground(highlight);
                cell->setForeground(fg);
            }
        }

        m_table->setItem(i, 0, rankItem);
        m_table->setItem(i, 1, nameItem);
        m_table->setItem(i, 2, ptsItem);
        m_table->setItem(i, 3, solvedItem);
        m_table->setItem(i, 4, latestItem);
        m_table->setItem(i, 5, createdItem);
    }
}

int ScoreboardScreen::rowCount() const
{
    return m_table->rowCount();
}

QString ScoreboardScreen::playerNameAtRow(int row) const
{
    const QTableWidgetItem *item = m_table->item(row, 1);
    return item != nullptr ? item->text() : QString();
}

int ScoreboardScreen::pointsAtRow(int row) const
{
    const QTableWidgetItem *item = m_table->item(row, 2);
    return item != nullptr ? item->text().toInt() : 0;
}

QTableWidget *ScoreboardScreen::table() const
{
    return m_table;
}

QPushButton *ScoreboardScreen::backButton() const
{
    return m_backButton;
}

QPushButton *ScoreboardScreen::refreshButton() const
{
    return m_refreshButton;
}
