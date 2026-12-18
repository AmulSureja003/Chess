#pragma once

#include "engine/ChessTypes.hpp"
#include "engine/Position.hpp"

#include <array>
#include <memory>
#include <optional>

namespace chess
{

class Piece;

struct CastlingRights
{
    bool whiteKingside = false;
    bool whiteQueenside = false;
    bool blackKingside = false;
    bool blackQueenside = false;
};

// Owns an 8x8 grid of polymorphic pieces plus castling and en passant state
class Board
{
public:
    Board();
    ~Board();

    Board(const Board& other);
    Board& operator=(const Board& other);

    Board(Board&& other) noexcept;
    Board& operator=(Board&& other) noexcept;

    void clear();
    void reset();
    void setupStandardBoard();

    static bool isWithinBounds(const Position& pos);

    // Non-owning observer pointers; lifetime remains managed by Board
    const Piece* getPiece(const Position& pos) const;
    Piece* getPiece(const Position& pos);

    void setPiece(const Position& pos, std::unique_ptr<Piece> piece);
    std::unique_ptr<Piece> removePiece(const Position& pos);

    bool movePiece(const Position& from, const Position& to);
    bool promotePawn(const Position& pos, PieceType newType);

    bool isEmpty(const Position& pos) const;
    bool isFriendlyPiece(const Position& pos, PieceColor color) const;
    bool isOpponentPiece(const Position& pos, PieceColor color) const;

    bool canCastle(PieceColor color, bool kingside) const;
    void setCastlingRight(PieceColor color, bool kingside, bool allowed);
    CastlingRights getCastlingRights() const;
    void setCastlingRights(const CastlingRights& rights);

    static std::unique_ptr<Piece> createPiece(PieceType type,
                                              PieceColor color,
                                              bool hasMoved = false);

    std::optional<Position> getEnPassantTarget() const;
    void setEnPassantTarget(std::optional<Position> target);

    int getPieceCount(PieceColor color) const;
    int getTotalPieceCount() const;
    std::optional<Position> findKing(PieceColor color) const;

private:
    void revokeCastlingRightsForSquare(const Position& pos);

    std::array<std::array<std::unique_ptr<Piece>, BOARD_SIZE>, BOARD_SIZE> m_grid;
    CastlingRights m_castlingRights;
    std::optional<Position> m_enPassantTarget;
};

} // namespace chess
