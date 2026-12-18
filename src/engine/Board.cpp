#include "engine/Board.hpp"

#include "pieces/Bishop.hpp"
#include "pieces/King.hpp"
#include "pieces/Knight.hpp"
#include "pieces/Pawn.hpp"
#include "pieces/Piece.hpp"
#include "pieces/Queen.hpp"
#include "pieces/Rook.hpp"

#include <cmath>
#include <utility>

namespace chess
{

Board::Board() = default;
Board::~Board() = default;
Board::Board(Board&& other) noexcept = default;
Board& Board::operator=(Board&& other) noexcept = default;

Board::Board(const Board& other)
    : m_castlingRights(other.m_castlingRights)
    , m_enPassantTarget(other.m_enPassantTarget)
{
    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            if (other.m_grid[row][col])
            {
                m_grid[row][col] = other.m_grid[row][col]->clone();
            }
        }
    }
}

Board& Board::operator=(const Board& other)
{
    if (this == &other)
    {
        return *this;
    }

    Board copy(other);
    m_grid = std::move(copy.m_grid);
    m_castlingRights = copy.m_castlingRights;
    m_enPassantTarget = copy.m_enPassantTarget;
    return *this;
}

void Board::clear()
{
    for (auto& row : m_grid)
    {
        for (auto& slot : row)
        {
            slot.reset();
        }
    }
    m_castlingRights = CastlingRights{};
    m_enPassantTarget = std::nullopt;
}

void Board::reset()
{
    setupStandardBoard();
}

void Board::setupStandardBoard()
{
    clear();

    auto setupBackRank = [this](int row, PieceColor color)
    {
        setPiece({row, 0}, std::make_unique<Rook>(color));
        setPiece({row, 1}, std::make_unique<Knight>(color));
        setPiece({row, 2}, std::make_unique<Bishop>(color));
        setPiece({row, 3}, std::make_unique<Queen>(color));
        setPiece({row, 4}, std::make_unique<King>(color));
        setPiece({row, 5}, std::make_unique<Bishop>(color));
        setPiece({row, 6}, std::make_unique<Knight>(color));
        setPiece({row, 7}, std::make_unique<Rook>(color));
    };

    setupBackRank(0, PieceColor::Black);
    setupBackRank(7, PieceColor::White);

    for (int col = 0; col < BOARD_SIZE; ++col)
    {
        setPiece({1, col}, std::make_unique<Pawn>(PieceColor::Black));
        setPiece({6, col}, std::make_unique<Pawn>(PieceColor::White));
    }

    m_castlingRights = CastlingRights{true, true, true, true};
    m_enPassantTarget = std::nullopt;
}

bool Board::isWithinBounds(const Position& pos)
{
    return pos.isValid();
}

const Piece* Board::getPiece(const Position& pos) const
{
    if (!isWithinBounds(pos))
    {
        return nullptr;
    }
    return m_grid[pos.row][pos.col].get();
}

Piece* Board::getPiece(const Position& pos)
{
    if (!isWithinBounds(pos))
    {
        return nullptr;
    }
    return m_grid[pos.row][pos.col].get();
}

void Board::setPiece(const Position& pos, std::unique_ptr<Piece> piece)
{
    if (!isWithinBounds(pos))
    {
        return;
    }
    m_grid[pos.row][pos.col] = std::move(piece);
}

std::unique_ptr<Piece> Board::removePiece(const Position& pos)
{
    if (!isWithinBounds(pos))
    {
        return nullptr;
    }
    return std::move(m_grid[pos.row][pos.col]);
}

bool Board::movePiece(const Position& from, const Position& to)
{
    if (!isWithinBounds(from) || !isWithinBounds(to) || from == to)
    {
        return false;
    }

    auto movingPiece = removePiece(from);
    if (!movingPiece)
    {
        return false;
    }

    const PieceType type = movingPiece->getType();
    const PieceColor color = movingPiece->getColor();
    const std::optional<Position> previousEnPassant = m_enPassantTarget;

    // En passant: remove the opponent pawn sitting adjacent to the capturing pawn
    if (type == PieceType::Pawn &&
        previousEnPassant.has_value() &&
        to == *previousEnPassant &&
        from.col != to.col &&
        m_grid[to.row][to.col] == nullptr)
    {
        removePiece({from.row, to.col});
    }

    // Castling: move the corresponding rook across the king
    if (type == PieceType::King && std::abs(to.col - from.col) == 2)
    {
        const int rookFromCol = (to.col == 6) ? 7 : 0;
        const int rookToCol = (to.col == 6) ? 5 : 3;
        auto rook = removePiece({from.row, rookFromCol});
        if (rook)
        {
            rook->setMoved(true);
            m_grid[from.row][rookToCol] = std::move(rook);
        }
    }

    // Revoke castling rights permanently if king moves or rooks move/are captured on corner squares
    if (type == PieceType::King)
    {
        setCastlingRight(color, true, false);
        setCastlingRight(color, false, false);
    }
    revokeCastlingRightsForSquare(from);
    revokeCastlingRightsForSquare(to);

    // Update en passant availability strictly for the immediately following turn
    if (type == PieceType::Pawn && std::abs(to.row - from.row) == 2)
    {
        m_enPassantTarget = Position{(from.row + to.row) / 2, from.col};
    }
    else
    {
        m_enPassantTarget = std::nullopt;
    }

    movingPiece->setMoved(true);
    m_grid[to.row][to.col] = std::move(movingPiece);
    return true;
}

