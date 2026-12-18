#pragma once

#include "ai/BoardEvaluator.hpp"
#include "engine/Board.hpp"
#include "engine/ChessTypes.hpp"
#include "engine/Move.hpp"
#include "engine/MoveValidator.hpp"
#include "game/GameRules.hpp"

#include <atomic>
#include <chrono>
#include <optional>
#include <vector>

namespace chess::ai
{

struct AISearchConfig
{
    int mediumDepth = 3;       // Minimax search depth (2-3 plies)
    int expertDepth = 4;       // Alpha-Beta target depth (4-5 plies)
    int mediumTimeLimitMs = 1500;
    int expertTimeLimitMs = 2500;
    unsigned int randomSeed = 0; // 0 = nondeterministic
};

struct AISearchResult
{
    bool valid = false;
    bool cancelled = false;
    Move move;
    int evaluationScore = 0;
    int depthReached = 0;
    int nodesEvaluated = 0;
};

// Pure C++17 chess AI supporting Easy, Medium (Minimax), and Expert (Alpha-Beta Pruning)
class ChessAI
{
public:
    ChessAI() = default;
    explicit ChessAI(AISearchConfig config);

    std::vector<Move> generateOrderedLegalMoves(const Board& board,
                                                PieceColor sideToMove,
                                                bool applyOrdering = true,
                                                const std::optional<Move>& preferredMove = std::nullopt) const;

    AISearchResult findBestMove(const Board& board,
                                PieceColor aiColor,
                                Difficulty difficulty,
                                const std::atomic<bool>* cancelFlag = nullptr) const;

    const BoardEvaluator& getEvaluator() const;
    const AISearchConfig& getConfig() const;

private:
    struct SearchContext
    {
        PieceColor aiColor = PieceColor::Black;
        Difficulty difficulty = Difficulty::Medium;
        const std::atomic<bool>* cancelFlag = nullptr;
        std::chrono::steady_clock::time_point deadline;
        int nodesEvaluated = 0;
        bool aborted = false;
    };

    AISearchResult selectEasyMove(const Board& board,
                                  PieceColor aiColor,
                                  const std::atomic<bool>* cancelFlag) const;
    AISearchResult selectMediumMove(const Board& board,
                                    PieceColor aiColor,
                                    const std::atomic<bool>* cancelFlag) const;
    AISearchResult selectExpertMove(const Board& board,
                                    PieceColor aiColor,
                                    const std::atomic<bool>* cancelFlag) const;

    int minimax(const Board& board,
                PieceColor currentTurn,
                int depthRemaining,
                int plyFromRoot,
                bool maximizingPlayer,
                SearchContext& ctx) const;

    int alphaBeta(const Board& board,
                  PieceColor currentTurn,
                  int depthRemaining,
                  int plyFromRoot,
                  int alpha,
                  int beta,
                  SearchContext& ctx,
                  std::optional<Move>* outBestMove = nullptr,
                  const std::optional<Move>& preferredMove = std::nullopt) const;

    static Board applyMoveToCopy(const Board& board, const Move& move);
    static int scoreMoveOrdering(const Board& board,
                                 const Move& move,
                                 const std::optional<Move>& preferredMove);
    static bool shouldStop(SearchContext& ctx);

    AISearchConfig m_config;
    BoardEvaluator m_evaluator;
    MoveValidator m_validator;
    GameRules m_rules; // Note: only used via standalone terminal/dead-pos checks if needed
};

} // namespace chess::ai
