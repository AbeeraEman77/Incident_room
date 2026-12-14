#include "core/GameManager.h"

#include <algorithm>

#include <QDateTime>

#include "core/ChallengeLoader.h"
#include "core/FlagChecker.h"

namespace {

qint64 resolveNowMs(qint64 providedMs)
{
    return (providedMs > 0) ? providedMs : QDateTime::currentMSecsSinceEpoch();
}

} // namespace

GameManager::GameManager(DatabaseManager *db, QObject *parent)
    : QObject(parent)
    , m_db(db)
{
}

bool GameManager::loadChallenges(const QStringList &directories,
                                 bool ignoreMissingDirs,
                                 QStringList *loadErrors)
{
    const ChallengeLoader::LoadResult result =
        ChallengeLoader::loadFromDirectories(directories, ignoreMissingDirs);
    m_challenges = result.challenges;
    m_loadErrors = result.errors;
    if (loadErrors != nullptr) {
        *loadErrors = m_loadErrors;
    }
    return !m_challenges.isEmpty() || m_loadErrors.isEmpty();
}

bool GameManager::loadDefaultChallenges(const QString &overrideDir, QStringList *loadErrors)
{
    if (!overrideDir.trimmed().isEmpty()) {
        return loadChallenges({overrideDir}, false, loadErrors);
    }
    return loadChallenges(ChallengeLoader::defaultDirectories(), true, loadErrors);
}

void GameManager::setChallenges(const QList<Challenge> &challenges)
{
    m_challenges = challenges;
    std::sort(m_challenges.begin(), m_challenges.end(),
              [](const Challenge &a, const Challenge &b) {
                  if (a.type() != b.type()) {
                      return a.isStory();
                  }
                  if (a.order() != b.order()) {
                      return a.order() < b.order();
                  }
                  return a.id() < b.id();
              });
    m_loadErrors.clear();
}

QList<Challenge> GameManager::challenges() const
{
    return m_challenges;
}

QStringList GameManager::loadErrors() const
{
    return m_loadErrors;
}

const Challenge *GameManager::findChallenge(const QString &challengeId) const
{
    for (const Challenge &ch : m_challenges) {
        if (ch.id() == challengeId) {
            return &ch;
        }
    }
    return nullptr;
}

DatabaseManager::PlayerResult GameManager::createAndSelectPlayer(const QString &name,
                                                                 qint64 createdAtMs)
{
    if (m_db == nullptr || !m_db->isOpen()) {
        return {false, {}, QStringLiteral("Database is not open.")};
    }
    const DatabaseManager::PlayerResult res = m_db->createPlayer(name, createdAtMs);
    if (res.ok) {
        m_currentPlayer = res.player;
        emit playerChanged(m_currentPlayer.id);
    }
    return res;
}

DatabaseManager::PlayerResult GameManager::renamePlayer(qint64 playerId, const QString &newName)
{
    if (m_db == nullptr || !m_db->isOpen()) {
        return {false, {}, QStringLiteral("Database is not open.")};
    }
    const DatabaseManager::PlayerResult res = m_db->renamePlayer(playerId, newName);
    if (res.ok && m_currentPlayer.id == playerId) {
        m_currentPlayer = res.player;
        emit playerChanged(m_currentPlayer.id);
    }
    return res;
}

bool GameManager::deletePlayer(qint64 playerId, QString *errorMessage)
{
    if (m_db == nullptr || !m_db->isOpen()) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Database is not open.");
        }
        return false;
    }
    if (!m_db->deletePlayer(playerId, errorMessage)) {
        return false;
    }
    if (m_currentPlayer.id == playerId) {
        m_currentPlayer = DatabaseManager::PlayerRecord{};
        emit playerChanged(-1);
    }
    return true;
}

DatabaseManager::PlayerResult GameManager::selectPlayerById(qint64 playerId)
{
    if (m_db == nullptr || !m_db->isOpen()) {
        return {false, {}, QStringLiteral("Database is not open.")};
    }
    const DatabaseManager::PlayerResult res = m_db->getPlayerById(playerId);
    if (res.ok) {
        m_currentPlayer = res.player;
        emit playerChanged(m_currentPlayer.id);
    }
    return res;
}

