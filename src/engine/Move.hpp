#pragma once

#include "engine/ChessTypes.hpp"
#include "engine/Position.hpp"

#include <optional>
#include <string>

namespace chess
{

// Represents a single chess move from origin to destination
struct Move
{
    Position from;
    Position to;
    bool isCapture = false;
    bool isCastling = false;
    bool isEnPassant = false;
    bool isPromotion = false;
    std::optional<PieceType> promotionType = std::nullopt;

    bool operator==(const Move& other) const;
    bool operator!=(const Move& other) const;
};

// Detailed record of a completed move for persistence and game history display
struct MoveRecord
{
    int fullMoveNumber = 1;
    PieceColor playerColor = PieceColor::White;
    PieceType pieceType = PieceType::Pawn;
    Position from;
    Position to;
    bool isCapture = false;
    std::optional<PieceType> capturedType = std::nullopt;
    bool isCastling = false;
    bool isEnPassant = false;
    std::optional<PieceType> promotionType = std::nullopt;
    bool givesCheck = false;
    bool givesCheckmate = false;
    std::string notation;
};

} // namespace chess
