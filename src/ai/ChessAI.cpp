#include "ai/ChessAI.hpp"
#include "pieces/Piece.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <random>

namespace chess::ai
{

namespace
{

constexpr int INF_SCORE = 10000000;

std::mt19937 createRng(unsigned int seed)
{
    if (seed != 0u)
    {
        return std::mt19937(seed);
    }
    std::random_device rd;
    return std::mt19937(rd());
}

} // namespace

ChessAI::ChessAI(AISearchConfig config)
    : m_config(config)
{
}

const BoardEvaluator& ChessAI::getEvaluator() const
{
    return m_evaluator;
}

const AISearchConfig& ChessAI::getConfig() const
{
    return m_config;
}

Board ChessAI::applyMoveToCopy(const Board& board, const Move& move)
{
    Board next(board);
    next.movePiece(move.from, move.to);
    if (move.isPromotion)
    {
        const PieceType promoType = move.promotionType.value_or(PieceType::Queen);
        next.promotePawn(move.to, promoType);
    }
    return next;
}

int ChessAI::scoreMoveOrdering(const Board& board,
                               const Move& move,
                               const std::optional<Move>& preferredMove)
{
    if (preferredMove.has_value() && *preferredMove == move)
    {
        return 1000000;
    }

    int score = 0;

    if (move.isPromotion)
    {
        const PieceType promo = move.promotionType.value_or(PieceType::Queen);
        score += 50000 + BoardEvaluator::getPieceValue(promo);
    }

    if (move.isCapture)
    {
        const Piece* attacker = board.getPiece(move.from);
        const Position victimPos =
            move.isEnPassant ? Position{move.from.row, move.to.col} : move.to;
        const Piece* victim = board.getPiece(victimPos);

        const int victimVal = (victim != nullptr) ? BoardEvaluator::getPieceValue(victim->getType())
                                                  : BoardEvaluator::PAWN_VALUE;
        const int attackerVal =
            (attacker != nullptr) ? BoardEvaluator::getPieceValue(attacker->getType()) : 0;
        // MVV-LVA (Most Valuable Victim - Least Valuable Attacker)
        score += 10000 + (victimVal * 10) - attackerVal;
    }

    if (move.isCastling)
    {
        score += 500;
    }

    // Encourage central destinations when comparing quiet moves
    if ((move.to.row == 3 || move.to.row == 4) && (move.to.col == 3 || move.to.col == 4))
    {
        score += 40;
    }

    return score;
}

bool ChessAI::shouldStop(SearchContext& ctx)
{
    if (ctx.aborted)
    {
        return true;
    }
    if (ctx.cancelFlag != nullptr && ctx.cancelFlag->load(std::memory_order_relaxed))
    {
        ctx.aborted = true;
        return true;
    }
    if ((ctx.nodesEvaluated & 63) == 0 &&
        std::chrono::steady_clock::now() >= ctx.deadline)
    {
        ctx.aborted = true;
        return true;
    }
    return false;
}

std::vector<Move> ChessAI::generateOrderedLegalMoves(
    const Board& board,
    PieceColor sideToMove,
    bool applyOrdering,
    const std::optional<Move>& preferredMove) const
{
    const std::vector<Move> baseMoves = m_validator.getAllLegalMoves(board, sideToMove);
    std::vector<Move> expanded;
    expanded.reserve(baseMoves.size() + 6);

    static const std::array<PieceType, 4> PROMO_OPTIONS = {
        PieceType::Queen,
        PieceType::Knight,
        PieceType::Rook,
        PieceType::Bishop
    };

    for (const Move& move : baseMoves)
    {
        if (move.isPromotion)
        {
            for (PieceType promoType : PROMO_OPTIONS)
            {
                Move variant = move;
                variant.promotionType = promoType;
                expanded.push_back(variant);
            }
        }
        else
        {
            expanded.push_back(move);
        }
    }

    if (applyOrdering && expanded.size() > 1)
    {
        std::sort(expanded.begin(), expanded.end(),
                  [&](const Move& a, const Move& b)
                  {
                      return scoreMoveOrdering(board, a, preferredMove) >
                             scoreMoveOrdering(board, b, preferredMove);
                  });
    }

    return expanded;
}

AISearchResult ChessAI::findBestMove(const Board& board,
                                     PieceColor aiColor,
                                     Difficulty difficulty,
                                     const std::atomic<bool>* cancelFlag) const
{
    if (cancelFlag != nullptr && cancelFlag->load(std::memory_order_relaxed))
    {
        AISearchResult cancelledResult;
        cancelledResult.cancelled = true;
        return cancelledResult;
    }

    switch (difficulty)
    {
    case Difficulty::Easy:
        return selectEasyMove(board, aiColor, cancelFlag);
    case Difficulty::Medium:
        return selectMediumMove(board, aiColor, cancelFlag);
    case Difficulty::Expert:
        return selectExpertMove(board, aiColor, cancelFlag);
    }

    return selectMediumMove(board, aiColor, cancelFlag);
}

AISearchResult ChessAI::selectEasyMove(const Board& board,
                                       PieceColor aiColor,
                                       const std::atomic<bool>* cancelFlag) const
{
    AISearchResult result;
    std::vector<Move> moves = generateOrderedLegalMoves(board, aiColor, false);
    if (moves.empty())
    {
        return result;
    }

    // In Easy mode, evaluate one-ply outcomes lightly while allowing beginner mistakes
    struct Candidate
    {
        Move move;
        int score = 0;
    };

    std::vector<Candidate> candidates;
    candidates.reserve(moves.size());
    const PieceColor enemy = oppositeColor(aiColor);

    for (const Move& move : moves)
    {
        if (cancelFlag != nullptr && cancelFlag->load(std::memory_order_relaxed))
        {
            result.cancelled = true;
            return result;
        }

        const Board next = applyMoveToCopy(board, move);
        ++result.nodesEvaluated;

        int score = 0;
        if (m_validator.isKingInCheck(next, enemy) && !m_validator.hasAnyLegalMoves(next, enemy))
        {
            score = BoardEvaluator::CHECKMATE_SCORE;
        }
        else
        {
            score = m_evaluator.evaluate(next, aiColor, Difficulty::Easy, m_validator);
            if (move.isCapture)
            {
                score += 45;
            }
        }

        candidates.push_back(Candidate{move, score});
    }

    std::sort(candidates.begin(), candidates.end(),
              [](const Candidate& a, const Candidate& b)
              {
                  return a.score > b.score;
              });

    result.valid = true;
    result.depthReached = 1;

    // Always play immediate checkmate if spotted; otherwise sample with beginner randomness
    if (candidates.front().score >= BoardEvaluator::CHECKMATE_SCORE / 2)
    {
        result.move = candidates.front().move;
        result.evaluationScore = candidates.front().score;
        return result;
    }

    auto rng = createRng(m_config.randomSeed);
    std::uniform_int_distribution<int> styleRoll(0, 99);
    const int roll = styleRoll(rng);

    std::size_t poolSize = candidates.size();
    if (roll < 35)
    {
        // Play capture-aware top candidate subset (1..min(3, n))
        poolSize = std::min<std::size_t>(3, candidates.size());
    }
    else if (roll < 75)
    {
        // Top half of legal moves
        poolSize = std::max<std::size_t>(1, (candidates.size() + 1) / 2);
    }

    std::uniform_int_distribution<std::size_t> pickDist(0, poolSize - 1);
    const Candidate& chosen = candidates[pickDist(rng)];
    result.move = chosen.move;
    result.evaluationScore = chosen.score;
    return result;
}

AISearchResult ChessAI::selectMediumMove(const Board& board,
                                         PieceColor aiColor,
                                         const std::atomic<bool>* cancelFlag) const
{
    AISearchResult result;
    std::vector<Move> rootMoves = generateOrderedLegalMoves(board, aiColor, true);
    if (rootMoves.empty())
    {
        return result;
    }

    const int maxDepth = std::clamp(m_config.mediumDepth, 2, 3);
    const auto startTime = std::chrono::steady_clock::now();
    const auto deadline = startTime + std::chrono::milliseconds(m_config.mediumTimeLimitMs);

    Move bestMove = rootMoves.front();
    int bestScore = -INF_SCORE;
    int completedDepth = 0;
    int totalNodes = 0;

    // Iterative Minimax (depths 1..maxDepth) ensures responsive fallback within time budget
    for (int depth = 1; depth <= maxDepth; ++depth)
    {
        SearchContext ctx;
        ctx.aiColor = aiColor;
        ctx.difficulty = Difficulty::Medium;
        ctx.cancelFlag = cancelFlag;
        ctx.deadline = deadline;

        Move iterBestMove = bestMove;
        int iterBestScore = -INF_SCORE;
        std::optional<Move> pvMove = (completedDepth > 0) ? std::optional<Move>(bestMove) : std::nullopt;
        const std::vector<Move> orderedMoves =
            generateOrderedLegalMoves(board, aiColor, true, pvMove);

        for (const Move& move : orderedMoves)
        {
            if (shouldStop(ctx))
            {
                break;
            }

            const Board next = applyMoveToCopy(board, move);
            const int score = minimax(next,
                                      oppositeColor(aiColor),
                                      depth - 1,
                                      1,
                                      false,
                                      ctx);
            if (ctx.aborted)
            {
                break;
            }

            if (score > iterBestScore)
            {
                iterBestScore = score;
                iterBestMove = move;
            }
        }

        totalNodes += ctx.nodesEvaluated;
        if (ctx.aborted)
        {
            result.cancelled = (cancelFlag != nullptr && cancelFlag->load(std::memory_order_relaxed));
            break;
        }

        bestMove = iterBestMove;
        bestScore = iterBestScore;
        completedDepth = depth;

        if (bestScore >= BoardEvaluator::CHECKMATE_SCORE / 2)
        {
            break;
        }
    }

    if (result.cancelled && completedDepth == 0)
    {
        return result;
    }

    result.valid = true;
    result.move = bestMove;
    result.evaluationScore = bestScore;
    result.depthReached = std::max(1, completedDepth);
    result.nodesEvaluated = totalNodes;
    return result;
}

AISearchResult ChessAI::selectExpertMove(const Board& board,
                                         PieceColor aiColor,
                                         const std::atomic<bool>* cancelFlag) const
{
    AISearchResult result;
    const std::vector<Move> initialMoves = generateOrderedLegalMoves(board, aiColor, true);
    if (initialMoves.empty())
    {
        return result;
    }

    const int baseTarget = std::clamp(m_config.expertDepth, 4, 5);
    const int adaptiveDepth =
        (board.getTotalPieceCount() <= 14) ? std::max(baseTarget, 5) : baseTarget;
    const auto startTime = std::chrono::steady_clock::now();
    const auto deadline = startTime + std::chrono::milliseconds(m_config.expertTimeLimitMs);

    Move bestMove = initialMoves.front();
    int bestScore = -INF_SCORE;
    int completedDepth = 0;
    int totalNodes = 0;

    // Iterative Deepening with Alpha-Beta Pruning + PV move ordering
    for (int depth = 1; depth <= adaptiveDepth; ++depth)
    {
        SearchContext ctx;
        ctx.aiColor = aiColor;
        ctx.difficulty = Difficulty::Expert;
        ctx.cancelFlag = cancelFlag;
        ctx.deadline = deadline;

        std::optional<Move> iterBest;
        const std::optional<Move> pvHint =
            (completedDepth > 0) ? std::optional<Move>(bestMove) : std::nullopt;
        const int score = alphaBeta(board,
                                    aiColor,
                                    depth,
                                    0,
                                    -INF_SCORE,
                                    INF_SCORE,
                                    ctx,
                                    &iterBest,
                                    pvHint);
        totalNodes += ctx.nodesEvaluated;

        if (ctx.aborted)
        {
            result.cancelled = (cancelFlag != nullptr && cancelFlag->load(std::memory_order_relaxed));
            break;
        }

        if (iterBest.has_value())
        {
            bestMove = *iterBest;
            bestScore = score;
            completedDepth = depth;
        }

        if (bestScore >= BoardEvaluator::CHECKMATE_SCORE / 2)
        {
            break;
        }
    }

    if (result.cancelled && completedDepth == 0)
    {
        return result;
    }

    result.valid = true;
    result.move = bestMove;
    result.evaluationScore = bestScore;
    result.depthReached = std::max(1, completedDepth);
    result.nodesEvaluated = totalNodes;
    return result;
}

int ChessAI::minimax(const Board& board,
                     PieceColor currentTurn,
                     int depthRemaining,
                     int plyFromRoot,
                     bool maximizingPlayer,
                     SearchContext& ctx) const
{
    ++ctx.nodesEvaluated;
    if (shouldStop(ctx))
    {
        return 0;
    }

    if (m_rules.isDeadPosition(board))
    {
        return 0;
    }

    const std::vector<Move> legalMoves = generateOrderedLegalMoves(board, currentTurn, true);
    if (legalMoves.empty())
    {
        const bool inCheck = m_validator.isKingInCheck(board, currentTurn);
        const GameStatus terminal = inCheck ? GameStatus::Checkmate : GameStatus::Stalemate;
        const int sideScore = BoardEvaluator::evaluateTerminalForSideToMove(terminal, plyFromRoot);
        return (currentTurn == ctx.aiColor) ? sideScore : -sideScore;
    }

    if (depthRemaining <= 0)
    {
        return m_evaluator.evaluate(board, ctx.aiColor, Difficulty::Medium, m_validator);
    }

    const PieceColor nextTurn = oppositeColor(currentTurn);
    int bestValue = maximizingPlayer ? -INF_SCORE : INF_SCORE;

    for (const Move& move : legalMoves)
    {
        if (shouldStop(ctx))
        {
            return bestValue;
        }

        const Board next = applyMoveToCopy(board, move);
        const int eval = minimax(next, nextTurn, depthRemaining - 1, plyFromRoot + 1,
                                 !maximizingPlayer, ctx);
        if (ctx.aborted)
        {
            return bestValue;
        }

        if (maximizingPlayer)
        {
            bestValue = std::max(bestValue, eval);
        }
        else
        {
            bestValue = std::min(bestValue, eval);
        }
    }

    return bestValue;
}

int ChessAI::alphaBeta(const Board& board,
                       PieceColor currentTurn,
                       int depthRemaining,
                       int plyFromRoot,
                       int alpha,
                       int beta,
                       SearchContext& ctx,
                       std::optional<Move>* outBestMove,
                       const std::optional<Move>& preferredMove) const
{
    ++ctx.nodesEvaluated;
    if (shouldStop(ctx))
    {
        return 0;
    }

    if (m_rules.isDeadPosition(board))
    {
        return 0;
    }

    const std::vector<Move> legalMoves =
        generateOrderedLegalMoves(board, currentTurn, true, preferredMove);
    if (legalMoves.empty())
    {
        const bool inCheck = m_validator.isKingInCheck(board, currentTurn);
        const GameStatus terminal = inCheck ? GameStatus::Checkmate : GameStatus::Stalemate;
        return BoardEvaluator::evaluateTerminalForSideToMove(terminal, plyFromRoot);
    }

    if (depthRemaining <= 0)
    {
        return m_evaluator.evaluate(board, currentTurn, Difficulty::Expert, m_validator);
    }

    const PieceColor nextTurn = oppositeColor(currentTurn);
    int bestScore = -INF_SCORE;
    Move bestLocal = legalMoves.front();

    for (const Move& move : legalMoves)
    {
        if (shouldStop(ctx))
        {
            return bestScore;
        }

        const Board next = applyMoveToCopy(board, move);
        const int score =
            -alphaBeta(next, nextTurn, depthRemaining - 1, plyFromRoot + 1, -beta, -alpha, ctx);
        if (ctx.aborted)
        {
            return bestScore;
        }

        if (score > bestScore)
        {
            bestScore = score;
            bestLocal = move;
            if (bestScore > alpha)
            {
                alpha = bestScore;
            }
        }

        if (alpha >= beta)
        {
            break; // Beta cutoff (Alpha-Beta Pruning)
        }
    }

    if (outBestMove != nullptr)
    {
        *outBestMove = bestLocal;
    }
    return bestScore;
}

} // namespace chess::ai