DatabaseManager::PlayerResult GameManager::selectPlayerByName(const QString &name)
{
    if (m_db == nullptr || !m_db->isOpen()) {
        return {false, {}, QStringLiteral("Database is not open.")};
    }
    const DatabaseManager::PlayerResult res = m_db->getPlayerByName(name);
    if (res.ok) {
        m_currentPlayer = res.player;
        emit playerChanged(m_currentPlayer.id);
    }
    return res;
}

QList<DatabaseManager::PlayerRecord> GameManager::listPlayers(QString *errorMessage) const
{
    if (m_db == nullptr || !m_db->isOpen()) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Database is not open.");
        }
        return {};
    }
    return m_db->listPlayers(errorMessage);
}

bool GameManager::hasCurrentPlayer() const
{
    return m_currentPlayer.id > 0;
}

DatabaseManager::PlayerRecord GameManager::currentPlayer() const
{
    return m_currentPlayer;
}

bool GameManager::ensureReady(QString *errorMessage) const
{
    if (m_db == nullptr || !m_db->isOpen()) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Database is not open.");
        }
        return false;
    }
    if (!hasCurrentPlayer()) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("No active player selected.");
        }
        return false;
    }
    return true;
}

const Challenge *GameManager::findStoryChapterByOrder(int order) const
{
    for (const Challenge &ch : m_challenges) {
        if (ch.isStory() && ch.order() == order) {
            return &ch;
        }
    }
    return nullptr;
}

bool GameManager::isChallengeSolved(const QString &challengeId) const
{
    if (!hasCurrentPlayer() || m_db == nullptr || !m_db->isOpen()) {
        return false;
    }
    bool solved = false;
    if (!m_db->hasSolve(m_currentPlayer.id, challengeId, solved)) {
        return false;
    }
    return solved;
}

DatabaseManager::ProgressRecord GameManager::loadOrInitProgress(const QString &challengeId,
                                                                  bool *ok) const
{
    DatabaseManager::ProgressRecord rec;
    rec.playerId = m_currentPlayer.id;
    rec.challengeId = challengeId;
    rec.status = QStringLiteral("unlocked");
    rec.hintsUsed = 0;
    rec.attempts = 0;
    rec.startedAtMs = 0;

    bool found = false;
    const bool loaded = m_db->loadProgress(m_currentPlayer.id, challengeId, rec, found);
    if (ok != nullptr) {
        *ok = loaded;
    }
    return rec;
}

GameManager::ChallengeStatus GameManager::challengeStatus(const QString &challengeId) const
{
    const Challenge *ch = findChallenge(challengeId);
    if (ch == nullptr) {
        return ChallengeStatus::Locked;
    }

    if (hasCurrentPlayer() && isChallengeSolved(challengeId)) {
        return ChallengeStatus::Solved;
    }

    if (ch->isPractice()) {
        return ChallengeStatus::Unlocked;
    }

    // Story chapter 1 starts unlocked; chapter N > 1 unlocks only once chapter N - 1 is solved.
    if (ch->order() <= 1) {
        return ChallengeStatus::Unlocked;
    }

    if (!hasCurrentPlayer()) {
        return ChallengeStatus::Locked;
    }

    const Challenge *prevChapter = findStoryChapterByOrder(ch->order() - 1);
    if (prevChapter == nullptr) {
        return ChallengeStatus::Locked;
    }

    return isChallengeSolved(prevChapter->id()) ? ChallengeStatus::Unlocked
                                                : ChallengeStatus::Locked;
}

GameManager::OpenResult GameManager::openChallenge(const QString &challengeId, qint64 nowMs)
{
    QString err;
    if (!ensureReady(&err)) {
        return {false, {}, ChallengeStatus::Locked, 0, 0, 0, err};
    }

    const Challenge *ch = findChallenge(challengeId);
    if (ch == nullptr) {
        return {false, {}, ChallengeStatus::Locked, 0, 0, 0,
                QStringLiteral("Challenge '%1' was not found.").arg(challengeId)};
    }

    const ChallengeStatus status = challengeStatus(challengeId);
    if (status == ChallengeStatus::Locked) {
        return {false, *ch, status, 0, 0, 0,
                QStringLiteral("Challenge '%1' is locked. Solve the previous chapter first.")
                    .arg(ch->title())};
    }

    bool ok = false;
    DatabaseManager::ProgressRecord progress = loadOrInitProgress(challengeId, &ok);
    if (!ok) {
        return {false, *ch, status, 0, 0, 0, QStringLiteral("Failed to load challenge progress.")};
    }

    const qint64 timestamp = resolveNowMs(nowMs);
    if (progress.startedAtMs <= 0) {
        progress.startedAtMs = timestamp;
        if (status == ChallengeStatus::Solved) {
            progress.status = QStringLiteral("solved");
        } else {
            progress.status = QStringLiteral("unlocked");
        }
        if (!m_db->saveProgress(progress, &err)) {
            return {false, *ch, status, 0, 0, 0, err};
        }
        emit progressUpdated(challengeId);
    }

    const qint64 elapsed = elapsedSecondsForChallenge(challengeId, timestamp);
    return {true, *ch, status, progress.hintsUsed, progress.attempts, elapsed, QString()};
}