std::unique_ptr<Piece> Board::createPiece(PieceType type, PieceColor color, bool hasMoved)
{
    std::unique_ptr<Piece> piece;
    switch (type)
    {
    case PieceType::Pawn:
        piece = std::make_unique<Pawn>(color);
        break;
    case PieceType::Knight:
        piece = std::make_unique<Knight>(color);
        break;
    case PieceType::Bishop:
        piece = std::make_unique<Bishop>(color);
        break;
    case PieceType::Rook:
        piece = std::make_unique<Rook>(color);
        break;
    case PieceType::Queen:
        piece = std::make_unique<Queen>(color);
        break;
    case PieceType::King:
        piece = std::make_unique<King>(color);
        break;
    }

    if (piece)
    {
        piece->setMoved(hasMoved);
    }
    return piece;
}

bool Board::promotePawn(const Position& pos, PieceType newType)
{
    const Piece* current = getPiece(pos);
    if (current == nullptr || current->getType() != PieceType::Pawn)
    {
        return false;
    }

    if (newType == PieceType::Pawn || newType == PieceType::King)
    {
        return false;
    }

    m_grid[pos.row][pos.col] = createPiece(newType, current->getColor(), true);
    return true;
}

bool Board::isEmpty(const Position& pos) const
{
    return isWithinBounds(pos) && m_grid[pos.row][pos.col] == nullptr;
}

bool Board::isFriendlyPiece(const Position& pos, PieceColor color) const
{
    const Piece* piece = getPiece(pos);
    return piece != nullptr && piece->getColor() == color;
}

bool Board::isOpponentPiece(const Position& pos, PieceColor color) const
{
    const Piece* piece = getPiece(pos);
    return piece != nullptr && piece->getColor() != color;
}

bool Board::canCastle(PieceColor color, bool kingside) const
{
    if (color == PieceColor::White)
    {
        return kingside ? m_castlingRights.whiteKingside : m_castlingRights.whiteQueenside;
    }
    return kingside ? m_castlingRights.blackKingside : m_castlingRights.blackQueenside;
}

void Board::setCastlingRight(PieceColor color, bool kingside, bool allowed)
{
    if (color == PieceColor::White)
    {
        if (kingside)
        {
            m_castlingRights.whiteKingside = allowed;
        }
        else
        {
            m_castlingRights.whiteQueenside = allowed;
        }
    }
    else
    {
        if (kingside)
        {
            m_castlingRights.blackKingside = allowed;
        }
        else
        {
            m_castlingRights.blackQueenside = allowed;
        }
    }
}

CastlingRights Board::getCastlingRights() const
{
    return m_castlingRights;
}

void Board::setCastlingRights(const CastlingRights& rights)
{
    m_castlingRights = rights;
}

std::optional<Position> Board::getEnPassantTarget() const
{
    return m_enPassantTarget;
}

void Board::setEnPassantTarget(std::optional<Position> target)
{
    m_enPassantTarget = target;
}

int Board::getPieceCount(PieceColor color) const
{
    int count = 0;
    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const Piece* piece = m_grid[row][col].get();
            if (piece != nullptr && piece->getColor() == color)
            {
                ++count;
            }
        }
    }
    return count;
}

int Board::getTotalPieceCount() const
{
    return getPieceCount(PieceColor::White) + getPieceCount(PieceColor::Black);
}

std::optional<Position> Board::findKing(PieceColor color) const
{
    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const Piece* piece = m_grid[row][col].get();
            if (piece != nullptr && piece->getColor() == color &&
                piece->getType() == PieceType::King)
            {
                return Position{row, col};
            }
        }
    }
    return std::nullopt;
}

void Board::revokeCastlingRightsForSquare(const Position& pos)
{
    if (pos == Position{7, 7})
    {
        m_castlingRights.whiteKingside = false;
    }
    else if (pos == Position{7, 0})
    {
        m_castlingRights.whiteQueenside = false;
    }
    else if (pos == Position{0, 7})
    {
        m_castlingRights.blackKingside = false;
    }
    else if (pos == Position{0, 0})
    {
        m_castlingRights.blackQueenside = false;
    }
}

} // namespace chess
