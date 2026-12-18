#pragma once

#include "engine/ChessTypes.hpp"
#include "engine/Position.hpp"

#include <optional>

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

} // namespace chess
