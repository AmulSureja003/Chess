#pragma once

#include "engine/ChessTypes.hpp"
#include "engine/Move.hpp"

#include <optional>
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
    std::optional<Difficulty> difficulty;
    MatchOutcome outcome = MatchOutcome::Draw;
    GameStatus finalStatus = GameStatus::Draw;
    DrawReason drawReason = DrawReason::None;
    int whiteScore = 0;
    int blackScore = 0;
    std::string player1Name = "Player 1";
    std::string player2Name = "Player 2";
    std::vector<PieceType> whiteCaptured;
    std::vector<PieceType> blackCaptured;
    int totalMoves = 0;
    std::vector<MoveRecord> moveHistory;
};

} // namespace chess::storage
