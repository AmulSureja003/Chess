#include "pieces/Queen.hpp"

namespace chess
{

namespace
{

const std::vector<std::pair<int, int>>& queenDirections()
{
    static const std::vector<std::pair<int, int>> directions = {
        {-1, 0},  {1, 0},  {0, -1}, {0, 1},
        {-1, -1}, {-1, 1}, {1, -1}, {1, 1}
    };
    return directions;
}

} // namespace

Queen::Queen(PieceColor color)
    : Piece(color)
{
}

PieceType Queen::getType() const
{
    return PieceType::Queen;
}

int Queen::getPointValue() const
{
    return 9;
}

std::vector<Position> Queen::getPseudoLegalDestinations(const Position& from,
                                                        const Board& board) const
{
    std::vector<Position> moves;
    moves.reserve(27);
    collectSlidingMoves(from, board, queenDirections(), false, moves);
    return moves;
}

std::vector<Position> Queen::getAttackSquares(const Position& from, const Board& board) const
{
    std::vector<Position> attacks;
    attacks.reserve(27);
    collectSlidingMoves(from, board, queenDirections(), true, attacks);
    return attacks;
}

std::unique_ptr<Piece> Queen::clone() const
{
    return cloneWithState<Queen>();
}

} // namespace chess
