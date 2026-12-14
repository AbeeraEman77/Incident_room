#pragma once

#include <QWidget>

#include "core/GameManager.h"

class QLabel;
class QPushButton;
class QTableWidget;

class ScoreboardScreen : public QWidget
{
    Q_OBJECT

public:
    explicit ScoreboardScreen(QWidget *parent = nullptr);

    void refresh(const GameManager &game);

    int rowCount() const;
    QString playerNameAtRow(int row) const;
    int pointsAtRow(int row) const;
    QTableWidget *table() const;
    QPushButton *backButton() const;
    QPushButton *refreshButton() const;

signals:
    void backRequested();

private:
    QPushButton *m_backButton = nullptr;
    QPushButton *m_refreshButton = nullptr;
    QLabel *m_errorLabel = nullptr;
    QTableWidget *m_table = nullptr;
};
