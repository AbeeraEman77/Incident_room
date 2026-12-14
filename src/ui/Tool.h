#pragma once

#include <QString>
#include <QWidget>

class Tool : public QWidget
{
    Q_OBJECT

public:
    explicit Tool(QWidget *parent = nullptr);
    ~Tool() override = default;

    virtual QString toolName() const = 0;
    virtual QString toolDescription() const = 0;
    virtual bool openFile(const QString &filePath, QString *errorMessage = nullptr) = 0;
    virtual void clearTool() = 0;
};
