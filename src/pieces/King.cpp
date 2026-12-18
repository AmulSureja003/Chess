#include "pieces/King.hpp"

namespace chess
{

namespace
{

const std::vector<std::pair<int, int>>& kingOffsets()
{
    static const std::vector<std::pair<int, int>> offsets = {
        {-1, -1}, {-1, 0}, {-1, 1},
        {0, -1},           {0, 1},
        {1, -1},  {1, 0},  {1, 1}
    };
    return offsets;
}

} // namespace

King::King(PieceColor color)
    : Piece(color)
{
}

PieceType King::getType() const
{
    return PieceType::King;
}

int King::getPointValue() const
{
    return 0;
}

std::vector<Position> King::getPseudoLegalDestinations(const Position& from,
                                                       const Board& board) const
{
    std::vector<Position> moves;
    moves.reserve(8);
    collectOffsetMoves(from, board, kingOffsets(), false, moves);
    return moves;
}

std::vector<Position> King::getAttackSquares(const Position& from, const Board& board) const
{
    // King attacks strictly its 8 adjacent squares (never castling squares)
    std::vector<Position> attacks;
    attacks.reserve(8);
    collectOffsetMoves(from, board, kingOffsets(), true, attacks);
    return attacks;
}

std::unique_ptr<Piece> King::clone() const
{
    return cloneWithState<King>();
}

} // namespace chess
