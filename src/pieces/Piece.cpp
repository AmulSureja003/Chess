#include "pieces/Piece.hpp"
#include "engine/Board.hpp"

namespace chess
{

Piece::Piece(PieceColor color)
    : m_color(color)
{
}

PieceColor Piece::getColor() const
{
    return m_color;
}

bool Piece::hasMoved() const
{
    return m_hasMoved;
}

void Piece::setMoved(bool moved)
{
    m_hasMoved = moved;
}

bool Piece::canMoveTo(const Position& target, const Board& board, bool allowKingTarget) const
{
    if (!Board::isWithinBounds(target) || board.isFriendlyPiece(target, m_color))
    {
        return false;
    }

    if (!allowKingTarget)
    {
        const Piece* occupant = board.getPiece(target);
        if (occupant != nullptr && occupant->getType() == PieceType::King)
        {
            return false;
        }
    }

    return true;
}

void Piece::collectSlidingMoves(const Position& from,
                                const Board& board,
                                const std::vector<std::pair<int, int>>& directions,
                                bool allowKingTarget,
                                std::vector<Position>& outMoves) const
{
    if (!Board::isWithinBounds(from))
    {
        return;
    }

    for (const auto& [dRow, dCol] : directions)
    {
        Position current{from.row + dRow, from.col + dCol};
        while (Board::isWithinBounds(current))
        {
            const Piece* occupant = board.getPiece(current);
            if (occupant == nullptr)
            {
                outMoves.push_back(current);
            }
            else
            {
                const bool isEnemy = occupant->getColor() != m_color;
                const bool isKing = occupant->getType() == PieceType::King;
                if (isEnemy && (allowKingTarget || !isKing))
                {
                    outMoves.push_back(current);
                }
                break;
            }

            current.row += dRow;
            current.col += dCol;
        }
    }
}

void Piece::collectOffsetMoves(const Position& from,
                               const Board& board,
                               const std::vector<std::pair<int, int>>& offsets,
                               bool allowKingTarget,
                               std::vector<Position>& outMoves) const
{
    if (!Board::isWithinBounds(from))
    {
        return;
    }

    for (const auto& [dRow, dCol] : offsets)
    {
        const Position target{from.row + dRow, from.col + dCol};
        if (canMoveTo(target, board, allowKingTarget))
        {
            outMoves.push_back(target);
        }
    }
}

} // namespace chess
