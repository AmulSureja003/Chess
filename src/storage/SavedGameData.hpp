#pragma once

#include "engine/ChessTypes.hpp"
#include "game/Game.hpp"

#include <string>

namespace chess::storage
{

struct SavedGameSummary
{
    std::string gameId;
    int formatVersion = 1;
    std::string savedAt;
    Difficulty difficulty = Difficulty::Medium;
    PieceColor currentTurn = PieceColor::White;
    GameStatus status = GameStatus::InProgress;
    int whiteScore = 0;
    int blackScore = 0;
    int completedMoves = 0;
    int fullMoveNumber = 1;
};

struct SavedGameData
{
    int formatVersion = 1;
    std::string savedAt;
    GameSnapshot snapshot;
};

} // namespace chess::storage