GameManager::HintResult GameManager::revealHint(const QString &challengeId, int hintIndex)
{
    QString err;
    if (!ensureReady(&err)) {
        return {false, false, {}, 0, 0, 0, err};
    }

    const Challenge *ch = findChallenge(challengeId);
    if (ch == nullptr) {
        return {false, false, {}, 0, 0, 0,
                QStringLiteral("Challenge '%1' was not found.").arg(challengeId)};
    }

    const ChallengeStatus status = challengeStatus(challengeId);
    if (status == ChallengeStatus::Locked) {
        return {false, false, {}, 0, 0, 0,
                QStringLiteral("Cannot reveal hints for a locked challenge.")};
    }

    const QStringList hints = ch->hints();
    if (hintIndex < 0 || hintIndex >= hints.size()) {
        return {false, false, {}, 0, 0, 0, QStringLiteral("Hint index out of range.")};
    }

    bool ok = false;
    DatabaseManager::ProgressRecord progress = loadOrInitProgress(challengeId, &ok);
    if (!ok) {
        return {false, false, {}, 0, 0, 0, QStringLiteral("Failed to load challenge progress.")};
    }

    const int cost = ScoreManager::hintCost(ch->points());

    // Already revealed hints (or hints viewed after solving) cost nothing.
    if (hintIndex < progress.hintsUsed || status == ChallengeStatus::Solved) {
        const int avail = ScoreManager::calculatePoints(ch->points(), progress.hintsUsed);
        return {true, false, hints.at(hintIndex), progress.hintsUsed, cost, avail, QString()};
    }

    if (hintIndex > progress.hintsUsed) {
        return {false, false, {}, progress.hintsUsed, cost,
                ScoreManager::calculatePoints(ch->points(), progress.hintsUsed),
                QStringLiteral("Please reveal earlier hints first.")};
    }

    progress.hintsUsed = hintIndex + 1;
    if (progress.startedAtMs <= 0) {
        progress.startedAtMs = resolveNowMs(0);
    }
    progress.status = QStringLiteral("unlocked");
    if (!m_db->saveProgress(progress, &err)) {
        return {false, false, {}, 0, 0, 0, err};
    }

    emit progressUpdated(challengeId);
    const int avail = ScoreManager::calculatePoints(ch->points(), progress.hintsUsed);
    return {true, true, hints.at(hintIndex), progress.hintsUsed, cost, avail, QString()};
}

