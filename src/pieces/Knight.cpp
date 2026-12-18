#include "pieces/Knight.hpp"

namespace chess
{

namespace
{

const std::vector<std::pair<int, int>>& knightOffsets()
{
    static const std::vector<std::pair<int, int>> offsets = {
        {-2, -1}, {-2, 1}, {-1, -2}, {-1, 2},
        {1, -2},  {1, 2},  {2, -1},  {2, 1}
    };
    return offsets;
}

} // namespace

Knight::Knight(PieceColor color)
    : Piece(color)
{
}

PieceType Knight::getType() const
{
    return PieceType::Knight;
}

int Knight::getPointValue() const
{
    return 3;
}

std::vector<Position> Knight::getPseudoLegalDestinations(const Position& from,
                                                         const Board& board) const
{
    std::vector<Position> moves;
    moves.reserve(8);
    collectOffsetMoves(from, board, knightOffsets(), false, moves);
    return moves;
}

std::vector<Position> Knight::getAttackSquares(const Position& from, const Board& board) const
{
    std::vector<Position> attacks;
    attacks.reserve(8);
    collectOffsetMoves(from, board, knightOffsets(), true, attacks);
    return attacks;
}

std::unique_ptr<Piece> Knight::clone() const
{
    return cloneWithState<Knight>();
}

} // namespace chess
