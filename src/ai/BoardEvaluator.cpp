#include "ai/BoardEvaluator.hpp"
#include "pieces/Piece.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace chess::ai
{

namespace
{

// Piece-square tables defined from White's perspective (row 0 = rank 8, row 7 = rank 1)
constexpr int PAWN_PST[8][8] = {
    { 0,   0,   0,   0,   0,   0,   0,   0},
    {50,  50,  50,  50,  50,  50,  50,  50},
    {22,  24,  30,  36,  36,  30,  24,  22},
    { 8,  10,  16,  28,  28,  16,  10,   8},
    { 2,   4,  10,  24,  24,  10,   4,   2},
    { 4,  -2,  -6,   2,   2,  -6,  -2,   4},
    { 4,   8,   8, -16, -16,   8,   8,   4},
    { 0,   0,   0,   0,   0,   0,   0,   0}
};

constexpr int KNIGHT_PST[8][8] = {
    {-45, -35, -25, -25, -25, -25, -35, -45},
    {-35, -15,   0,   5,   5,   0, -15, -35},
    {-25,   5,  15,  20,  20,  15,   5, -25},
    {-25,   8,  18,  24,  24,  18,   8, -25},
    {-25,   5,  18,  24,  24,  18,   5, -25},
    {-25,   8,  14,  16,  16,  14,   8, -25},
    {-35, -15,   0,   5,   5,   0, -15, -35},
    {-45, -30, -25, -25, -25, -25, -30, -45}
};

constexpr int BISHOP_PST[8][8] = {
    {-20, -10, -10, -10, -10, -10, -10, -20},
    {-10,   4,   0,   0,   0,   0,   4, -10},
    {-10,   8,  10,  14,  14,  10,   8, -10},
    {-10,   4,  14,  16,  16,  14,   4, -10},
    {-10,   8,  12,  16,  16,  12,   8, -10},
    {-10,  10,  10,  10,  10,  10,  10, -10},
    {-10,   8,   0,   0,   0,   0,   8, -10},
    {-20, -10, -14, -10, -10, -14, -10, -20}
};

constexpr int ROOK_PST[8][8] = {
    { 5,  10,  10,  12,  12,  10,  10,   5},
    {12,  18,  18,  20,  20,  18,  18,  12},
    {-4,   0,   0,   0,   0,   0,   0,  -4},
    {-4,   0,   0,   0,   0,   0,   0,  -4},
    {-4,   0,   0,   0,   0,   0,   0,  -4},
    {-4,   0,   0,   0,   0,   0,   0,  -4},
    {-4,   0,   0,   0,   0,   0,   0,  -4},
    { 0,   0,   4,   8,   8,   4,   0,   0}
};

constexpr int QUEEN_PST[8][8] = {
    {-20, -10, -10,  -5,  -5, -10, -10, -20},
    {-10,   0,   0,   0,   0,   0,   0, -10},
    {-10,   0,   6,   6,   6,   6,   0, -10},
    { -5,   0,   6,  10,  10,   6,   0,  -5},
    {  0,   0,   6,  10,  10,   6,   0,  -5},
    {-10,   4,   6,   6,   6,   6,   0, -10},
    {-10,   0,   4,   0,   0,   0,   0, -10},
    {-20, -10, -10,  -5,  -5, -10, -10, -20}
};

int pieceSquareBonus(PieceType type, PieceColor color, int row, int col)
{
    const int r = (color == PieceColor::White) ? row : (BOARD_SIZE - 1 - row);
    switch (type)
    {
    case PieceType::Pawn:
        return PAWN_PST[r][col];
    case PieceType::Knight:
        return KNIGHT_PST[r][col];
    case PieceType::Bishop:
        return BISHOP_PST[r][col];
    case PieceType::Rook:
        return ROOK_PST[r][col];
    case PieceType::Queen:
        return QUEEN_PST[r][col];
    case PieceType::King:
        return 0;
    }
    return 0;
}

bool isCenterSquare(int row, int col)
{
    return (row == 3 || row == 4) && (col == 3 || col == 4);
}

bool isExtendedCenterSquare(int row, int col)
{
    return row >= 2 && row <= 5 && col >= 2 && col <= 5;
}

} // namespace

int BoardEvaluator::getPieceValue(PieceType type)
{
    switch (type)
    {
    case PieceType::Pawn:
        return PAWN_VALUE;
    case PieceType::Knight:
        return KNIGHT_VALUE;
    case PieceType::Bishop:
        return BISHOP_VALUE;
    case PieceType::Rook:
        return ROOK_VALUE;
    case PieceType::Queen:
        return QUEEN_VALUE;
    case PieceType::King:
        return 0;
    }
    return 0;
}

int BoardEvaluator::evaluateTerminalForSideToMove(GameStatus status, int plyFromRoot)
{
    if (status == GameStatus::Checkmate)
    {
        return -(CHECKMATE_SCORE - plyFromRoot);
    }
    return 0;
}

int BoardEvaluator::evaluate(const Board& board,
                             PieceColor perspective,
                             Difficulty difficulty,
                             const MoveValidator& validator) const
{
    const int whiteScore = evaluateForWhite(board, difficulty, validator);
    return (perspective == PieceColor::White) ? whiteScore : -whiteScore;
}

int BoardEvaluator::evaluateForWhite(const Board& board,
                                     Difficulty difficulty,
                                     const MoveValidator& validator) const
{
    int score = evaluateBasicPositional(board);
    if (difficulty == Difficulty::Expert)
    {
        score += evaluateKingSafety(board);
        score += evaluateMobility(board, validator);
        score += evaluatePawnStructure(board);
    }
    return score;
}

int BoardEvaluator::evaluateBasicPositional(const Board& board) const
{
    int score = 0;

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const Piece* piece = board.getPiece({row, col});
            if (piece == nullptr)
            {
                continue;
            }

            const PieceType type = piece->getType();
            const PieceColor color = piece->getColor();
            const int sign = (color == PieceColor::White) ? 1 : -1;

            int pieceScore = getPieceValue(type) + pieceSquareBonus(type, color, row, col);

            // Center control bonus
            if (isCenterSquare(row, col) && type != PieceType::King)
            {
                pieceScore += 16;
            }
            else if (isExtendedCenterSquare(row, col) &&
                     (type == PieceType::Knight || type == PieceType::Bishop ||
                      type == PieceType::Pawn))
            {
                pieceScore += 6;
            }

            // Encourage minor piece development away from starting rank
            if (type == PieceType::Knight || type == PieceType::Bishop)
            {
                const int homeRow = (color == PieceColor::White) ? 7 : 0;
                if (row != homeRow)
                {
                    pieceScore += 10;
                }
            }

            // Reward advancing pawns near promotion
            if (type == PieceType::Pawn)
            {
                const int rankFromHome = (color == PieceColor::White) ? (6 - row) : (row - 1);
                if (rankFromHome >= 4)
                {
                    pieceScore += (rankFromHome - 3) * 20;
                }
            }

            score += sign * pieceScore;
        }
    }

    return score;
}

