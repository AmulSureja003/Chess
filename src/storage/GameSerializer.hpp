#pragma once

#include "storage/GameHistoryRecord.hpp"
#include "storage/SavedGameData.hpp"

#include <string>

namespace chess::storage
{

// Serializes and validates versioned JSON payloads for saved games and match history
class GameSerializer
{
public:
    static constexpr int MIN_SUPPORTED_FORMAT_VERSION = 1;
    static constexpr int CURRENT_FORMAT_VERSION = 2;

    static std::string serializeSavedGame(const SavedGameData& data);
    static bool deserializeSavedGame(const std::string& jsonText,
                                     SavedGameData& outData,
                                     std::string& outError);

    static std::string serializeHistoryRecord(const GameHistoryRecord& record);
    static bool deserializeHistoryRecord(const std::string& jsonText,
                                         GameHistoryRecord& outRecord,
                                         std::string& outError);

    static std::string pieceTypeToString(PieceType type);
    static bool pieceTypeFromString(const std::string& text, PieceType& outType);

    static std::string pieceColorToString(PieceColor color);
    static bool pieceColorFromString(const std::string& text, PieceColor& outColor);

    static std::string gameModeToString(GameMode mode);
    static bool gameModeFromString(const std::string& text, GameMode& outMode);

    static std::string difficultyToString(Difficulty difficulty);
    static bool difficultyFromString(const std::string& text, Difficulty& outDifficulty);

    static std::string gameStatusToString(GameStatus status);
    static bool gameStatusFromString(const std::string& text, GameStatus& outStatus);

    static std::string gameStateToString(GameState state);
    static bool gameStateFromString(const std::string& text, GameState& outState);

    static std::string drawReasonToString(DrawReason reason);
    static bool drawReasonFromString(const std::string& text, DrawReason& outReason);

    static std::string matchOutcomeToString(MatchOutcome outcome);
    static bool matchOutcomeFromString(const std::string& text, MatchOutcome& outOutcome);
};

} // namespace chess::storage
