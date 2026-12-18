#pragma once

#include "game/Game.hpp"
#include "storage/FileStorage.hpp"
#include "storage/SavedGameData.hpp"

#include <string>
#include <vector>

namespace chess::storage
{

// Manages saving, listing, loading, and deleting unfinished games on local disk
class SaveGameManager
{
public:
    SaveGameManager() = default;
    explicit SaveGameManager(FileStorage storage);

    const FileStorage& getStorage() const;

    bool saveGame(const Game& game, std::string& outError);
    bool saveSnapshot(const GameSnapshot& snapshot,
                      const std::string& savedAtTimestamp,
                      std::string& outError);

    bool listSavedGames(std::vector<SavedGameSummary>& outSummaries,
                        std::vector<std::string>& outWarnings) const;
    bool loadGame(const std::string& gameId,
                  SavedGameData& outData,
                  std::string& outError) const;
    bool deleteSavedGame(const std::string& gameId, std::string& outError) const;
    bool hasSavedGame(const std::string& gameId) const;

private:
    FileStorage m_storage;
};

} // namespace chess::storage