int BoardEvaluator::evaluateKingSafety(const Board& board) const
{
    // Count queens on board to judge whether middle-game king exposure matters
    bool hasQueens = false;
    for (int r = 0; r < BOARD_SIZE && !hasQueens; ++r)
    {
        for (int c = 0; c < BOARD_SIZE; ++c)
        {
            const Piece* p = board.getPiece({r, c});
            if (p != nullptr && p->getType() == PieceType::Queen)
            {
                hasQueens = true;
                break;
            }
        }
    }

    auto scoreKingSide = [&](PieceColor color) -> int
    {
        const auto kingOpt = board.findKing(color);
        if (!kingOpt.has_value())
        {
            return 0;
        }

        const int homeRow = (color == PieceColor::White) ? 7 : 0;
        const int shieldRow = (color == PieceColor::White) ? 6 : 1;
        int safety = 0;

        if (hasQueens)
        {
            // Reward castled king position on g- or b/c-files with intact pawn shield
            if (kingOpt->row == homeRow && (kingOpt->col <= 2 || kingOpt->col >= 6))
            {
                safety += 32;
                for (int dc = -1; dc <= 1; ++dc)
                {
                    const Position shieldPos{shieldRow, kingOpt->col + dc};
                    const Piece* p = board.getPiece(shieldPos);
                    if (p != nullptr && p->getType() == PieceType::Pawn && p->getColor() == color)
                    {
                        safety += 12;
                    }
                }
            }
            else if (kingOpt->row != homeRow)
            {
                safety -= 38;
            }
            else if (kingOpt->col >= 3 && kingOpt->col <= 4 && !board.canCastle(color, true) &&
                     !board.canCastle(color, false))
            {
                safety -= 22;
            }
        }
        else
        {
            // In queenless endgames, centralizing the king is beneficial
            const int centerDist = std::abs(kingOpt->row - 3) + std::abs(kingOpt->col - 3);
            safety += (7 - centerDist) * 4;
        }

        return safety;
    };

    return scoreKingSide(PieceColor::White) - scoreKingSide(PieceColor::Black);
}

