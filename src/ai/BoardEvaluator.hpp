#pragma once

#include "engine/Board.hpp"
#include "engine/ChessTypes.hpp"
#include "engine/MoveValidator.hpp"

namespace chess::ai
{

// Evaluates chess positions for AI search separately from UI capture scores
class BoardEvaluator
{
public:
    static constexpr int PAWN_VALUE = 100;
    static constexpr int KNIGHT_VALUE = 300;
    static constexpr int BISHOP_VALUE = 300;
    static constexpr int ROOK_VALUE = 500;
    static constexpr int QUEEN_VALUE = 900;
    static constexpr int CHECKMATE_SCORE = 100000;

    static int getPieceValue(PieceType type);

    // Terminal scores prioritize shorter forced checkmates above any material imbalance
    static int evaluateTerminalForSideToMove(GameStatus status, int plyFromRoot);

    // Returns centipawn score from `perspective` player's point of view (positive = better)
    int evaluate(const Board& board,
                 PieceColor perspective,
                 Difficulty difficulty,
                 const MoveValidator& validator) const;

    // Returns centipawn score from White's point of view (positive = favors White)
    int evaluateForWhite(const Board& board,
                         Difficulty difficulty,
                         const MoveValidator& validator) const;

private:
    int evaluateBasicPositional(const Board& board) const;
    int evaluateKingSafety(const Board& board) const;
    int evaluateMobility(const Board& board, const MoveValidator& validator) const;
    int evaluatePawnStructure(const Board& board) const;
};

} // namespace chess::ai
