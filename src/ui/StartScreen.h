#pragma once

#include <QList>
#include <QWidget>

#include "core/DatabaseManager.h"

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

class StartScreen : public QWidget
{
    Q_OBJECT

public:
    explicit StartScreen(QWidget *parent = nullptr);

    void setPlayers(const QList<DatabaseManager::PlayerRecord> &players);
    void selectPlayerRowById(qint64 playerId);
    void showError(const QString &message);
    void clearError();

    QLineEdit *nameInput() const;
    QPushButton *createButton() const;
    QListWidget *playersList() const;
    QPushButton *selectButton() const;
    QPushButton *renameButton() const;
    QPushButton *deleteButton() const;
    QPushButton *scoreboardButton() const;
    QLabel *errorLabel() const;

signals:
    void createPlayerRequested(const QString &name);
    void selectPlayerRequested(qint64 playerId);
    void renamePlayerRequested(qint64 playerId, const QString &newName);
    void deletePlayerRequested(qint64 playerId);
    void scoreboardRequested();

private slots:
    void onCreateClicked();
    void onSelectClicked();
    void onRenameClicked();
    void onDeleteClicked();
    void onPlayerSelectionChanged();

private:
    QLineEdit *m_nameEdit = nullptr;
    QPushButton *m_createButton = nullptr;
    QListWidget *m_playersList = nullptr;
    QPushButton *m_selectButton = nullptr;
    QPushButton *m_renameButton = nullptr;
    QPushButton *m_deleteButton = nullptr;
    QPushButton *m_scoreboardButton = nullptr;
    QLabel *m_errorLabel = nullptr;
};
