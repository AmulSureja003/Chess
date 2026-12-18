#pragma once

#include "engine/ChessTypes.hpp"
#include "engine/Move.hpp"

#include <string>
#include <vector>

namespace chess::storage
{

enum class MatchOutcome
{
    WhiteWins,
    BlackWins,
    Draw
};

struct GameHistoryRecord
{
    int formatVersion = 2;
    std::string gameId;
    std::string completedAt;
    GameMode gameMode = GameMode::Multiplayer;
    Difficulty difficulty = Difficulty::Medium;
    MatchOutcome outcome = MatchOutcome::Draw;
    GameStatus finalStatus = GameStatus::Draw;
    DrawReason drawReason = DrawReason::None;
    int whiteScore = 0;
    int blackScore = 0;
    std::vector<PieceType> whiteCaptured;
    std::vector<PieceType> blackCaptured;
    int totalMoves = 0;
    std::vector<MoveRecord> moveHistory;
};

} // namespace chess::storage
