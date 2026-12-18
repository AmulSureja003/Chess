#pragma once

#include "engine/Board.hpp"
#include "engine/ChessTypes.hpp"
#include "engine/MoveValidator.hpp"

#include <optional>
#include <string>

namespace chess
{

// Encapsulates difficulty policies, piece point values, position identity, and game-end rules
class GameRules
{
public:
    bool isMoveHighlightingEnabled(GameMode mode, std::optional<Difficulty> difficulty) const;
    int getPiecePointValue(PieceType type) const;

    GameStatus evaluateStatus(const Board& board,
                              PieceColor activeColor,
                              const MoveValidator& validator) const;

    // Detects material-based provably dead positions (K vs K, K+N vs K, K+B(s) same-color)
    bool isDeadPosition(const Board& board) const;

    // Builds FIDE-compliant position key (board + turn + castling rights + legal en passant)
    std::string buildPositionKey(const Board& board,
                                 PieceColor activeColor,
                                 const MoveValidator& validator) const;
};

} // namespace chess
