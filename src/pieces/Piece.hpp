#pragma once

#include "engine/ChessTypes.hpp"
#include "engine/Position.hpp"

#include <memory>
#include <utility>
#include <vector>

namespace chess
{

class Board;

// Abstract base class for all chess pieces using polymorphic movement and attack behavior
class Piece
{
public:
    explicit Piece(PieceColor color);
    virtual ~Piece() = default;

    Piece(const Piece&) = default;
    Piece& operator=(const Piece&) = default;
    Piece(Piece&&) noexcept = default;
    Piece& operator=(Piece&&) noexcept = default;

    PieceColor getColor() const;
    bool hasMoved() const;
    void setMoved(bool moved = true);

    virtual PieceType getType() const = 0;
    virtual int getPointValue() const = 0;

    // Generates pseudo-legal movement destinations (never captures a King)
    virtual std::vector<Position> getPseudoLegalDestinations(const Position& from,
                                                             const Board& board) const = 0;

    // Generates squares threatened/attacked by this piece (distinct from movement for Pawns/Kings)
    virtual std::vector<Position> getAttackSquares(const Position& from,
                                                   const Board& board) const = 0;

    virtual std::unique_ptr<Piece> clone() const = 0;

protected:
    bool canMoveTo(const Position& target, const Board& board, bool allowKingTarget) const;

    void collectSlidingMoves(const Position& from,
                             const Board& board,
                             const std::vector<std::pair<int, int>>& directions,
                             bool allowKingTarget,
                             std::vector<Position>& outMoves) const;

    void collectOffsetMoves(const Position& from,
                            const Board& board,
                            const std::vector<std::pair<int, int>>& offsets,
                            bool allowKingTarget,
                            std::vector<Position>& outMoves) const;

    template <typename DerivedPiece>
    std::unique_ptr<Piece> cloneWithState() const
    {
        auto copy = std::make_unique<DerivedPiece>(m_color);
        copy->setMoved(m_hasMoved);
        return copy;
    }

private:
    PieceColor m_color;
    bool m_hasMoved = false;
};

} // namespace chess
