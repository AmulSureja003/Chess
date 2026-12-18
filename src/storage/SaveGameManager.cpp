#include "storage/SaveGameManager.hpp"
#include "storage/GameSerializer.hpp"

#include <algorithm>
#include <unordered_set>

namespace chess::storage
{

SaveGameManager::SaveGameManager(FileStorage storage)
    : m_storage(std::move(storage))
{
}

const FileStorage& SaveGameManager::getStorage() const
{
    return m_storage;
}

bool SaveGameManager::saveGame(const Game& game, std::string& outError)
{
    if (!game.canSaveGame())
    {
        if (game.hasPendingPromotion())
        {
            outError = "Cannot save while a pawn promotion is unresolved.";
        }
        else if (game.isGameOver())
        {
            outError = "Completed games cannot be saved as unfinished matches.";
        }
        else
        {
            outError = "Current match state is not eligible to save.";
        }
        return false;
    }

    return saveSnapshot(game.exportSnapshot(), FileStorage::getCurrentTimestamp(), outError);
}

bool SaveGameManager::saveSnapshot(const GameSnapshot& snapshot,
                                   const std::string& savedAtTimestamp,
                                   std::string& outError)
{
    if (snapshot.gameId.empty())
    {
        outError = "Cannot save game without a valid gameId.";
        return false;
    }

    if (snapshot.state != GameState::Playing ||
        (snapshot.status != GameStatus::InProgress && snapshot.status != GameStatus::Check))
    {
        outError = "Only unfinished matches in progress can be saved.";
        return false;
    }

    SavedGameData data;
    data.formatVersion = GameSerializer::CURRENT_FORMAT_VERSION;
    data.savedAt = savedAtTimestamp.empty() ? FileStorage::getCurrentTimestamp() : savedAtTimestamp;
    data.snapshot = snapshot;

    const std::string jsonPayload = GameSerializer::serializeSavedGame(data);
    const std::filesystem::path savePath = m_storage.getSaveFilePath(snapshot.gameId);
    return m_storage.writeFileSafe(savePath, jsonPayload, outError);
}

bool SaveGameManager::listSavedGames(std::vector<SavedGameSummary>& outSummaries,
                                     std::vector<std::string>& outWarnings) const
{
    outSummaries.clear();
    outWarnings.clear();

    std::string dirError;
    const std::vector<std::filesystem::path> files =
        m_storage.listJsonFiles(m_storage.getSavesDirectory(), dirError);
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

        SavedGameData data;
        if (!GameSerializer::deserializeSavedGame(rawJson, data, error))
        {
            outWarnings.push_back(filePath.filename().string() + ": " + error);
            continue;
        }

        if (!seenGameIds.insert(data.snapshot.gameId).second)
        {
            outWarnings.push_back(filePath.filename().string() + ": Duplicate save ID ignored.");
            continue;
        }

        SavedGameSummary summary;
        summary.gameId = data.snapshot.gameId;
        summary.formatVersion = data.formatVersion;
        summary.savedAt = data.savedAt;
        summary.gameMode = data.snapshot.gameMode;
        summary.difficulty =
            (data.snapshot.gameMode == GameMode::SinglePlayer)
                ? data.snapshot.difficulty
                : std::nullopt;
        summary.currentTurn = data.snapshot.currentTurn;
        summary.status = data.snapshot.status;
        summary.whiteScore = data.snapshot.whiteScore;
        summary.blackScore = data.snapshot.blackScore;
        summary.player1Name = data.snapshot.player1Name;
        summary.player2Name = data.snapshot.player2Name;
        summary.completedMoves = static_cast<int>(data.snapshot.moveHistory.size());
        summary.fullMoveNumber = data.snapshot.fullMoveNumber;
        outSummaries.push_back(std::move(summary));
    }

    std::sort(outSummaries.begin(), outSummaries.end(),
              [](const SavedGameSummary& a, const SavedGameSummary& b)
              {
                  if (a.savedAt != b.savedAt)
                  {
                      return a.savedAt > b.savedAt;
                  }
                  return a.gameId > b.gameId;
              });

    return true;
}

bool SaveGameManager::loadGame(const std::string& gameId,
                               SavedGameData& outData,
                               std::string& outError) const
{
    if (gameId.empty())
    {
        outError = "Game ID cannot be empty.";
        return false;
    }

    const std::filesystem::path savePath = m_storage.getSaveFilePath(gameId);
    std::string rawJson;
    if (!m_storage.readFile(savePath, rawJson, outError))
    {
        return false;
    }

    return GameSerializer::deserializeSavedGame(rawJson, outData, outError);
}

bool SaveGameManager::deleteSavedGame(const std::string& gameId, std::string& outError) const
{
    if (gameId.empty())
    {
        outError = "Game ID cannot be empty.";
        return false;
    }
    return m_storage.deleteFile(m_storage.getSaveFilePath(gameId), outError);
}

bool SaveGameManager::hasSavedGame(const std::string& gameId) const
{
    if (gameId.empty())
    {
        return false;
    }
    return m_storage.fileExists(m_storage.getSaveFilePath(gameId));
}

} // namespace chess::storage
