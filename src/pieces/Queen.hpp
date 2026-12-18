#pragma once

#include "pieces/Piece.hpp"

namespace chess
{

class Queen : public Piece
{
public:
    explicit Queen(PieceColor color);

    PieceType getType() const override;
    int getPointValue() const override;
    std::vector<Position> getPseudoLegalDestinations(const Position& from,
                                                     const Board& board) const override;
    std::vector<Position> getAttackSquares(const Position& from,
                                           const Board& board) const override;
    std::unique_ptr<Piece> clone() const override;
};

} // namespace chess
