#include "storage/GameHistoryManager.hpp"
#include "storage/GameSerializer.hpp"

#include <algorithm>

namespace chess::storage
{

GameHistoryManager::GameHistoryManager(FileStorage storage)
    : m_storage(std::move(storage))
{
}

const FileStorage& GameHistoryManager::getStorage() const
{
    return m_storage;
}

bool GameHistoryManager::recordCompletedGame(const Game& game, std::string& outError)
{
    if (!game.isGameOver())
    {
        outError = "Only completed games (checkmate, stalemate, or draw) can be recorded in history.";
        return false;
    }

    GameHistoryRecord record;
    record.formatVersion = GameSerializer::CURRENT_FORMAT_VERSION;
    record.gameId = game.getGameId();
    record.completedAt = FileStorage::getCurrentTimestamp();
    record.gameMode = game.getGameMode();
    record.difficulty = game.isSinglePlayer() ? game.getDifficulty() : std::nullopt;

    if (const auto winner = game.getWinner())
    {
        record.outcome = (*winner == PieceColor::White) ? MatchOutcome::WhiteWins
                                                        : MatchOutcome::BlackWins;
    }
    else
    {
        record.outcome = MatchOutcome::Draw;
    }

    record.finalStatus = game.getStatus();
    record.drawReason = game.getDrawReason();
    record.whiteScore = game.getPlayer1().getScore();
    record.blackScore = game.getPlayer2().getScore();
    record.player1Name = game.isSinglePlayer() ? "Player" : game.getPlayer1().getName();
    record.player2Name = game.isSinglePlayer() ? "Computer" : game.getPlayer2().getName();
    record.whiteCaptured = game.getPlayer1().getCapturedPieces();
    record.blackCaptured = game.getPlayer2().getCapturedPieces();
    record.moveHistory = game.getMoveHistory();
    record.totalMoves = static_cast<int>(record.moveHistory.size());

    return recordHistoryItem(record, outError);
}

bool GameHistoryManager::recordHistoryItem(const GameHistoryRecord& record, std::string& outError)
{
    if (record.gameId.empty())
    {
        outError = "History record must have a non-empty gameId.";
        return false;
    }

    if (record.finalStatus != GameStatus::Checkmate &&
        record.finalStatus != GameStatus::Stalemate &&
        record.finalStatus != GameStatus::Draw)
    {
        outError = "Aborted or unfinished matches cannot be stored as history records.";
        return false;
    }

    if (hasRecord(record.gameId))
    {
        outError = "Duplicate history record prevented for gameId: " + record.gameId;
        return false;
    }

    GameHistoryRecord toStore = record;
    toStore.formatVersion = GameSerializer::CURRENT_FORMAT_VERSION;
    if (toStore.completedAt.empty())
    {
        toStore.completedAt = FileStorage::getCurrentTimestamp();
    }

    const std::string jsonPayload = GameSerializer::serializeHistoryRecord(toStore);
    const std::filesystem::path recordPath = m_storage.getHistoryFilePath(toStore.gameId);
    if (!m_storage.writeFileSafe(recordPath, jsonPayload, outError))
    {
        return false;
    }

    m_recordedIds.insert(toStore.gameId);
    return true;
}

bool GameHistoryManager::listHistory(std::vector<GameHistoryRecord>& outRecords,
                                     std::vector<std::string>& outWarnings) const
{
    outRecords.clear();
    outWarnings.clear();

    std::string dirError;
    const std::vector<std::filesystem::path> files =
        m_storage.listJsonFiles(m_storage.getHistoryDirectory(), dirError);
    if (!dirError.empty())
    {
        outWarnings.push_back(dirError);
        return false;
    }

    std::unordered_set<std::string> seenGameIds;
    for (const std::filesystem::path& filePath : files)
    {
        std::string rawJson;
        std::string error;
        if (!m_storage.readFile(filePath, rawJson, error))
        {
            outWarnings.push_back(filePath.filename().string() + ": " + error);
            continue;
        }

        GameHistoryRecord record;
        if (!GameSerializer::deserializeHistoryRecord(rawJson, record, error))
        {
            outWarnings.push_back(filePath.filename().string() + ": " + error);
            continue;
        }

        if (!seenGameIds.insert(record.gameId).second)
        {
            outWarnings.push_back(filePath.filename().string() + ": Duplicate history ID ignored.");
            continue;
        }

        outRecords.push_back(std::move(record));
    }

    std::sort(outRecords.begin(), outRecords.end(),
              [](const GameHistoryRecord& a, const GameHistoryRecord& b)
              {
                  if (a.completedAt != b.completedAt)
                  {
                      return a.completedAt > b.completedAt;
                  }
                  return a.gameId > b.gameId;
              });

    return true;
}

bool GameHistoryManager::getRecord(const std::string& gameId,
                                   GameHistoryRecord& outRecord,
                                   std::string& outError) const
{
    if (gameId.empty())
    {
        outError = "Game ID cannot be empty.";
        return false;
    }

    const std::filesystem::path recordPath = m_storage.getHistoryFilePath(gameId);
    std::string rawJson;
    if (!m_storage.readFile(recordPath, rawJson, outError))
    {
        return false;
    }

    return GameSerializer::deserializeHistoryRecord(rawJson, outRecord, outError);
}

bool GameHistoryManager::hasRecord(const std::string& gameId) const
{
    if (gameId.empty())
    {
        return false;
    }
    if (m_recordedIds.find(gameId) != m_recordedIds.end())
    {
        return true;
    }
    return m_storage.fileExists(m_storage.getHistoryFilePath(gameId));
}

bool GameHistoryManager::deleteRecord(const std::string& gameId, std::string& outError)
{
    if (gameId.empty())
    {
        outError = "Game ID cannot be empty.";
        return false;
    }

    m_recordedIds.erase(gameId);
    return m_storage.deleteFile(m_storage.getHistoryFilePath(gameId), outError);
}

bool GameHistoryManager::clearAllHistory(std::string& outError)
{
    std::string listError;
    const std::vector<std::filesystem::path> files =
        m_storage.listJsonFiles(m_storage.getHistoryDirectory(), listError);
    if (!listError.empty())
    {
        outError = listError;
        return false;
    }

    for (const std::filesystem::path& filePath : files)
    {
        std::string deleteErr;
        if (!m_storage.deleteFile(filePath, deleteErr))
        {
            outError = deleteErr;
            return false;
        }
    }

    m_recordedIds.clear();
    outError.clear();
    return true;
}

} // namespace chess::storage