GameManager::SubmitResult GameManager::submitFlag(const QString &challengeId,
                                                  const QString &submittedFlag,
                                                  qint64 nowMs)
{
    QString err;
    if (!ensureReady(&err)) {
        return {false, false, false, 0, 0, 0, err};
    }

    const Challenge *ch = findChallenge(challengeId);
    if (ch == nullptr) {
        return {false, false, false, 0, 0, 0,
                QStringLiteral("Challenge '%1' was not found.").arg(challengeId)};
    }

    const ChallengeStatus status = challengeStatus(challengeId);
    if (status == ChallengeStatus::Locked) {
        return {false, false, false, 0, 0, 0,
                QStringLiteral("Challenge '%1' is locked.").arg(ch->title())};
    }

    const FlagChecker::CheckResult check = FlagChecker::verifyFlag(submittedFlag, ch->flagHash());
    if (!check.validInput) {
        return {false, false, status == ChallengeStatus::Solved, 0,
                attemptsForChallenge(challengeId),
                elapsedSecondsForChallenge(challengeId, nowMs),
                check.errorMessage};
    }

    bool ok = false;
    DatabaseManager::ProgressRecord progress = loadOrInitProgress(challengeId, &ok);
    if (!ok) {
        return {false, false, false, 0, 0, 0, QStringLiteral("Failed to load challenge progress.")};
    }

    const qint64 timestamp = resolveNowMs(nowMs);
    if (progress.startedAtMs <= 0) {
        progress.startedAtMs = timestamp;
    }

    if (!check.matched) {
        if (status != ChallengeStatus::Solved) {
            progress.attempts += 1;
            progress.status = QStringLiteral("unlocked");
            if (!m_db->saveProgress(progress, &err)) {
                return {false, false, false, 0, progress.attempts, 0, err};
            }
            emit progressUpdated(challengeId);
        }
        return {true, false, status == ChallengeStatus::Solved, 0, progress.attempts,
                elapsedSecondsForChallenge(challengeId, timestamp),
                QStringLiteral("Incorrect flag. Try again.")};
    }

    if (status == ChallengeStatus::Solved) {
        return {true, true, true, 0, progress.attempts,
                elapsedSecondsForChallenge(challengeId, timestamp),
                QStringLiteral("Correct! Already solved — no additional points awarded.")};
    }

    progress.attempts += 1;
    progress.status = QStringLiteral("solved");
    if (!m_db->saveProgress(progress, &err)) {
        return {false, false, false, 0, progress.attempts, 0, err};
    }

    const ScoreManager::AwardResult award =
        m_scoreManager.awardSolve(*m_db, m_currentPlayer.id, *ch, progress.hintsUsed, timestamp);
    if (!award.ok) {
        return {false, false, award.alreadySolved, 0, progress.attempts, 0, award.errorMessage};
    }

    const qint64 elapsed = elapsedSecondsForChallenge(challengeId, timestamp);
    emit progressUpdated(challengeId);
    emit challengeSolved(challengeId, award.awardedPoints);

    return {true, true, false, award.awardedPoints, progress.attempts, elapsed,
            QStringLiteral("Correct! +%1 points awarded.").arg(award.awardedPoints)};
}

int GameManager::hintsUsedForChallenge(const QString &challengeId) const
{
    if (!hasCurrentPlayer() || m_db == nullptr || !m_db->isOpen()) {
        return 0;
    }
    DatabaseManager::ProgressRecord rec;
    bool found = false;
    if (!m_db->loadProgress(m_currentPlayer.id, challengeId, rec, found) || !found) {
        return 0;
    }
    return rec.hintsUsed;
}

int GameManager::attemptsForChallenge(const QString &challengeId) const
{
    if (!hasCurrentPlayer() || m_db == nullptr || !m_db->isOpen()) {
        return 0;
    }
    DatabaseManager::ProgressRecord rec;
    bool found = false;
    if (!m_db->loadProgress(m_currentPlayer.id, challengeId, rec, found) || !found) {
        return 0;
    }
    return rec.attempts;
}

int GameManager::availablePointsForChallenge(const QString &challengeId) const
{
    const Challenge *ch = findChallenge(challengeId);
    if (ch == nullptr) {
        return 0;
    }
    return ScoreManager::calculatePoints(ch->points(), hintsUsedForChallenge(challengeId));
}

qint64 GameManager::elapsedSecondsForChallenge(const QString &challengeId, qint64 nowMs) const
{
    if (!hasCurrentPlayer() || m_db == nullptr || !m_db->isOpen()) {
        return 0;
    }

    DatabaseManager::ProgressRecord prog;
    bool found = false;
    if (!m_db->loadProgress(m_currentPlayer.id, challengeId, prog, found) || !found
        || prog.startedAtMs <= 0) {
        return 0;
    }

    const QList<DatabaseManager::SolveRecord> solves = m_db->loadSolvesForPlayer(m_currentPlayer.id);
    for (const DatabaseManager::SolveRecord &solve : solves) {
        if (solve.challengeId == challengeId) {
            return qMax<qint64>(0, (solve.solvedAtMs - prog.startedAtMs) / 1000);
        }
    }

    return qMax<qint64>(0, (resolveNowMs(nowMs) - prog.startedAtMs) / 1000);
}

int GameManager::currentPlayerTotalPoints(QString *errorMessage) const
{
    if (!ensureReady(errorMessage)) {
        return 0;
    }
    return m_scoreManager.totalPointsForPlayer(*m_db, m_currentPlayer.id, errorMessage);
}

QList<DatabaseManager::ScoreboardEntry> GameManager::scoreboard(QString *errorMessage) const
{
    if (m_db == nullptr || !m_db->isOpen()) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Database is not open.");
        }
        return {};
    }
    return m_scoreManager.rankedScoreboard(*m_db, errorMessage);
}
