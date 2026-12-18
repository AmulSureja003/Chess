#include "ai/BoardEvaluator.hpp"
#include "ai/ChessAI.hpp"
#include "ai/ComputerPlayer.hpp"
#include "engine/Board.hpp"
#include "engine/MoveValidator.hpp"
#include "game/Game.hpp"
#include "game/GameController.hpp"
#include "pieces/Bishop.hpp"
#include "pieces/King.hpp"
#include "pieces/Knight.hpp"
#include "pieces/Pawn.hpp"
#include "pieces/Piece.hpp"
#include "pieces/Queen.hpp"
#include "pieces/Rook.hpp"
#include "storage/FileStorage.hpp"
#include "storage/GameHistoryManager.hpp"
#include "storage/GameSerializer.hpp"
#include "storage/SaveGameManager.hpp"

#include <atomic>
#include <chrono>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace
{

int g_failures = 0;

void check(bool condition, const char* expr, int line)
{
    if (!condition)
    {
        std::cerr << "AI test failure at line " << line << ": " << expr << '\n';
        ++g_failures;
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

chess::Position alg(const char* sq)
{
    return *chess::Position::fromAlgebraic(sq);
}

chess::Board boardFromFen(const std::string& fen, chess::PieceColor& outTurn)
{
    chess::Board board;
    board.clear();

    std::istringstream iss(fen);
    std::string placement, active, castling, ep;
    iss >> placement >> active >> castling >> ep;

    int row = 0;
    int col = 0;
    for (char ch : placement)
    {
        if (ch == '/')
        {
            ++row;
            col = 0;
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(ch)))
        {
            col += (ch - '0');
            continue;
        }

        const chess::PieceColor color = std::isupper(static_cast<unsigned char>(ch))
                                            ? chess::PieceColor::White
                                            : chess::PieceColor::Black;
        const char lower = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        chess::PieceType type = chess::PieceType::Pawn;
        if (lower == 'n') type = chess::PieceType::Knight;
        else if (lower == 'b') type = chess::PieceType::Bishop;
        else if (lower == 'r') type = chess::PieceType::Rook;
        else if (lower == 'q') type = chess::PieceType::Queen;
        else if (lower == 'k') type = chess::PieceType::King;

        board.setPiece({row, col}, chess::Board::createPiece(type, color, true));
        ++col;
    }

    outTurn = (active == "w") ? chess::PieceColor::White : chess::PieceColor::Black;

    if (castling.find('K') != std::string::npos)
    {
        board.setCastlingRight(chess::PieceColor::White, true, true);
        if (auto* k = board.getPiece({7, 4})) k->setMoved(false);
        if (auto* r = board.getPiece({7, 7})) r->setMoved(false);
    }
    if (castling.find('Q') != std::string::npos)
    {
        board.setCastlingRight(chess::PieceColor::White, false, true);
        if (auto* k = board.getPiece({7, 4})) k->setMoved(false);
        if (auto* r = board.getPiece({7, 0})) r->setMoved(false);
    }
    if (castling.find('k') != std::string::npos)
    {
        board.setCastlingRight(chess::PieceColor::Black, true, true);
        if (auto* k = board.getPiece({0, 4})) k->setMoved(false);
        if (auto* r = board.getPiece({0, 7})) r->setMoved(false);
    }
    if (castling.find('q') != std::string::npos)
    {
        board.setCastlingRight(chess::PieceColor::Black, false, true);
        if (auto* k = board.getPiece({0, 4})) k->setMoved(false);
        if (auto* r = board.getPiece({0, 0})) r->setMoved(false);
    }

    if (ep != "-" && ep.size() == 2)
    {
        board.setEnPassantTarget(chess::Position::fromAlgebraic(ep));
    }

    return board;
}

void testEvaluatorValuesAndPriorities()
{
    using chess::ai::BoardEvaluator;
    CHECK(BoardEvaluator::getPieceValue(chess::PieceType::Pawn) == 100);
    CHECK(BoardEvaluator::getPieceValue(chess::PieceType::Knight) == 300);
    CHECK(BoardEvaluator::getPieceValue(chess::PieceType::Bishop) == 300);
    CHECK(BoardEvaluator::getPieceValue(chess::PieceType::Rook) == 500);
    CHECK(BoardEvaluator::getPieceValue(chess::PieceType::Queen) == 900);
    CHECK(BoardEvaluator::getPieceValue(chess::PieceType::King) == 0);

    // Checkmate outweighs maximum conceivable material advantage
    const int mateScore =
        -BoardEvaluator::evaluateTerminalForSideToMove(chess::GameStatus::Checkmate, 1);
    CHECK(mateScore > BoardEvaluator::QUEEN_VALUE * 9);
    // Faster mate scores strictly higher than slower mate
    const int fasterMate =
        -BoardEvaluator::evaluateTerminalForSideToMove(chess::GameStatus::Checkmate, 1);
    const int slowerMate =
        -BoardEvaluator::evaluateTerminalForSideToMove(chess::GameStatus::Checkmate, 3);
    CHECK(fasterMate > slowerMate);

    chess::MoveValidator validator;
    BoardEvaluator evaluator;

    chess::Board equalBoard;
    equalBoard.setupStandardBoard();
    CHECK(evaluator.evaluateForWhite(equalBoard, chess::Difficulty::Expert, validator) == 0);

    // Extra Black queen gives strong negative White score
    chess::PieceColor turn{};
    const chess::Board queenAdvantage =
        boardFromFen("4k3/8/8/8/8/8/3q4/4K3 b - - 0 1", turn);
    CHECK(evaluator.evaluate(queenAdvantage, chess::PieceColor::Black,
                             chess::Difficulty::Expert, validator) > 800);
}

void testAllDifficultiesAndTacticalSearch()
{
    chess::MoveValidator validator;
    chess::ai::AISearchConfig cfg;
    cfg.mediumDepth = 3;
    cfg.expertDepth = 4;
    cfg.randomSeed = 42u;
    chess::ai::ChessAI ai(cfg);

    // 1. All 3 difficulties return valid legal moves from initial post-e4 position
    chess::Game start(chess::Difficulty::Easy, chess::GameMode::SinglePlayer);
    CHECK(start.makeMove(alg("e2"), alg("e4")));
    CHECK(start.isComputerTurn());

    for (auto diff : {chess::Difficulty::Easy,
                      chess::Difficulty::Medium,
                      chess::Difficulty::Expert})
    {
        const auto res = ai.findBestMove(start.getBoard(), chess::PieceColor::Black, diff);
        CHECK(res.valid);
        CHECK(!res.cancelled);
        CHECK(validator.isLegalMove(start.getBoard(), res.move.from, res.move.to,
                                    chess::PieceColor::Black));
    }

    // 2. Easy spots mate-in-1 when forced, Medium finds Minimax mate-in-1, Expert Alpha-Beta finds mate-in-2
    chess::PieceColor turn{};
    const chess::Board fixedMateInOne =
        boardFromFen("8/8/8/8/8/6k1/1q6/6K1 b - - 0 1", turn);
    for (auto diff : {chess::Difficulty::Easy,
                      chess::Difficulty::Medium,
                      chess::Difficulty::Expert})
    {
        const auto r = ai.findBestMove(fixedMateInOne, chess::PieceColor::Black, diff);
        CHECK(r.valid);
        chess::Board after(fixedMateInOne);
        after.movePiece(r.move.from, r.move.to);
        CHECK(validator.isKingInCheck(after, chess::PieceColor::White));
        CHECK(!validator.hasAnyLegalMoves(after, chess::PieceColor::White));
    }

    // 3. Expert Alpha-Beta Pruning finds forced mate-in-2 (1... Qxf2+ 2. Kh1 Qxg2#)
    const chess::Board mateInTwo =
        boardFromFen("6k1/8/8/8/3q4/7P/PP1r2P1/R5K1 b - - 0 1", turn);
    const auto expRes = ai.findBestMove(mateInTwo, chess::PieceColor::Black, chess::Difficulty::Expert);
    CHECK(expRes.valid);
    CHECK(expRes.depthReached >= 3);
    CHECK(expRes.move.from == alg("d4"));
    CHECK(expRes.move.to == alg("f2"));
    CHECK(expRes.evaluationScore >= chess::ai::BoardEvaluator::CHECKMATE_SCORE - 10);
}

void testAiSpecialMovesCheckAndPromotion()
{
    chess::MoveValidator validator;
    chess::ai::AISearchConfig cfg;
    cfg.mediumDepth = 2;
    cfg.expertDepth = 4;
    cfg.randomSeed = 7u;
    chess::ai::ChessAI ai(cfg);

    // 1. Computer responds legally when in check
    chess::PieceColor turn{};
    const chess::Board inCheck =
        boardFromFen("4k3/8/8/8/8/8/8/4R1K1 b - - 0 1", turn);
    for (auto diff : {chess::Difficulty::Easy,
                      chess::Difficulty::Medium,
                      chess::Difficulty::Expert})
    {
        const auto res = ai.findBestMove(inCheck, chess::PieceColor::Black, diff);
        CHECK(res.valid);
        CHECK(validator.isLegalMove(inCheck, res.move.from, res.move.to, chess::PieceColor::Black));
        chess::Board next(inCheck);
        next.movePiece(res.move.from, res.move.to);
        CHECK(!validator.isKingInCheck(next, chess::PieceColor::Black));
    }

    // 2. Computer Pawn Promotion: AI chooses legal promotion (Medium/Expert choose Queen)
    const chess::Board promoPos =
        boardFromFen("6k1/8/8/8/8/8/p7/6K1 b - - 0 1", turn);
    const auto promoRes = ai.findBestMove(promoPos, chess::PieceColor::Black, chess::Difficulty::Medium);
    CHECK(promoRes.valid);
    CHECK(promoRes.move.from == alg("a2"));
    CHECK(promoRes.move.to == alg("a1"));
    CHECK(promoRes.move.isPromotion);
    CHECK(promoRes.move.promotionType == chess::PieceType::Queen);

    // Apply via Game directly to confirm Black pawn promotes without leaving PromotionPending
    chess::Game promoGame(chess::Difficulty::Medium, chess::GameMode::SinglePlayer);
    chess::GameSnapshot snap = promoGame.exportSnapshot();
    snap.pieces = {
        {alg("g8"), chess::PieceType::King, chess::PieceColor::Black, true},
        {alg("a2"), chess::PieceType::Pawn, chess::PieceColor::Black, true},
        {alg("g1"), chess::PieceType::King, chess::PieceColor::White, true}
    };
    snap.currentTurn = chess::PieceColor::Black;
    snap.castlingRights = chess::CastlingRights{};
    CHECK(promoGame.restoreFromSnapshot(snap));
    CHECK(promoGame.makeMove(promoRes.move.from, promoRes.move.to, promoRes.move.promotionType));
    CHECK(!promoGame.hasPendingPromotion());
    CHECK(promoGame.getBoard().getPiece(alg("a1"))->getType() == chess::PieceType::Queen);

    // 3. Computer legal move generation supports castling and en passant
    const chess::Board castleBoard =
        boardFromFen("r3k2r/8/8/8/8/8/8/4K3 b kq - 0 1", turn);
    const auto blackMoves = ai.generateOrderedLegalMoves(castleBoard, chess::PieceColor::Black, true);
    bool sawKingsideCastle = false;
    bool sawQueensideCastle = false;
    for (const auto& m : blackMoves)
    {
        if (m.from == alg("e8") && m.to == alg("g8") && m.isCastling) sawKingsideCastle = true;
        if (m.from == alg("e8") && m.to == alg("c8") && m.isCastling) sawQueensideCastle = true;
    }
    CHECK(sawKingsideCastle && sawQueensideCastle);

    const chess::Board epBoard =
        boardFromFen("4k3/8/8/8/3Pp3/8/8/4K3 b - d3 0 1", turn);
    const auto epMoves = ai.generateOrderedLegalMoves(epBoard, chess::PieceColor::Black, true);
    bool sawEnPassant = false;
    for (const auto& m : epMoves)
    {
        if (m.from == alg("e4") && m.to == alg("d3") && m.isEnPassant) sawEnPassant = true;
    }
    CHECK(sawEnPassant);

    // Stalemate / zero legal moves returns valid=false cleanly
    const chess::Board stalemateBoard =
        boardFromFen("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1", turn);
    const auto staleRes = ai.findBestMove(stalemateBoard, chess::PieceColor::Black, chess::Difficulty::Expert);
    CHECK(!staleRes.valid);
}

void testAsyncControllerCancellationAndPersistence()
{
    chess::ai::AISearchConfig fastCfg;
    fastCfg.mediumDepth = 2;
    fastCfg.expertDepth = 4;
    fastCfg.randomSeed = 11u;

    chess::GameController controller(fastCfg);
    controller.startNewGame(chess::GameMode::SinglePlayer, chess::Difficulty::Medium);

    // Human (White) plays 1. e4
    CHECK(controller.isHumanInteractionAllowed());
    CHECK(controller.tryHumanMove(alg("e2"), alg("e4")));
    CHECK(controller.getGame().isComputerTurn());
    CHECK(!controller.isHumanInteractionAllowed());

    // Human cannot play computer pieces or double-move during computer turn
    CHECK(!controller.tryHumanMove(alg("e7"), alg("e5")));
    CHECK(!controller.tryHumanMove(alg("d2"), alg("d4")));

    // Wait for background worker thread to finish
    const auto waitStart = std::chrono::steady_clock::now();
    bool applied = false;
    while (!applied && std::chrono::steady_clock::now() - waitStart < std::chrono::seconds(5))
    {
        applied = controller.update();
        if (!applied)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
    CHECK(applied);
    CHECK(controller.getGame().getCurrentTurn() == chess::PieceColor::White);
    CHECK(controller.getGame().getMoveHistory().size() == 2);
    CHECK(controller.isHumanInteractionAllowed());

    // Test restarting during active Expert background search safely cancels & discards stale move
    controller.startNewGame(chess::GameMode::SinglePlayer, chess::Difficulty::Expert);
    CHECK(controller.tryHumanMove(alg("e2"), alg("e4")));
    CHECK(controller.isComputerThinking());
    controller.restart(); // Cancels + joins worker, resets to move 0 White
    CHECK(!controller.isComputerThinking());
    CHECK(controller.getGame().getCurrentTurn() == chess::PieceColor::White);
    CHECK(controller.getGame().getMoveHistory().empty());
    CHECK(!controller.update()); // No stale AI move applied!

    // Test Save & Load Single Player game mid-AI turn restarts AI search cleanly
    std::error_code ec;
    const std::filesystem::path tempRoot =
        std::filesystem::temp_directory_path(ec) / "ChessAiStorageTest";
    std::filesystem::remove_all(tempRoot, ec);
    {
        chess::storage::FileStorage storage(tempRoot);
        chess::storage::SaveGameManager saveMgr(storage);

        CHECK(controller.tryHumanMove(alg("d2"), alg("d4")));
        // Save while it's Black/Computer turn!
        std::string err;
        CHECK(saveMgr.saveGame(controller.getGame(), err));
        const std::string id = controller.getGame().getGameId();
        controller.stopThinking();

        // Reload in a brand new GameController
        chess::storage::SavedGameData loaded;
        CHECK(saveMgr.loadGame(id, loaded, err));
        chess::GameController resumed(fastCfg);
        CHECK(resumed.restoreFromSnapshot(loaded.snapshot));
        CHECK(resumed.getGame().isSinglePlayer());
        CHECK(resumed.getGame().isComputerTurn());
        CHECK(resumed.isComputerThinking());

        bool resumedApplied = false;
        const auto t0 = std::chrono::steady_clock::now();
        while (!resumedApplied && std::chrono::steady_clock::now() - t0 < std::chrono::seconds(5))
        {
            resumedApplied = resumed.update();
            if (!resumedApplied)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }
        CHECK(resumedApplied);
        CHECK(resumed.getGame().getCurrentTurn() == chess::PieceColor::White);
        CHECK(resumed.getGame().getMoveHistory().size() == 2);
    }
    std::filesystem::remove_all(tempRoot, ec);
}

void testControllerStopsAfterGameEndAndExecutesEnPassant()
{
    chess::ai::AISearchConfig fastCfg;
    fastCfg.mediumDepth = 2;
    fastCfg.expertDepth = 4;
    fastCfg.randomSeed = 13u;

    chess::GameController controller(fastCfg);

    // 1. Controller does NOT start AI worker when human move ends match in Checkmate
    {
        chess::GameSnapshot snap = controller.getGame().exportSnapshot();
        snap.gameMode = chess::GameMode::SinglePlayer;
        snap.difficulty = chess::Difficulty::Medium;
        snap.currentTurn = chess::PieceColor::White;
        snap.castlingRights = chess::CastlingRights{};
        snap.enPassantTarget.reset();
        snap.pieces = {
            {alg("g8"), chess::PieceType::King, chess::PieceColor::Black, true},
            {alg("f7"), chess::PieceType::Pawn, chess::PieceColor::Black, false},
            {alg("g7"), chess::PieceType::Pawn, chess::PieceColor::Black, false},
            {alg("h7"), chess::PieceType::Pawn, chess::PieceColor::Black, false},
            {alg("a1"), chess::PieceType::Rook, chess::PieceColor::White, false},
            {alg("g1"), chess::PieceType::King, chess::PieceColor::White, true}
        };
        CHECK(controller.restoreFromSnapshot(snap));
        CHECK(!controller.isComputerThinking());
        CHECK(controller.tryHumanMove(alg("a1"), alg("a8")));
        CHECK(controller.getGame().isGameOver());
        CHECK(controller.getGame().getStatus() == chess::GameStatus::Checkmate);
        CHECK(!controller.isComputerThinking());
        CHECK(!controller.update());
    }

    // 2. Controller does NOT start AI worker when human move ends match in Stalemate
    {
        controller.startNewGame(chess::GameMode::SinglePlayer, chess::Difficulty::Medium);
        chess::GameSnapshot snap = controller.getGame().exportSnapshot();
        snap.currentTurn = chess::PieceColor::White;
        snap.castlingRights = chess::CastlingRights{};
        snap.enPassantTarget.reset();
        snap.pieces = {
            {alg("h8"), chess::PieceType::King, chess::PieceColor::Black, true},
            {alg("f6"), chess::PieceType::King, chess::PieceColor::White, true},
            {alg("g5"), chess::PieceType::Queen, chess::PieceColor::White, true}
        };
        CHECK(controller.restoreFromSnapshot(snap));
        CHECK(controller.tryHumanMove(alg("g5"), alg("g6")));
        CHECK(controller.getGame().isGameOver());
        CHECK(controller.getGame().getStatus() == chess::GameStatus::Stalemate);
        CHECK(!controller.isComputerThinking());
        CHECK(!controller.update());
    }

    // 3. Computer executes forced En Passant capture via async GameController cleanly
    {
        controller.startNewGame(chess::GameMode::SinglePlayer, chess::Difficulty::Easy);
        chess::GameSnapshot snap = controller.getGame().exportSnapshot();
        snap.currentTurn = chess::PieceColor::White;
        snap.castlingRights = chess::CastlingRights{};
        snap.enPassantTarget.reset();
        snap.pieces = {
            {alg("a8"), chess::PieceType::King, chess::PieceColor::Black, true},
            {alg("a7"), chess::PieceType::Pawn, chess::PieceColor::Black, false},
            {alg("c4"), chess::PieceType::Pawn, chess::PieceColor::Black, true},
            {alg("c7"), chess::PieceType::King, chess::PieceColor::White, true},
            {alg("a6"), chess::PieceType::Pawn, chess::PieceColor::White, true},
            {alg("b2"), chess::PieceType::Pawn, chess::PieceColor::White, false},
            {alg("c3"), chess::PieceType::Knight, chess::PieceColor::White, true}
        };
        CHECK(controller.restoreFromSnapshot(snap));
        CHECK(controller.tryHumanMove(alg("b2"), alg("b4")));
        CHECK(controller.isComputerThinking());

        bool applied = false;
        const auto t0 = std::chrono::steady_clock::now();
        while (!applied && std::chrono::steady_clock::now() - t0 < std::chrono::seconds(5))
        {
            applied = controller.update();
            if (!applied)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }
        CHECK(applied);
        CHECK(controller.getGame().getBoard().isEmpty(alg("b4")));
        CHECK(controller.getGame().getBoard().getPiece(alg("b3")) != nullptr);
        CHECK(controller.getGame().getBoard().getPiece(alg("b3"))->getColor() == chess::PieceColor::Black);
        CHECK(controller.getGame().getPlayer2().getScore() == 1);
    }
}

} // namespace

int main()
{
    testEvaluatorValuesAndPriorities();
    testAllDifficultiesAndTacticalSearch();
    testAiSpecialMovesCheckAndPromotion();
    testAsyncControllerCancellationAndPersistence();
    testControllerStopsAfterGameEndAndExecutesEnPassant();

    if (g_failures > 0)
    {
        return 1;
    }

    std::cout << "All Chess AI and multithreaded controller tests passed.\n";
    return 0;
}
