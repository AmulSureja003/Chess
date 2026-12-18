#include "pieces/Pawn.hpp"
#include "engine/Board.hpp"

namespace chess
{

Pawn::Pawn(PieceColor color)
    : Piece(color)
{
}

PieceType Pawn::getType() const
{
    return PieceType::Pawn;
}

int Pawn::getPointValue() const
{
    return 1;
}

std::vector<Position> Pawn::getPseudoLegalDestinations(const Position& from,
                                                       const Board& board) const
{
    std::vector<Position> moves;
    if (!Board::isWithinBounds(from))
    {
        return moves;
    }
    moves.reserve(4);

    const int direction = (getColor() == PieceColor::White) ? -1 : 1;
    const int startRow = (getColor() == PieceColor::White) ? 6 : 1;

    // Single forward step if empty
    const Position oneStep{from.row + direction, from.col};
    if (Board::isWithinBounds(oneStep) && board.isEmpty(oneStep))
    {
        moves.push_back(oneStep);

        // Double forward step from starting rank if both squares are empty
        const Position twoStep{from.row + (2 * direction), from.col};
        if (from.row == startRow && Board::isWithinBounds(twoStep) && board.isEmpty(twoStep))
        {
            moves.push_back(twoStep);
        }
    }

    // Diagonal captures (standard capture or immediate en passant)
    const std::optional<Position> epTarget = board.getEnPassantTarget();
    for (int dCol : {-1, 1})
    {
        const Position diag{from.row + direction, from.col + dCol};
        if (!Board::isWithinBounds(diag))
        {
            continue;
        }

        if (board.isOpponentPiece(diag, getColor()))
        {
            const Piece* target = board.getPiece(diag);
            if (target != nullptr && target->getType() != PieceType::King)
            {
                moves.push_back(diag);
            }
        }
        else if (epTarget.has_value() && diag == *epTarget && board.isEmpty(diag))
        {
            const Position adjacent{from.row, diag.col};
            const Piece* adjPiece = board.getPiece(adjacent);
            if (adjPiece != nullptr &&
                adjPiece->getColor() != getColor() &&
                adjPiece->getType() == PieceType::Pawn)
            {
                moves.push_back(diag);
            }
        }
    }

    return moves;
}

std::vector<Position> Pawn::getAttackSquares(const Position& from, const Board& /*board*/) const
{
    std::vector<Position> attacks;
    if (!Board::isWithinBounds(from))
    {
        return attacks;
    }
    attacks.reserve(2);

    const int direction = (getColor() == PieceColor::White) ? -1 : 1;
    for (int dCol : {-1, 1})
    {
        const Position diag{from.row + direction, from.col + dCol};
        if (Board::isWithinBounds(diag))
        {
            attacks.push_back(diag);
        }
    }

    return attacks;
}

std::unique_ptr<Piece> Pawn::clone() const
{
    return cloneWithState<Pawn>();
}

} // namespace chess
