#pragma once

#include <QString>
#include <QStringList>

class Challenge
{
public:
    enum class Type
    {
        Story,
        Practice
    };

    Challenge() = default;

    int schemaVersion() const;
    void setSchemaVersion(int schemaVersion);

    QString id() const;
    void setId(const QString &id);

    QString title() const;
    void setTitle(const QString &title);

    Type type() const;
    void setType(Type type);
    QString typeString() const;
    bool isStory() const;
    bool isPractice() const;

    int order() const;
    void setOrder(int order);

    QString story() const;
    void setStory(const QString &story);

    QString question() const;
    void setQuestion(const QString &question);

    QString flagFormat() const;
    void setFlagFormat(const QString &flagFormat);

    QString flagHash() const;
    void setFlagHash(const QString &flagHash);

    int points() const;
    void setPoints(int points);

    QStringList hints() const;
    void setHints(const QStringList &hints);

    QStringList files() const;
    void setFiles(const QStringList &files);

    QString explanation() const;
    void setExplanation(const QString &explanation);

    QString directoryPath() const;
    void setDirectoryPath(const QString &directoryPath);

    QString resolvedFilePath(const QString &relativePath) const;
    QStringList resolvedFilePaths() const;

private:
    int m_schemaVersion = 1;
    QString m_id;
    QString m_title;
    Type m_type = Type::Practice;
    int m_order = 0;
    QString m_story;
    QString m_question;
    QString m_flagFormat;
    QString m_flagHash;
    int m_points = 0;
    QStringList m_hints;
    QStringList m_files;
    QString m_explanation;
    QString m_directoryPath;
};
