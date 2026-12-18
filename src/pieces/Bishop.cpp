#include "pieces/Bishop.hpp"

namespace chess
{

namespace
{

const std::vector<std::pair<int, int>>& bishopDirections()
{
    static const std::vector<std::pair<int, int>> directions = {
        {-1, -1}, {-1, 1}, {1, -1}, {1, 1}
    };
    return directions;
}

} // namespace

Bishop::Bishop(PieceColor color)
    : Piece(color)
{
}

PieceType Bishop::getType() const
{
    return PieceType::Bishop;
}

int Bishop::getPointValue() const
{
    return 3;
}

std::vector<Position> Bishop::getPseudoLegalDestinations(const Position& from,
                                                         const Board& board) const
{
    std::vector<Position> moves;
    moves.reserve(13);
    collectSlidingMoves(from, board, bishopDirections(), false, moves);
    return moves;
}

std::vector<Position> Bishop::getAttackSquares(const Position& from, const Board& board) const
{
    std::vector<Position> attacks;
    attacks.reserve(13);
    collectSlidingMoves(from, board, bishopDirections(), true, attacks);
    return attacks;
}

std::unique_ptr<Piece> Bishop::clone() const
{
    return cloneWithState<Bishop>();
}

} // namespace chess
