#pragma once

#include "game/Game.hpp"
#include "storage/FileStorage.hpp"
#include "storage/GameHistoryRecord.hpp"

#include <string>
#include <unordered_set>
#include <vector>

namespace chess::storage
{

// Records, queries, and deletes completed match records while preventing duplicates
class GameHistoryManager
{
public:
    GameHistoryManager() = default;
    explicit GameHistoryManager(FileStorage storage);

    const FileStorage& getStorage() const;

    bool recordCompletedGame(const Game& game, std::string& outError);
    bool recordHistoryItem(const GameHistoryRecord& record, std::string& outError);

    bool listHistory(std::vector<GameHistoryRecord>& outRecords,
                     std::vector<std::string>& outWarnings) const;
    bool getRecord(const std::string& gameId,
                   GameHistoryRecord& outRecord,
                   std::string& outError) const;
    bool hasRecord(const std::string& gameId) const;
    bool deleteRecord(const std::string& gameId, std::string& outError);
    bool clearAllHistory(std::string& outError);

private:
    FileStorage m_storage;
    std::unordered_set<std::string> m_recordedIds;
};

} // namespace chess::storage
