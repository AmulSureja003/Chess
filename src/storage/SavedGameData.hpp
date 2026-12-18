#pragma once

#include "engine/ChessTypes.hpp"
#include "game/Game.hpp"

#include <optional>
#include <string>

namespace chess::storage
{

struct SavedGameSummary
{
    std::string gameId;
    int formatVersion = 2;
    std::string savedAt;
    GameMode gameMode = GameMode::Multiplayer;
    std::optional<Difficulty> difficulty;
    PieceColor currentTurn = PieceColor::White;
    GameStatus status = GameStatus::InProgress;
    int whiteScore = 0;
    int blackScore = 0;
    std::string player1Name = "Player 1";
    std::string player2Name = "Player 2";
    int completedMoves = 0;
    int fullMoveNumber = 1;
};

struct SavedGameData
{
    int formatVersion = 2;
    std::string savedAt;
    GameSnapshot snapshot;
};

} // namespace chess::storage
