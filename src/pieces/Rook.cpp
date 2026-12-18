#include "pieces/Rook.hpp"

namespace chess
{

namespace
{

const std::vector<std::pair<int, int>>& rookDirections()
{
    static const std::vector<std::pair<int, int>> directions = {
        {-1, 0}, {1, 0}, {0, -1}, {0, 1}
    };
    return directions;
}

} // namespace

Rook::Rook(PieceColor color)
    : Piece(color)
{
}

PieceType Rook::getType() const
{
    return PieceType::Rook;
}

int Rook::getPointValue() const
{
    return 5;
}

std::vector<Position> Rook::getPseudoLegalDestinations(const Position& from,
                                                       const Board& board) const
{
    std::vector<Position> moves;
    moves.reserve(14);
    collectSlidingMoves(from, board, rookDirections(), false, moves);
    return moves;
}

std::vector<Position> Rook::getAttackSquares(const Position& from, const Board& board) const
{
    std::vector<Position> attacks;
    attacks.reserve(14);
    collectSlidingMoves(from, board, rookDirections(), true, attacks);
    return attacks;
}

std::unique_ptr<Piece> Rook::clone() const
{
    return cloneWithState<Rook>();
}

} // namespace chess
