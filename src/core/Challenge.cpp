#include "core/Challenge.h"

#include <QDir>

int Challenge::schemaVersion() const
{
    return m_schemaVersion;
}

void Challenge::setSchemaVersion(int schemaVersion)
{
    m_schemaVersion = schemaVersion;
}

QString Challenge::id() const
{
    return m_id;
}

void Challenge::setId(const QString &id)
{
    m_id = id;
}

QString Challenge::title() const
{
    return m_title;
}

void Challenge::setTitle(const QString &title)
{
    m_title = title;
}

Challenge::Type Challenge::type() const
{
    return m_type;
}

void Challenge::setType(Type type)
{
    m_type = type;
}

QString Challenge::typeString() const
{
    return m_type == Type::Story ? QStringLiteral("story") : QStringLiteral("practice");
}

bool Challenge::isStory() const
{
    return m_type == Type::Story;
}

bool Challenge::isPractice() const
{
    return m_type == Type::Practice;
}

int Challenge::order() const
{
    return m_order;
}

void Challenge::setOrder(int order)
{
    m_order = order;
}

QString Challenge::story() const
{
    return m_story;
}

void Challenge::setStory(const QString &story)
{
    m_story = story;
}

QString Challenge::question() const
{
    return m_question;
}

void Challenge::setQuestion(const QString &question)
{
    m_question = question;
}

QString Challenge::flagFormat() const
{
    return m_flagFormat;
}

void Challenge::setFlagFormat(const QString &flagFormat)
{
    m_flagFormat = flagFormat;
}

QString Challenge::flagHash() const
{
    return m_flagHash;
}

void Challenge::setFlagHash(const QString &flagHash)
{
    m_flagHash = flagHash;
}

int Challenge::points() const
{
    return m_points;
}

void Challenge::setPoints(int points)
{
    m_points = points;
}

QStringList Challenge::hints() const
{
    return m_hints;
}

void Challenge::setHints(const QStringList &hints)
{
    m_hints = hints;
}

QStringList Challenge::files() const
{
    return m_files;
}

void Challenge::setFiles(const QStringList &files)
{
    m_files = files;
}

QString Challenge::explanation() const
{
    return m_explanation;
}

void Challenge::setExplanation(const QString &explanation)
{
    m_explanation = explanation;
}

QString Challenge::directoryPath() const
{
    return m_directoryPath;
}

void Challenge::setDirectoryPath(const QString &directoryPath)
{
    m_directoryPath = directoryPath;
}

QString Challenge::resolvedFilePath(const QString &relativePath) const
{
    if (m_directoryPath.isEmpty()) {
        return relativePath;
    }
    return QDir(m_directoryPath).filePath(relativePath);
}

QStringList Challenge::resolvedFilePaths() const
{
    QStringList resolved;
    resolved.reserve(m_files.size());
    for (const QString &rel : m_files) {
        resolved.append(resolvedFilePath(rel));
    }
    return resolved;
}
