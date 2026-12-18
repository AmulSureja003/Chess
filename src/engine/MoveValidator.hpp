#pragma once

#include "engine/Board.hpp"
#include "engine/ChessTypes.hpp"
#include "engine/Move.hpp"
#include "engine/Position.hpp"

#include <vector>

namespace chess
{

// Validates chess moves by simulating candidate moves on a deep-copied Board
class MoveValidator
{
public:
    bool isSquareAttacked(const Board& board,
                          const Position& target,
                          PieceColor attackerColor) const;

    int countAttackers(const Board& board,
                       const Position& target,
                       PieceColor attackerColor) const;

    bool isKingInCheck(const Board& board, PieceColor kingColor) const;
    bool isDoubleCheck(const Board& board, PieceColor kingColor) const;

    bool wouldLeaveKingInCheck(const Board& board,
                               const Position& from,
                               const Position& to,
                               PieceColor movingColor) const;

    std::vector<Move> getLegalMoves(const Board& board, const Position& from) const;
    std::vector<Move> getAllLegalMoves(const Board& board, PieceColor color) const;

    bool isLegalMove(const Board& board,
                     const Position& from,
                     const Position& to,
                     PieceColor activeColor) const;

    bool hasAnyLegalMoves(const Board& board, PieceColor color) const;
};

} // namespace chess
