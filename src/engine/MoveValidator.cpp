#include "engine/MoveValidator.hpp"
#include "pieces/Piece.hpp"

namespace chess
{

namespace
{

bool pieceAttacksTarget(const Piece& piece,
                        const Position& piecePos,
                        const Position& target,
                        const Board& board)
{
    const std::vector<Position> attackSquares = piece.getAttackSquares(piecePos, board);
    for (const Position& sq : attackSquares)
    {
        if (sq == target)
        {
            return true;
        }
    }
    return false;
}

} // namespace

bool MoveValidator::isSquareAttacked(const Board& board,
                                     const Position& target,
                                     PieceColor attackerColor) const
{
    if (!Board::isWithinBounds(target))
    {
        return false;
    }

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const Position pos{row, col};
            const Piece* piece = board.getPiece(pos);
            if (piece != nullptr && piece->getColor() == attackerColor &&
                pieceAttacksTarget(*piece, pos, target, board))
            {
                return true;
            }
        }
    }

    return false;
}

int MoveValidator::countAttackers(const Board& board,
                                  const Position& target,
                                  PieceColor attackerColor) const
{
    if (!Board::isWithinBounds(target))
    {
        return 0;
    }

    int count = 0;
    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const Position pos{row, col};
            const Piece* piece = board.getPiece(pos);
            if (piece != nullptr && piece->getColor() == attackerColor &&
                pieceAttacksTarget(*piece, pos, target, board))
            {
                ++count;
            }
        }
    }
    return count;
}

bool MoveValidator::isKingInCheck(const Board& board, PieceColor kingColor) const
{
    const auto kingPos = board.findKing(kingColor);
    if (!kingPos.has_value())
    {
        return false;
    }

    return isSquareAttacked(board, *kingPos, oppositeColor(kingColor));
}

bool MoveValidator::isDoubleCheck(const Board& board, PieceColor kingColor) const
{
    const auto kingPos = board.findKing(kingColor);
    if (!kingPos.has_value())
    {
        return false;
    }

    return countAttackers(board, *kingPos, oppositeColor(kingColor)) >= 2;
}

bool MoveValidator::wouldLeaveKingInCheck(const Board& board,
                                          const Position& from,
                                          const Position& to,
                                          PieceColor movingColor) const
{
    // Deep copy board safely via unique_ptr cloning before simulating the move
    Board simulation(board);
    if (!simulation.movePiece(from, to))
    {
        return true;
    }

    return isKingInCheck(simulation, movingColor);
}

std::vector<Move> MoveValidator::getLegalMoves(const Board& board, const Position& from) const
{
    std::vector<Move> legalMoves;
    if (!Board::isWithinBounds(from))
    {
        return legalMoves;
    }

    const Piece* piece = board.getPiece(from);
    if (piece == nullptr)
    {
        return legalMoves;
    }

    const PieceColor movingColor = piece->getColor();
    const PieceType type = piece->getType();
    const std::optional<Position> epTarget = board.getEnPassantTarget();
    const std::vector<Position> candidates = piece->getPseudoLegalDestinations(from, board);
    legalMoves.reserve(candidates.size());

    for (const Position& to : candidates)
    {
        if (wouldLeaveKingInCheck(board, from, to, movingColor))
        {
            continue;
        }

        const bool isEnPassant =
            type == PieceType::Pawn &&
            epTarget.has_value() &&
            to == *epTarget &&
            from.col != to.col &&
            board.isEmpty(to);
        const bool isCapture = !board.isEmpty(to) || isEnPassant;
        const bool isPromotion =
            type == PieceType::Pawn && (to.row == 0 || to.row == BOARD_SIZE - 1);

        legalMoves.push_back(Move{
            from,
            to,
            isCapture,
            false,
            isEnPassant,
            isPromotion,
            std::nullopt
        });
    }

    // Append legal kingside and queenside castling moves
    if (type == PieceType::King)
    {
        const int homeRow = (movingColor == PieceColor::White) ? 7 : 0;
        if (from == Position{homeRow, 4} && !piece->hasMoved() &&
            !isKingInCheck(board, movingColor))
        {
            const PieceColor enemy = oppositeColor(movingColor);

            for (bool kingside : {true, false})
            {
                if (!board.canCastle(movingColor, kingside))
                {
                    continue;
                }

                const int rookCol = kingside ? 7 : 0;
                const int passCol = kingside ? 5 : 3;
                const int destCol = kingside ? 6 : 2;

                const Piece* rook = board.getPiece({homeRow, rookCol});
                if (rook == nullptr || rook->getColor() != movingColor ||
                    rook->getType() != PieceType::Rook || rook->hasMoved())
                {
                    continue;
                }

                // All squares between king and rook must be empty
                bool pathClear = board.isEmpty({homeRow, passCol}) &&
                                 board.isEmpty({homeRow, destCol});
                if (!kingside)
                {
                    pathClear = pathClear && board.isEmpty({homeRow, 1});
                }
                if (!pathClear)
                {
                    continue;
                }

                // King cannot cross or finish on an attacked square
                if (isSquareAttacked(board, {homeRow, passCol}, enemy) ||
                    isSquareAttacked(board, {homeRow, destCol}, enemy))
                {
                    continue;
                }

                legalMoves.push_back(Move{
                    from,
                    Position{homeRow, destCol},
                    false,
                    true,
                    false,
                    false,
                    std::nullopt
                });
            }
        }
    }

    return legalMoves;
}

std::vector<Move> MoveValidator::getAllLegalMoves(const Board& board, PieceColor color) const
{
    std::vector<Move> allMoves;
    allMoves.reserve(48);
    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const Position pos{row, col};
            if (board.isFriendlyPiece(pos, color))
            {
                auto pieceMoves = getLegalMoves(board, pos);
                allMoves.insert(allMoves.end(), pieceMoves.begin(), pieceMoves.end());
            }
        }
    }
    return allMoves;
}

bool MoveValidator::isLegalMove(const Board& board,
                                const Position& from,
                                const Position& to,
                                PieceColor activeColor) const
{
    if (!Board::isWithinBounds(from) || !Board::isWithinBounds(to) || from == to)
    {
        return false;
    }

    const Piece* piece = board.getPiece(from);
    if (piece == nullptr || piece->getColor() != activeColor)
    {
        return false;
    }

    const std::vector<Move> legalMoves = getLegalMoves(board, from);
    for (const Move& move : legalMoves)
    {
        if (move.to == to)
        {
            return true;
        }
    }

    return false;
}

bool MoveValidator::hasAnyLegalMoves(const Board& board, PieceColor color) const
{
    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const Position pos{row, col};
            if (board.isFriendlyPiece(pos, color) && !getLegalMoves(board, pos).empty())
            {
                return true;
            }
        }
    }

    return false;
}

} // namespace chess