int BoardEvaluator::evaluateMobility(const Board& board, const MoveValidator& validator) const
{
    int whiteMobility = 0;
    int blackMobility = 0;

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const Position pos{row, col};
            const Piece* piece = board.getPiece(pos);
            if (piece == nullptr || piece->getType() == PieceType::Pawn ||
                piece->getType() == PieceType::King)
            {
                continue;
            }

            const int moveCount = static_cast<int>(piece->getPseudoLegalDestinations(pos, board).size());
            if (piece->getColor() == PieceColor::White)
            {
                whiteMobility += moveCount;
            }
            else
            {
                blackMobility += moveCount;
            }
        }
    }

    const int whiteCheckBonus = validator.isKingInCheck(board, PieceColor::Black) ? 18 : 0;
    const int blackCheckBonus = validator.isKingInCheck(board, PieceColor::White) ? 18 : 0;

    return (whiteMobility - blackMobility) * 3 + (whiteCheckBonus - blackCheckBonus);
}

int BoardEvaluator::evaluatePawnStructure(const Board& board) const
{
    std::array<int, BOARD_SIZE> whiteFileCounts{};
    std::array<int, BOARD_SIZE> blackFileCounts{};

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const Piece* piece = board.getPiece({row, col});
            if (piece != nullptr && piece->getType() == PieceType::Pawn)
            {
                if (piece->getColor() == PieceColor::White)
                {
                    ++whiteFileCounts[col];
                }
                else
                {
                    ++blackFileCounts[col];
                }
            }
        }
    }

    int score = 0;
    for (int col = 0; col < BOARD_SIZE; ++col)
    {
        // Doubled pawn penalties
        if (whiteFileCounts[col] > 1)
        {
            score -= (whiteFileCounts[col] - 1) * 16;
        }
        if (blackFileCounts[col] > 1)
        {
            score += (blackFileCounts[col] - 1) * 16;
        }

        // Isolated pawn penalties
        const bool whiteHasNeighbor =
            (col > 0 && whiteFileCounts[col - 1] > 0) ||
            (col + 1 < BOARD_SIZE && whiteFileCounts[col + 1] > 0);
        if (whiteFileCounts[col] > 0 && !whiteHasNeighbor)
        {
            score -= 14 * whiteFileCounts[col];
        }

        const bool blackHasNeighbor =
            (col > 0 && blackFileCounts[col - 1] > 0) ||
            (col + 1 < BOARD_SIZE && blackFileCounts[col + 1] > 0);
        if (blackFileCounts[col] > 0 && !blackHasNeighbor)
        {
            score += 14 * blackFileCounts[col];
        }
    }

    // Passed pawn bonus
    for (int row = 1; row < BOARD_SIZE - 1; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const Piece* piece = board.getPiece({row, col});
            if (piece == nullptr || piece->getType() != PieceType::Pawn)
            {
                continue;
            }

            const PieceColor color = piece->getColor();
            const PieceColor enemy = oppositeColor(color);
            bool blockedByEnemyPawn = false;
            const int step = (color == PieceColor::White) ? -1 : 1;

            for (int r = row + step; r >= 0 && r < BOARD_SIZE && !blockedByEnemyPawn; r += step)
            {
                for (int c = std::max(0, col - 1); c <= std::min(BOARD_SIZE - 1, col + 1); ++c)
                {
                    const Piece* blocker = board.getPiece({r, c});
                    if (blocker != nullptr && blocker->getType() == PieceType::Pawn &&
                        blocker->getColor() == enemy)
                    {
                        blockedByEnemyPawn = true;
                        break;
                    }
                }
            }

            if (!blockedByEnemyPawn)
            {
                const int rankProgress = (color == PieceColor::White) ? (6 - row) : (row - 1);
                const int bonus = 18 + (rankProgress * 10);
                score += (color == PieceColor::White) ? bonus : -bonus;
            }
        }
    }

    return score;
}

} // namespace chess::ai
