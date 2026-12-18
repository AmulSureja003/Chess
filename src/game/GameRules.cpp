#include "game/GameRules.hpp"
#include "pieces/Piece.hpp"

#include <cctype>
#include <optional>

namespace chess
{

namespace
{

char pieceToChar(const Piece& piece)
{
    char symbol = '?';
    switch (piece.getType())
    {
    case PieceType::Pawn:
        symbol = 'P';
        break;
    case PieceType::Knight:
        symbol = 'N';
        break;
    case PieceType::Bishop:
        symbol = 'B';
        break;
    case PieceType::Rook:
        symbol = 'R';
        break;
    case PieceType::Queen:
        symbol = 'Q';
        break;
    case PieceType::King:
        symbol = 'K';
        break;
    }

    if (piece.getColor() == PieceColor::Black)
    {
        symbol = static_cast<char>(std::tolower(static_cast<unsigned char>(symbol)));
    }
    return symbol;
}

} // namespace

bool GameRules::isMoveHighlightingEnabled(GameMode mode, std::optional<Difficulty> difficulty) const
{
    if (mode == GameMode::Multiplayer)
    {
        return true;
    }

    const Difficulty effective = difficulty.value_or(Difficulty::Medium);
    return effective == Difficulty::Easy || effective == Difficulty::Medium;
}

int GameRules::getPiecePointValue(PieceType type) const
{
    switch (type)
    {
    case PieceType::Pawn:
        return 1;
    case PieceType::Knight:
    case PieceType::Bishop:
        return 3;
    case PieceType::Rook:
        return 5;
    case PieceType::Queen:
        return 9;
    case PieceType::King:
        return 0;
    }
    return 0;
}

GameStatus GameRules::evaluateStatus(const Board& board,
                                     PieceColor activeColor,
                                     const MoveValidator& validator) const
{
    const bool inCheck = validator.isKingInCheck(board, activeColor);
    const bool hasMoves = validator.hasAnyLegalMoves(board, activeColor);

    if (!hasMoves)
    {
        return inCheck ? GameStatus::Checkmate : GameStatus::Stalemate;
    }

    return inCheck ? GameStatus::Check : GameStatus::InProgress;
}

bool GameRules::isDeadPosition(const Board& board) const
{
    int knights = 0;
    int bishops = 0;
    std::optional<int> bishopSquareColor;
    bool sameColorBishopsOnly = true;

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const Piece* piece = board.getPiece({row, col});
            if (piece == nullptr)
            {
                continue;
            }

            switch (piece->getType())
            {
            case PieceType::King:
                break;
            case PieceType::Pawn:
            case PieceType::Rook:
            case PieceType::Queen:
                return false;
            case PieceType::Knight:
                ++knights;
                break;
            case PieceType::Bishop:
            {
                ++bishops;
                const int squareColor = (row + col) % 2;
                if (!bishopSquareColor.has_value())
                {
                    bishopSquareColor = squareColor;
                }
                else if (*bishopSquareColor != squareColor)
                {
                    sameColorBishopsOnly = false;
                }
                break;
            }
            }
        }
    }

    // K vs K
    if (knights == 0 && bishops == 0)
    {
        return true;
    }

    // K+N vs K (note: K+N+N vs K, K+N vs K+N, K+B vs K+N still have legal helpmates)
    if (knights == 1 && bishops == 0)
    {
        return true;
    }

    // K+B(s) vs K or K+B(s) vs K+B(s) when every bishop shares the same square color
    if (knights == 0 && bishops > 0 && sameColorBishopsOnly)
    {
        return true;
    }

    return false;
}

std::string GameRules::buildPositionKey(const Board& board,
                                        PieceColor activeColor,
                                        const MoveValidator& validator) const
{
    std::string key;
    key.reserve(80);

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const Piece* piece = board.getPiece({row, col});
            key.push_back(piece != nullptr ? pieceToChar(*piece) : '.');
        }
        key.push_back('/');
    }

    key.push_back(activeColor == PieceColor::White ? 'w' : 'b');
    key.push_back(' ');

    std::string castling;
    if (board.canCastle(PieceColor::White, true))
    {
        castling.push_back('K');
    }
    if (board.canCastle(PieceColor::White, false))
    {
        castling.push_back('Q');
    }
    if (board.canCastle(PieceColor::Black, true))
    {
        castling.push_back('k');
    }
    if (board.canCastle(PieceColor::Black, false))
    {
        castling.push_back('q');
    }
    key += castling.empty() ? "-" : castling;
    key.push_back(' ');

    // Only include en passant target when a legal en passant capture actually exists
    std::string epStr = "-";
    const std::optional<Position> epTarget = board.getEnPassantTarget();
    if (epTarget.has_value())
    {
        const int pawnDir = (activeColor == PieceColor::White) ? -1 : 1;
        const int pawnRow = epTarget->row - pawnDir;
        for (int dCol : {-1, 1})
        {
            const Position pawnPos{pawnRow, epTarget->col + dCol};
            const Piece* pawn = board.getPiece(pawnPos);
            if (pawn != nullptr &&
                pawn->getColor() == activeColor &&
                pawn->getType() == PieceType::Pawn &&
                validator.isLegalMove(board, pawnPos, *epTarget, activeColor))
            {
                epStr = epTarget->toAlgebraic();
                break;
            }
        }
    }
    key += epStr;

    return key;
}

} // namespace chess
