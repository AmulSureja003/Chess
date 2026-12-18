#include "engine/Board.hpp"
#include "engine/ChessTypes.hpp"
#include "engine/Move.hpp"
#include "engine/MoveValidator.hpp"
#include "engine/Position.hpp"
#include "game/Game.hpp"
#include "game/GameRules.hpp"
#include "game/Player.hpp"
#include "pieces/Bishop.hpp"
#include "pieces/King.hpp"
#include "pieces/Knight.hpp"
#include "pieces/Pawn.hpp"
#include "pieces/Piece.hpp"
#include "pieces/Queen.hpp"
#include "pieces/Rook.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iostream>
#include <memory>
#include <sstream>

namespace
{

int g_failures = 0;

void check(bool condition, const char* expr, int line)
{
    if (!condition)
    {
        std::cerr << "Test failed at line " << line << ": " << expr << '\n';
        ++g_failures;
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

bool containsPos(const std::vector<chess::Position>& list, const chess::Position& target)
{
    return std::find(list.begin(), list.end(), target) != list.end();
}

void testTypesAndPositions()
{
    CHECK(chess::BOARD_SIZE == 8);
    CHECK(chess::oppositeColor(chess::PieceColor::White) == chess::PieceColor::Black);
    CHECK(chess::oppositeColor(chess::PieceColor::Black) == chess::PieceColor::White);

    const chess::Position e2{6, 4};
    CHECK(e2.isValid());
    CHECK(e2.toAlgebraic() == "e2");

    const chess::Position a8{0, 0};
    CHECK(a8.toAlgebraic() == "a8");

    const chess::Position invalid{-1, 8};
    CHECK(!invalid.isValid());
    CHECK(invalid.toAlgebraic() == "invalid");

    // Round-trip all 64 squares between (row, col) and algebraic coordinates
    for (int row = 0; row < chess::BOARD_SIZE; ++row)
    {
        for (int col = 0; col < chess::BOARD_SIZE; ++col)
        {
            const chess::Position pos{row, col};
            const std::string coord = pos.toAlgebraic();
            const auto parsed = chess::Position::fromAlgebraic(coord);
            CHECK(parsed.has_value());
            CHECK(*parsed == pos);
        }
    }

    // Uppercase chess notation and specific key squares
    const auto d1 = chess::Position::fromAlgebraic("D1");
    const auto d8 = chess::Position::fromAlgebraic("D8");
    CHECK(d1.has_value() && *d1 == (chess::Position{7, 3}));
    CHECK(d8.has_value() && *d8 == (chess::Position{0, 3}));

    // Invalid algebraic inputs
    CHECK(!chess::Position::fromAlgebraic("").has_value());
    CHECK(!chess::Position::fromAlgebraic("a0").has_value());
    CHECK(!chess::Position::fromAlgebraic("a9").has_value());
    CHECK(!chess::Position::fromAlgebraic("i1").has_value());
    CHECK(!chess::Position::fromAlgebraic("e22").has_value());
    CHECK(!chess::Position::fromAlgebraic("1a").has_value());

    const chess::Move m1{{6, 4}, {4, 4}, false, false, false, false, std::nullopt};
    const chess::Move m2{{6, 4}, {4, 4}};
    CHECK(m1 == m2);
}

void testInitialBoardArrangementAndQueries()
{
    chess::Board board;
    board.setupStandardBoard();

    // 32 pieces total: 16 white and 16 black
    CHECK(board.getTotalPieceCount() == 32);
    CHECK(board.getPieceCount(chess::PieceColor::White) == 16);
    CHECK(board.getPieceCount(chess::PieceColor::Black) == 16);

    // Back-rank piece order from file 'a' to 'h'
    const chess::PieceType expectedBackRank[chess::BOARD_SIZE] = {
        chess::PieceType::Rook, chess::PieceType::Knight, chess::PieceType::Bishop,
        chess::PieceType::Queen, chess::PieceType::King, chess::PieceType::Bishop,
        chess::PieceType::Knight, chess::PieceType::Rook
    };

    for (int col = 0; col < chess::BOARD_SIZE; ++col)
    {
        const chess::Piece* blackMajor = board.getPiece({0, col});
        const chess::Piece* blackPawn = board.getPiece({1, col});
        const chess::Piece* whitePawn = board.getPiece({6, col});
        const chess::Piece* whiteMajor = board.getPiece({7, col});

        CHECK(blackMajor != nullptr && blackMajor->getColor() == chess::PieceColor::Black);
        CHECK(blackMajor->getType() == expectedBackRank[col]);
        CHECK(blackPawn != nullptr && blackPawn->getColor() == chess::PieceColor::Black);
        CHECK(blackPawn->getType() == chess::PieceType::Pawn);

        CHECK(whitePawn != nullptr && whitePawn->getColor() == chess::PieceColor::White);
        CHECK(whitePawn->getType() == chess::PieceType::Pawn);
        CHECK(whiteMajor != nullptr && whiteMajor->getColor() == chess::PieceColor::White);
        CHECK(whiteMajor->getType() == expectedBackRank[col]);

        for (int emptyRow = 2; emptyRow <= 5; ++emptyRow)
        {
            CHECK(board.isEmpty({emptyRow, col}));
            CHECK(board.getPiece({emptyRow, col}) == nullptr);
        }
    }

    // Explicit Queen placement checks: White Queen on D1, Black Queen on D8
    const auto d1 = chess::Position::fromAlgebraic("D1");
    const auto d8 = chess::Position::fromAlgebraic("D8");
    CHECK(d1.has_value() && d8.has_value());

    const chess::Piece* whiteQueen = board.getPiece(*d1);
    const chess::Piece* blackQueen = board.getPiece(*d8);
    CHECK(whiteQueen != nullptr && whiteQueen->getType() == chess::PieceType::Queen &&
          whiteQueen->getColor() == chess::PieceColor::White);
    CHECK(blackQueen != nullptr && blackQueen->getType() == chess::PieceType::Queen &&
          blackQueen->getColor() == chess::PieceColor::Black);

    // Friendly and opponent piece detection
    CHECK(board.isFriendlyPiece(*d1, chess::PieceColor::White));
    CHECK(!board.isOpponentPiece(*d1, chess::PieceColor::White));
    CHECK(board.isOpponentPiece(*d8, chess::PieceColor::White));
    CHECK(!board.isFriendlyPiece(*d8, chess::PieceColor::White));
    CHECK(!board.isFriendlyPiece({4, 4}, chess::PieceColor::White));
    CHECK(!board.isOpponentPiece({4, 4}, chess::PieceColor::White));

    // Boundary and invalid position checks
    const chess::Position outOfBounds[] = {{-1, 0}, {0, -1}, {8, 0}, {0, 8}, {10, 10}};
    for (const auto& badPos : outOfBounds)
    {
        CHECK(!chess::Board::isWithinBounds(badPos));
        CHECK(board.getPiece(badPos) == nullptr);
        CHECK(!board.isEmpty(badPos));
        CHECK(!board.isFriendlyPiece(badPos, chess::PieceColor::White));
        CHECK(!board.isOpponentPiece(badPos, chess::PieceColor::White));
        CHECK(board.removePiece(badPos) == nullptr);
        CHECK(!board.movePiece(badPos, {4, 4}));
        CHECK(!board.movePiece({6, 4}, badPos));
    }

    // Board reset after modifications
    CHECK(board.movePiece({6, 4}, {4, 4}));
    CHECK(board.removePiece({0, 0}) != nullptr);
    CHECK(board.getTotalPieceCount() == 31);

    board.reset();
    CHECK(board.getTotalPieceCount() == 32);
    CHECK(board.getPieceCount(chess::PieceColor::White) == 16);
    CHECK(board.getPieceCount(chess::PieceColor::Black) == 16);
    CHECK(board.isEmpty({4, 4}));
    CHECK(board.getPiece({6, 4}) != nullptr && !board.getPiece({6, 4})->hasMoved());
    CHECK(board.getPiece({0, 0}) != nullptr);
}

void testPolymorphicPiecesAndDeepCopy()
{
    chess::Board original;
    original.setupStandardBoard();

    const chess::Piece* whiteQueen = original.getPiece({7, 3});
    CHECK(whiteQueen != nullptr);
    CHECK(whiteQueen->getType() == chess::PieceType::Queen);
    CHECK(whiteQueen->getColor() == chess::PieceColor::White);
    CHECK(whiteQueen->getPointValue() == 9);
    CHECK(!whiteQueen->hasMoved());

    // Verify deep copy independence (copy constructor and copy assignment)
    chess::Board copied(original);
    CHECK(copied.movePiece({6, 4}, {4, 4}));
    CHECK(original.getPiece({6, 4}) != nullptr);
    CHECK(original.getPiece({4, 4}) == nullptr);
    CHECK(copied.getPiece({4, 4}) != nullptr);
    CHECK(copied.getPiece({4, 4})->hasMoved());

    chess::Board assigned;
    assigned = copied;
    CHECK(assigned.getPiece({4, 4}) != nullptr);
    CHECK(assigned.getPiece({4, 4})->hasMoved());
    CHECK(assigned.movePiece({1, 4}, {3, 4}));
    CHECK(copied.getPiece({3, 4}) == nullptr);
}

void testPieceMovementPatterns()
{
    chess::Board board;

    // 1. PAWN: directions, 1/2-step, blocking, captures, attack separation, no king capture
    {
        board.clear();
        board.setPiece({6, 4}, std::make_unique<chess::Pawn>(chess::PieceColor::White)); // e2
        board.setPiece({5, 5}, std::make_unique<chess::Pawn>(chess::PieceColor::Black)); // f3
        board.setPiece({5, 3}, std::make_unique<chess::Pawn>(chess::PieceColor::White)); // d3 (friendly)
        const auto wMoves = board.getPiece({6, 4})->getPseudoLegalDestinations({6, 4}, board);
        CHECK(wMoves.size() == 3); // e3, e4, f3
        CHECK(containsPos(wMoves, {5, 4}));
        CHECK(containsPos(wMoves, {4, 4}));
        CHECK(containsPos(wMoves, {5, 5}));
        CHECK(!containsPos(wMoves, {5, 3}));

        // Pawn attack squares: strictly diagonal forward (even if empty or friendly), never forward
        const auto wAttacks = board.getPiece({6, 4})->getAttackSquares({6, 4}, board);
        CHECK(wAttacks.size() == 2);
        CHECK(containsPos(wAttacks, {5, 3}));
        CHECK(containsPos(wAttacks, {5, 5}));
        CHECK(!containsPos(wAttacks, {5, 4}));

        // Blocked two-square advance when square 2 steps ahead is occupied
        board.setPiece({4, 4}, std::make_unique<chess::Pawn>(chess::PieceColor::Black)); // e4
        const auto blockedTwo = board.getPiece({6, 4})->getPseudoLegalDestinations({6, 4}, board);
        CHECK(containsPos(blockedTwo, {5, 4}));
        CHECK(!containsPos(blockedTwo, {4, 4}));

        // Blocked one-square advance stops both 1-step and 2-step
        board.setPiece({5, 4}, std::make_unique<chess::Pawn>(chess::PieceColor::Black)); // e3
        const auto blockedOne = board.getPiece({6, 4})->getPseudoLegalDestinations({6, 4}, board);
        CHECK(!containsPos(blockedOne, {5, 4}));
        CHECK(!containsPos(blockedOne, {4, 4}));

        // Black pawn direction (+1) & non-start rank only 1 step
        board.clear();
        board.setPiece({1, 0}, std::make_unique<chess::Pawn>(chess::PieceColor::Black)); // a7
        const auto bStartMoves = board.getPiece({1, 0})->getPseudoLegalDestinations({1, 0}, board);
        CHECK(bStartMoves.size() == 2);
        CHECK(containsPos(bStartMoves, {2, 0}));
        CHECK(containsPos(bStartMoves, {3, 0}));
        const auto bEdgeAttacks = board.getPiece({1, 0})->getAttackSquares({1, 0}, board);
        CHECK(bEdgeAttacks.size() == 1); // Only b6 (col -1 is out of bounds)
        CHECK(containsPos(bEdgeAttacks, {2, 1}));

        board.setPiece({2, 2}, std::make_unique<chess::Pawn>(chess::PieceColor::Black)); // c6 (non-start)
        const auto bMidMoves = board.getPiece({2, 2})->getPseudoLegalDestinations({2, 2}, board);
        CHECK(bMidMoves.size() == 1);
        CHECK(containsPos(bMidMoves, {3, 2}));

        // Pawn cannot capture an enemy King, though it attacks the King's square
        board.clear();
        board.setPiece({4, 4}, std::make_unique<chess::Pawn>(chess::PieceColor::White));
        board.setPiece({3, 5}, std::make_unique<chess::King>(chess::PieceColor::Black));
        const auto noKingCap = board.getPiece({4, 4})->getPseudoLegalDestinations({4, 4}, board);
        CHECK(!containsPos(noKingCap, {3, 5}));
        const auto pawnKingAtk = board.getPiece({4, 4})->getAttackSquares({4, 4}, board);
        CHECK(containsPos(pawnKingAtk, {3, 5}));
    }

    // 2. KNIGHT: L-jumps, jumping over surrounding pieces, boundaries, no king capture
    {
        board.clear();
        board.setPiece({4, 4}, std::make_unique<chess::Knight>(chess::PieceColor::White));
        // Surround knight completely with friendly & enemy pieces on adjacent 8 squares
        for (int dr = -1; dr <= 1; ++dr)
        {
            for (int dc = -1; dc <= 1; ++dc)
            {
                if (dr != 0 || dc != 0)
                {
                    board.setPiece({4 + dr, 4 + dc},
                                   std::make_unique<chess::Pawn>(chess::PieceColor::White));
                }
            }
        }
        board.setPiece({2, 3}, std::make_unique<chess::Pawn>(chess::PieceColor::Black)); // enemy capture
        board.setPiece({2, 5}, std::make_unique<chess::Pawn>(chess::PieceColor::White)); // friendly block
        board.setPiece({6, 3}, std::make_unique<chess::King>(chess::PieceColor::Black)); // enemy King

        const auto knightMoves = board.getPiece({4, 4})->getPseudoLegalDestinations({4, 4}, board);
        CHECK(knightMoves.size() == 6); // 8 jumps minus friendly (2,5) and enemy King (6,3)
        CHECK(containsPos(knightMoves, {2, 3}));
        CHECK(!containsPos(knightMoves, {2, 5}));
        CHECK(!containsPos(knightMoves, {6, 3}));

        const auto knightAttacks = board.getPiece({4, 4})->getAttackSquares({4, 4}, board);
        CHECK(containsPos(knightAttacks, {6, 3})); // Still attacks King

        // Corner boundary
        board.setPiece({0, 0}, std::make_unique<chess::Knight>(chess::PieceColor::Black));
        CHECK(board.getPiece({0, 0})->getPseudoLegalDestinations({0, 0}, board).size() == 2);
    }

    // 3. ROOK: horizontal/vertical rays, blocking, captures, no king capture
    {
        board.clear();
        board.setPiece({4, 4}, std::make_unique<chess::Rook>(chess::PieceColor::White));
        board.setPiece({4, 6}, std::make_unique<chess::Pawn>(chess::PieceColor::White));
        board.setPiece({2, 4}, std::make_unique<chess::Pawn>(chess::PieceColor::Black));
        board.setPiece({4, 1}, std::make_unique<chess::King>(chess::PieceColor::Black));

        const auto rookMoves = board.getPiece({4, 4})->getPseudoLegalDestinations({4, 4}, board);
        CHECK(containsPos(rookMoves, {4, 5}));
        CHECK(!containsPos(rookMoves, {4, 6}));
        CHECK(!containsPos(rookMoves, {4, 7}));
        CHECK(containsPos(rookMoves, {2, 4}));
        CHECK(!containsPos(rookMoves, {1, 4}));
        CHECK(containsPos(rookMoves, {4, 2}));
        CHECK(!containsPos(rookMoves, {4, 1})); // Cannot capture enemy King
        CHECK(!containsPos(rookMoves, {4, 0})); // Blocked beyond King

        const auto rookAttacks = board.getPiece({4, 4})->getAttackSquares({4, 4}, board);
        CHECK(containsPos(rookAttacks, {4, 1})); // Attacks enemy King
    }

    // 4. BISHOP: diagonal rays, blocking, boundaries, no king capture
    {
        board.clear();
        board.setPiece({0, 0}, std::make_unique<chess::Bishop>(chess::PieceColor::Black));
        const auto openBishopMoves =
            board.getPiece({0, 0})->getPseudoLegalDestinations({0, 0}, board);
        CHECK(openBishopMoves.size() == 7);
        CHECK(containsPos(openBishopMoves, {7, 7}));

        board.setPiece({3, 3}, std::make_unique<chess::King>(chess::PieceColor::White));
        const auto blockedBishopMoves =
            board.getPiece({0, 0})->getPseudoLegalDestinations({0, 0}, board);
        CHECK(blockedBishopMoves.size() == 2); // (1,1), (2,2) — stops before enemy King
        CHECK(!containsPos(blockedBishopMoves, {3, 3}));
        CHECK(containsPos(board.getPiece({0, 0})->getAttackSquares({0, 0}, board), {3, 3}));
    }

    // 5. QUEEN: 8-way sliding, blocking, no king capture
    {
        board.clear();
        board.setPiece({3, 3}, std::make_unique<chess::Queen>(chess::PieceColor::White));
        const auto openQueenMoves =
            board.getPiece({3, 3})->getPseudoLegalDestinations({3, 3}, board);
        CHECK(openQueenMoves.size() == 27);

        board.setPiece({3, 5}, std::make_unique<chess::Pawn>(chess::PieceColor::White));
        board.setPiece({5, 5}, std::make_unique<chess::King>(chess::PieceColor::Black));
        const auto blockedQueenMoves =
            board.getPiece({3, 3})->getPseudoLegalDestinations({3, 3}, board);
        CHECK(!containsPos(blockedQueenMoves, {3, 5}));
        CHECK(!containsPos(blockedQueenMoves, {3, 6}));
        CHECK(containsPos(blockedQueenMoves, {4, 4}));
        CHECK(!containsPos(blockedQueenMoves, {5, 5}));
        CHECK(!containsPos(blockedQueenMoves, {6, 6}));
    }

    // 6. KING: 1-square in 8 directions, corner boundary, friendly block, no king capture
    {
        board.clear();
        board.setPiece({4, 4}, std::make_unique<chess::King>(chess::PieceColor::White));
        CHECK(board.getPiece({4, 4})->getPseudoLegalDestinations({4, 4}, board).size() == 8);

        board.setPiece({4, 5}, std::make_unique<chess::Pawn>(chess::PieceColor::White));
        board.setPiece({3, 4}, std::make_unique<chess::King>(chess::PieceColor::Black));
        board.setPiece({5, 4}, std::make_unique<chess::Pawn>(chess::PieceColor::Black));

        const auto kingMoves = board.getPiece({4, 4})->getPseudoLegalDestinations({4, 4}, board);
        CHECK(kingMoves.size() == 6);
        CHECK(!containsPos(kingMoves, {4, 5}));
        CHECK(!containsPos(kingMoves, {3, 4})); // Cannot capture enemy King
        CHECK(containsPos(kingMoves, {5, 4}));

        board.clear();
        board.setPiece({7, 0}, std::make_unique<chess::King>(chess::PieceColor::White));
        CHECK(board.getPiece({7, 0})->getPseudoLegalDestinations({7, 0}, board).size() == 3);

        // Out-of-bounds 'from' query returns empty safely
        CHECK(board.getPiece({7, 0})->getPseudoLegalDestinations({-1, 0}, board).empty());
        CHECK(board.getPiece({7, 0})->getAttackSquares({8, 8}, board).empty());
    }
}

void testPinAndCheckValidation()
{
    const chess::MoveValidator validator;
    chess::Board board;

    // 1. Pinned Rook: can move along pin line and capture pinner, cannot move off pin line
    {
        board.clear();
        board.setPiece({7, 4}, std::make_unique<chess::King>(chess::PieceColor::White));
        board.setPiece({6, 4}, std::make_unique<chess::Rook>(chess::PieceColor::White));
        board.setPiece({0, 4}, std::make_unique<chess::Rook>(chess::PieceColor::Black));
        board.setPiece({0, 0}, std::make_unique<chess::King>(chess::PieceColor::Black));

        CHECK(!validator.isKingInCheck(board, chess::PieceColor::White));
        CHECK(!validator.isLegalMove(board, {6, 4}, {6, 3}, chess::PieceColor::White)); // Off pin line
        CHECK(validator.isLegalMove(board, {6, 4}, {3, 4}, chess::PieceColor::White));  // Along pin line
        CHECK(validator.isLegalMove(board, {6, 4}, {0, 4}, chess::PieceColor::White));  // Capture pinner
    }

    // 2. Diagonal pin on Knight & self-check King movement / defended capture / adjacent Kings
    {
        board.clear();
        board.setPiece({4, 4}, std::make_unique<chess::King>(chess::PieceColor::White)); // e4
        board.setPiece({3, 3}, std::make_unique<chess::Knight>(chess::PieceColor::White)); // d5
        board.setPiece({1, 1}, std::make_unique<chess::Bishop>(chess::PieceColor::Black)); // b7
        board.setPiece({2, 4}, std::make_unique<chess::King>(chess::PieceColor::Black)); // e6
        // Black pawn at d4 is defended by Black Rook at a4; Black Rook at f1 attacks the f-file
        board.setPiece({4, 3}, std::make_unique<chess::Pawn>(chess::PieceColor::Black)); // d4
        board.setPiece({4, 0}, std::make_unique<chess::Rook>(chess::PieceColor::Black)); // a4
        board.setPiece({7, 5}, std::make_unique<chess::Rook>(chess::PieceColor::Black)); // f1

        // Pinned Knight on d5 has 0 legal moves (cannot stay on diagonal)
        CHECK(validator.getLegalMoves(board, {3, 3}).empty());

        // White King at e4 cannot move to d5/e5/f5 (adjacent to Black King at e6)
        CHECK(!validator.isLegalMove(board, {4, 4}, {3, 3}, chess::PieceColor::White));
        CHECK(!validator.isLegalMove(board, {4, 4}, {3, 4}, chess::PieceColor::White));
        CHECK(!validator.isLegalMove(board, {4, 4}, {3, 5}, chess::PieceColor::White));

        // White King cannot capture defended d4 pawn, step onto f4 (f1 Rook), or e3 (d4 Pawn)
        CHECK(!validator.isLegalMove(board, {4, 4}, {4, 3}, chess::PieceColor::White));
        CHECK(!validator.isLegalMove(board, {4, 4}, {4, 5}, chess::PieceColor::White));
        CHECK(!validator.isLegalMove(board, {4, 4}, {5, 4}, chess::PieceColor::White));

        // White King can safely move to d3 (5,3)
        CHECK(validator.isLegalMove(board, {4, 4}, {5, 3}, chess::PieceColor::White));
    }

    // 3. Discovered check (valid when exposing opponent's king; rejected when exposing own king)
    {
        board.clear();
        board.setPiece({7, 4}, std::make_unique<chess::King>(chess::PieceColor::White)); // e1
        board.setPiece({5, 4}, std::make_unique<chess::Knight>(chess::PieceColor::White)); // e3
        board.setPiece({4, 4}, std::make_unique<chess::Rook>(chess::PieceColor::White)); // e4
        board.setPiece({0, 4}, std::make_unique<chess::King>(chess::PieceColor::Black)); // e8

        // Moving Knight off e3->c4 discovers check from White Rook e4 onto Black King e8
        CHECK(validator.isLegalMove(board, {5, 4}, {4, 2}, chess::PieceColor::White));
        chess::Board afterDiscovered(board);
        CHECK(afterDiscovered.movePiece({5, 4}, {4, 2}));
        CHECK(validator.isKingInCheck(afterDiscovered, chess::PieceColor::Black));

        // Conversely, replace White Rook at e4 with Black Rook -> moving Knight e3->c4 exposes White King!
        board.setPiece({4, 4}, std::make_unique<chess::Rook>(chess::PieceColor::Black));
        CHECK(!validator.isLegalMove(board, {5, 4}, {4, 2}, chess::PieceColor::White));
    }

    // 4. Double check: ONLY King moves to safe squares are legal
    {
        board.clear();
        board.setPiece({0, 4}, std::make_unique<chess::King>(chess::PieceColor::Black)); // e8
        board.setPiece({1, 6}, std::make_unique<chess::Knight>(chess::PieceColor::White)); // g7 (checks e8)
        board.setPiece({4, 4}, std::make_unique<chess::Rook>(chess::PieceColor::White)); // e4 (checks e8)
        board.setPiece({0, 0}, std::make_unique<chess::Rook>(chess::PieceColor::Black)); // a8 (could block e8? No!)
        board.setPiece({2, 6}, std::make_unique<chess::Rook>(chess::PieceColor::Black)); // g6 (could capture g7? No!)
        board.setPiece({7, 4}, std::make_unique<chess::King>(chess::PieceColor::White)); // e1

        CHECK(validator.isKingInCheck(board, chess::PieceColor::Black));
        CHECK(validator.isDoubleCheck(board, chess::PieceColor::Black));

        // Neither Black Rook may move to capture g7 or interpose on e7/e6 because the other check remains
        CHECK(validator.getLegalMoves(board, {0, 0}).empty());
        CHECK(validator.getLegalMoves(board, {2, 6}).empty());

        // Black King cannot step onto e7 (attacked by Rook), but can escape to d8 or f8
        CHECK(!validator.isLegalMove(board, {0, 4}, {1, 4}, chess::PieceColor::Black));
        CHECK(validator.isLegalMove(board, {0, 4}, {0, 3}, chess::PieceColor::Black));
        CHECK(validator.isLegalMove(board, {0, 4}, {0, 5}, chess::PieceColor::Black));
    }

    // 5. Legal escapes from single check (evade, capture checker, block slider; cannot block Knight)
    {
        board.clear();
        board.setPiece({7, 4}, std::make_unique<chess::King>(chess::PieceColor::White)); // e1
        board.setPiece({3, 4}, std::make_unique<chess::Rook>(chess::PieceColor::Black)); // e5 (checking)
        board.setPiece({5, 2}, std::make_unique<chess::Bishop>(chess::PieceColor::White)); // c3 (can block e5? e5->e1: c3->e5 captures! c3->e1? no, c3->d2? Wait: c3 (5,2) -> e5 (3,4) captures! c3->e1 not needed, c3->d4? Wait: d4 (4,3) is not on e-file! c3->e3? Bishop doesn't move orthogonally; put White Rook at a3 (5,0) to block at e3 (5,4)!)
        board.setPiece({5, 7}, std::make_unique<chess::Rook>(chess::PieceColor::White)); // h3 (blocks at e3)
        board.setPiece({6, 0}, std::make_unique<chess::Pawn>(chess::PieceColor::White)); // a2 (irrelevant)
        board.setPiece({0, 0}, std::make_unique<chess::King>(chess::PieceColor::Black)); // a8

        CHECK(validator.isKingInCheck(board, chess::PieceColor::White));
        CHECK(!validator.isDoubleCheck(board, chess::PieceColor::White));

        // Capture checker (Bishop c3->e5) is legal
        CHECK(validator.isLegalMove(board, {5, 2}, {3, 4}, chess::PieceColor::White));
        // Interpose/block checker (Rook h3->e3) is legal
        CHECK(validator.isLegalMove(board, {5, 7}, {5, 4}, chess::PieceColor::White));
        // King evade (e1->d1) is legal, but e1->e2 stays on check ray -> illegal
        CHECK(validator.isLegalMove(board, {7, 4}, {7, 3}, chess::PieceColor::White));
        CHECK(!validator.isLegalMove(board, {7, 4}, {6, 4}, chess::PieceColor::White));
        // Unrelated pawn push a2->a3 does not resolve check -> illegal
        CHECK(validator.getLegalMoves(board, {6, 0}).empty());
    }
}

void testInvalidMovesLeaveGameStateUntouched()
{
    chess::Game game(chess::Difficulty::Medium);

    // Play 1. e4 d5 2. exd5 so White has score = 1 and 1 captured pawn, and it is Black's turn
    CHECK(game.makeMove({6, 4}, {4, 4}));
    CHECK(game.makeMove({1, 3}, {3, 3}));
    CHECK(game.makeMove({4, 4}, {3, 3}));

    const int whiteScoreBefore = game.getPlayer(chess::PieceColor::White).getScore();
    const int blackScoreBefore = game.getPlayer(chess::PieceColor::Black).getScore();
    const int totalPiecesBefore = game.getBoard().getTotalPieceCount();
    const chess::PieceColor turnBefore = game.getCurrentTurn();
    const chess::GameStatus statusBefore = game.getStatus();
    const chess::GameState stateBefore = game.getState();

    CHECK(turnBefore == chess::PieceColor::Black);
    CHECK(whiteScoreBefore == 1);

    // Attempt several invalid moves:
    CHECK(!game.makeMove({-1, 0}, {2, 0}));  // Out-of-bounds source
    CHECK(!game.makeMove({1, 0}, {8, 0}));   // Out-of-bounds destination
    CHECK(!game.makeMove({4, 4}, {3, 4}));   // Empty source square
    CHECK(!game.makeMove({3, 3}, {2, 3}));   // Wrong player's piece (White pawn on Black's turn)
    CHECK(!game.makeMove({0, 1}, {0, 2}));   // Illegal Knight move pattern
    CHECK(!game.makeMove({1, 4}, {1, 4}));   // Same source and destination

    // Confirm simulated legal move queries also do not alter live board
    CHECK(!game.getLegalDestinations({1, 4}).empty());

    // Live game state must be completely unchanged
    CHECK(game.getPlayer(chess::PieceColor::White).getScore() == whiteScoreBefore);
    CHECK(game.getPlayer(chess::PieceColor::Black).getScore() == blackScoreBefore);
    CHECK(game.getPlayer(chess::PieceColor::White).getCapturedPieces().size() == 1);
    CHECK(game.getPlayer(chess::PieceColor::Black).getCapturedPieces().empty());
    CHECK(game.getBoard().getTotalPieceCount() == totalPiecesBefore);
    CHECK(game.getCurrentTurn() == turnBefore);
    CHECK(game.getStatus() == statusBefore);
    CHECK(game.getState() == stateBefore);
    CHECK(game.getBoard().getPiece({1, 4}) != nullptr);
    CHECK(!game.getBoard().getPiece({1, 4})->hasMoved());
}

void testGameFlowScoringAndFoolsMate()
{
    chess::Game game(chess::GameMode::Multiplayer);
    CHECK(!game.getDifficulty().has_value());
    CHECK(game.isMoveHighlightingEnabled());
    CHECK(game.getCurrentTurn() == chess::PieceColor::White);
    CHECK(game.getState() == chess::GameState::Playing);
    CHECK(game.getStatus() == chess::GameStatus::InProgress);

    // Single Player Expert disables move highlighting; Easy/Medium enable it
    chess::Game expertGame(chess::GameMode::SinglePlayer, chess::Difficulty::Expert);
    CHECK(expertGame.getDifficulty() == chess::Difficulty::Expert);
    CHECK(!expertGame.isMoveHighlightingEnabled());

    // Passing any difficulty to Multiplayer ignores it and always enables move highlighting
    chess::Game mpNormalized(chess::Difficulty::Expert, chess::GameMode::Multiplayer);
    CHECK(!mpNormalized.getDifficulty().has_value());
    CHECK(mpNormalized.isMoveHighlightingEnabled());

    // Fool's Mate: 1. f3 e5 2. g4 Qh4#
    CHECK(game.makeMove({6, 5}, {5, 5})); // f2 -> f3
    CHECK(game.getCurrentTurn() == chess::PieceColor::Black);

    CHECK(game.makeMove({1, 4}, {3, 4})); // e7 -> e5
    CHECK(game.makeMove({6, 6}, {4, 6})); // g2 -> g4
    CHECK(game.makeMove({0, 3}, {4, 7})); // Qd8 -> h4#

    CHECK(game.getStatus() == chess::GameStatus::Checkmate);
    CHECK(game.getState() == chess::GameState::GameOver);
    CHECK(game.getLegalDestinations({6, 4}).empty());

    // Capture & Player score verification
    game.startNewGame(chess::Difficulty::Medium);
    CHECK(game.isMoveHighlightingEnabled());
    CHECK(game.makeMove({6, 4}, {4, 4})); // e2 -> e4
    CHECK(game.makeMove({1, 3}, {3, 3})); // d7 -> d5
    CHECK(game.makeMove({4, 4}, {3, 3})); // exd5 (captures black pawn worth 1)

    const chess::Player& white = game.getPlayer(chess::PieceColor::White);
    CHECK(white.getScore() == 1);
    CHECK(white.getCapturedPieces().size() == 1);
    CHECK(white.getCapturedPieces()[0] == chess::PieceType::Pawn);

    game.reset();
    CHECK(game.getPlayer(chess::PieceColor::White).getScore() == 0);
    CHECK(game.getPlayer(chess::PieceColor::White).getCapturedPieces().empty());
    CHECK(game.getCurrentTurn() == chess::PieceColor::White);
}

void testCastlingRules()
{
    const chess::MoveValidator validator;

    // 1. Legal White kingside castling in a real Game sequence
    {
        chess::Game game(chess::Difficulty::Medium);
        CHECK(game.makeMove({6, 4}, {4, 4})); // e2->e4
        CHECK(game.makeMove({1, 4}, {3, 4})); // e7->e5
        CHECK(game.makeMove({7, 6}, {5, 5})); // Ng1->f3
        CHECK(game.makeMove({0, 1}, {2, 2})); // Nb8->c6
        CHECK(game.makeMove({7, 5}, {4, 2})); // Bf1->c4
        CHECK(game.makeMove({0, 6}, {2, 5})); // Ng8->f6

        // White King on e1 can now castle kingside (g1 = {7, 6})
        const auto kingDests = game.getLegalDestinations({7, 4});
        CHECK(containsPos(kingDests, {7, 6}));
        CHECK(game.makeMove({7, 4}, {7, 6}));

        const chess::Piece* king = game.getBoard().getPiece({7, 6});
        const chess::Piece* rook = game.getBoard().getPiece({7, 5});
        CHECK(king != nullptr && king->getType() == chess::PieceType::King && king->hasMoved());
        CHECK(rook != nullptr && rook->getType() == chess::PieceType::Rook && rook->hasMoved());
        CHECK(game.getBoard().isEmpty({7, 4}));
        CHECK(game.getBoard().isEmpty({7, 7}));
        CHECK(!game.getBoard().canCastle(chess::PieceColor::White, true));
        CHECK(!game.getBoard().canCastle(chess::PieceColor::White, false));
    }

    // 2. Queenside castling (including b1/b8 attacked still allowed, b1/b8 occupied blocked)
    {
        chess::Board board;
        board.setPiece({7, 4}, std::make_unique<chess::King>(chess::PieceColor::White));
        board.setPiece({7, 0}, std::make_unique<chess::Rook>(chess::PieceColor::White));
        board.setPiece({0, 4}, std::make_unique<chess::King>(chess::PieceColor::Black));
        board.setPiece({0, 0}, std::make_unique<chess::Rook>(chess::PieceColor::Black));
        board.setPiece({0, 7}, std::make_unique<chess::Rook>(chess::PieceColor::Black));
        board.setCastlingRight(chess::PieceColor::White, false, true);
        board.setCastlingRight(chess::PieceColor::Black, true, true);
        board.setCastlingRight(chess::PieceColor::Black, false, true);

        // Attacking b1 ({7, 1}) with Black Rook at b8? Put a Black Bishop at {5, 3} (d3) or Rook at {3, 1} (b5)
        board.setPiece({3, 1}, std::make_unique<chess::Rook>(chess::PieceColor::Black)); // attacks b1 only
        CHECK(validator.isLegalMove(board, {7, 4}, {7, 2}, chess::PieceColor::White));

        // Blocking b1 prevents queenside castling
        board.setPiece({7, 1}, std::make_unique<chess::Knight>(chess::PieceColor::White));
        CHECK(!validator.isLegalMove(board, {7, 4}, {7, 2}, chess::PieceColor::White));
        board.removePiece({7, 1});

        // Black can castle both sides
        CHECK(validator.isLegalMove(board, {0, 4}, {0, 6}, chess::PieceColor::Black));
        CHECK(validator.isLegalMove(board, {0, 4}, {0, 2}, chess::PieceColor::Black));
    }

    // 3. Cannot castle while in check, through check, or into check
    {
        chess::Board board;
        board.setPiece({7, 4}, std::make_unique<chess::King>(chess::PieceColor::White));
        board.setPiece({7, 7}, std::make_unique<chess::Rook>(chess::PieceColor::White));
        board.setPiece({0, 0}, std::make_unique<chess::King>(chess::PieceColor::Black));
        board.setCastlingRight(chess::PieceColor::White, true, true);

        // In check on e1 -> castling forbidden
        board.setPiece({3, 4}, std::make_unique<chess::Rook>(chess::PieceColor::Black));
        CHECK(!validator.isLegalMove(board, {7, 4}, {7, 6}, chess::PieceColor::White));
        board.removePiece({3, 4});

        // Crossing attacked f1 ({7, 5}) -> castling forbidden
        board.setPiece({3, 5}, std::make_unique<chess::Rook>(chess::PieceColor::Black));
        CHECK(!validator.isLegalMove(board, {7, 4}, {7, 6}, chess::PieceColor::White));
        board.removePiece({3, 5});

        // Finishing on attacked g1 ({7, 6}) -> castling forbidden
        board.setPiece({3, 6}, std::make_unique<chess::Rook>(chess::PieceColor::Black));
        CHECK(!validator.isLegalMove(board, {7, 4}, {7, 6}, chess::PieceColor::White));
    }

    // 4. Permanent revocation when king moves, rook moves, or rook is captured on corner
    {
        chess::Board board;
        board.setPiece({7, 4}, std::make_unique<chess::King>(chess::PieceColor::White));
        board.setPiece({7, 7}, std::make_unique<chess::Rook>(chess::PieceColor::White));
        board.setPiece({7, 0}, std::make_unique<chess::Rook>(chess::PieceColor::White));
        board.setPiece({0, 4}, std::make_unique<chess::King>(chess::PieceColor::Black));
        board.setCastlingRight(chess::PieceColor::White, true, true);
        board.setCastlingRight(chess::PieceColor::White, false, true);

        // Move h1 rook away and back -> kingside permanently lost, queenside preserved
        CHECK(board.movePiece({7, 7}, {6, 7}));
        CHECK(board.movePiece({6, 7}, {7, 7}));
        CHECK(!board.canCastle(chess::PieceColor::White, true));
        CHECK(!validator.isLegalMove(board, {7, 4}, {7, 6}, chess::PieceColor::White));
        CHECK(board.canCastle(chess::PieceColor::White, false));
        CHECK(validator.isLegalMove(board, {7, 4}, {7, 2}, chess::PieceColor::White));

        // Move king away and back -> queenside also permanently lost
        CHECK(board.movePiece({7, 4}, {6, 4}));
        CHECK(board.movePiece({6, 4}, {7, 4}));
        CHECK(!board.canCastle(chess::PieceColor::White, false));
        CHECK(!validator.isLegalMove(board, {7, 4}, {7, 2}, chess::PieceColor::White));

        // Capturing rook on h1 revokes kingside right permanently even if replaced later
        board.clear();
        board.setPiece({7, 4}, std::make_unique<chess::King>(chess::PieceColor::White));
        board.setPiece({7, 7}, std::make_unique<chess::Rook>(chess::PieceColor::White));
        board.setPiece({0, 4}, std::make_unique<chess::King>(chess::PieceColor::Black));
        board.setPiece({5, 7}, std::make_unique<chess::Rook>(chess::PieceColor::Black));
        board.setCastlingRight(chess::PieceColor::White, true, true);

        CHECK(board.movePiece({5, 7}, {7, 7})); // Black rook captures White h1 rook
        CHECK(!board.canCastle(chess::PieceColor::White, true));
        board.setPiece({7, 7}, std::make_unique<chess::Rook>(chess::PieceColor::White));
        CHECK(!board.canCastle(chess::PieceColor::White, true));
        CHECK(!validator.isLegalMove(board, {7, 4}, {7, 6}, chess::PieceColor::White));
    }
}

void testEnPassantRules()
{
    // 1. Immediate en passant capture removes adjacent pawn & awards 1 point
    {
        chess::Game game(chess::Difficulty::Medium);
        CHECK(game.makeMove({6, 4}, {4, 4})); // e2->e4
        CHECK(game.makeMove({1, 0}, {2, 0})); // a7->a6
        CHECK(game.makeMove({4, 4}, {3, 4})); // e4->e5
        CHECK(game.makeMove({1, 3}, {3, 3})); // d7->d5 (double push)

        // White pawn at e5 ({3,4}) can capture en passant to d6 ({2,3})
        CHECK(containsPos(game.getLegalDestinations({3, 4}), {2, 3}));
        CHECK(game.makeMove({3, 4}, {2, 3}));

        CHECK(game.getBoard().isEmpty({3, 3})); // d5 black pawn removed
        const chess::Piece* whitePawn = game.getBoard().getPiece({2, 3});
        CHECK(whitePawn != nullptr && whitePawn->getColor() == chess::PieceColor::White &&
              whitePawn->getType() == chess::PieceType::Pawn);
        CHECK(game.getPlayer(chess::PieceColor::White).getScore() == 1);
        CHECK(game.getPlayer(chess::PieceColor::White).getCapturedPieces().size() == 1);
        CHECK(game.getPlayer(chess::PieceColor::White).getCapturedPieces()[0] == chess::PieceType::Pawn);
    }

    // 2. En passant expires if not taken on the immediately following turn
    {
        chess::Game game(chess::Difficulty::Medium);
        CHECK(game.makeMove({6, 4}, {4, 4})); // e2->e4
        CHECK(game.makeMove({1, 0}, {2, 0})); // a7->a6
        CHECK(game.makeMove({4, 4}, {3, 4})); // e4->e5
        CHECK(game.makeMove({1, 3}, {3, 3})); // d7->d5

        // White plays a different move instead of en passant
        CHECK(game.makeMove({6, 0}, {5, 0})); // a2->a3
        CHECK(game.makeMove({1, 7}, {2, 7})); // h7->h6
        CHECK(!containsPos(game.getLegalDestinations({3, 4}), {2, 3}));
        CHECK(!game.makeMove({3, 4}, {2, 3}));
    }

    // 3. Horizontal discovered-check pin prevents illegal en passant
    {
        const chess::MoveValidator validator;
        chess::Board board;
        board.setPiece({3, 0}, std::make_unique<chess::King>(chess::PieceColor::White)); // a5
        board.setPiece({3, 3}, std::make_unique<chess::Pawn>(chess::PieceColor::White)); // d5
        board.setPiece({1, 4}, std::make_unique<chess::Pawn>(chess::PieceColor::Black)); // e7
        board.setPiece({3, 7}, std::make_unique<chess::Rook>(chess::PieceColor::Black)); // h5
        board.setPiece({0, 4}, std::make_unique<chess::King>(chess::PieceColor::Black)); // e8

        CHECK(board.movePiece({1, 4}, {3, 4})); // e7->e5 sets epTarget = e6 ({2,4})
        CHECK(board.getEnPassantTarget() == (chess::Position{2, 4}));
        CHECK(!validator.isLegalMove(board, {3, 3}, {2, 4}, chess::PieceColor::White));
    }

    // 4. En passant used as a legal check escape
    {
        const chess::MoveValidator validator;
        chess::Board board;
        board.setPiece({4, 2}, std::make_unique<chess::King>(chess::PieceColor::White)); // c4
        board.setPiece({3, 2}, std::make_unique<chess::Pawn>(chess::PieceColor::White)); // c5
        board.setPiece({1, 3}, std::make_unique<chess::Pawn>(chess::PieceColor::Black)); // d7
        board.setPiece({0, 0}, std::make_unique<chess::King>(chess::PieceColor::Black)); // a8

        CHECK(board.movePiece({1, 3}, {3, 3})); // d7->d5 checks White King on c4
        CHECK(validator.isKingInCheck(board, chess::PieceColor::White));
        CHECK(validator.isLegalMove(board, {3, 2}, {2, 3}, chess::PieceColor::White));
    }
}

void testPawnPromotionRules()
{
    // 1. Promotion combined with capture on a8: turn waits until completePromotion(), finalizes once
    {
        chess::Game game(chess::Difficulty::Medium);
        CHECK(game.makeMove({6, 1}, {4, 1})); // 1. b4
        CHECK(game.makeMove({1, 0}, {3, 0})); // 1... a5
        CHECK(game.makeMove({4, 1}, {3, 0})); // 2. bxa5 (score = 1)
        CHECK(game.makeMove({0, 1}, {2, 2})); // 2... Nc6
        CHECK(game.makeMove({3, 0}, {2, 0})); // 3. a6
        CHECK(game.makeMove({2, 2}, {4, 1})); // 3... Nb4
        CHECK(game.makeMove({2, 0}, {1, 1})); // 4. axb7 (score = 2)
        CHECK(game.makeMove({4, 1}, {3, 3})); // 4... Nd5 (safe square, does not check e1)
        CHECK(game.makeMove({1, 1}, {0, 0})); // 5. bxa8=promotion! Captures Black Rook (score = 7)

        CHECK(game.hasPendingPromotion());
        CHECK(game.getState() == chess::GameState::PromotionPending);
        CHECK(game.getPendingPromotionSquare() == (chess::Position{0, 0}));
        CHECK(game.getCurrentTurn() == chess::PieceColor::White); // Turn must NOT change yet!
        CHECK(game.getPlayer(chess::PieceColor::White).getScore() == 7);

        // Other moves and invalid promotion types must be rejected while promotion is pending
        CHECK(!game.makeMove({6, 4}, {4, 4}));
        CHECK(game.getLegalDestinations({6, 4}).empty());
        CHECK(!game.completePromotion(chess::PieceType::Pawn));
        CHECK(!game.completePromotion(chess::PieceType::King));

        // Promote to Queen -> replaces pawn, switches turn to Black, delivers check to c8/d8? (Actually b8 has Bishop)
        CHECK(game.completePromotion(chess::PieceType::Queen));
        CHECK(!game.hasPendingPromotion());
        CHECK(game.getState() == chess::GameState::Playing);
        CHECK(game.getCurrentTurn() == chess::PieceColor::Black);

        const chess::Piece* promoted = game.getBoard().getPiece({0, 0});
        CHECK(promoted != nullptr && promoted->getType() == chess::PieceType::Queen &&
              promoted->getColor() == chess::PieceColor::White && promoted->hasMoved());

        // Finalize only once: second call must fail
        CHECK(!game.completePromotion(chess::PieceType::Rook));
    }

    // 2. Verify promotion to Queen, Rook, Bishop, and Knight (both White row 0 and Black row 7)
    for (chess::PieceType choice :
         {chess::PieceType::Queen, chess::PieceType::Rook, chess::PieceType::Bishop, chess::PieceType::Knight})
    {
        chess::Board board;
        board.setPiece({1, 4}, std::make_unique<chess::Pawn>(chess::PieceColor::White));
        CHECK(board.movePiece({1, 4}, {0, 4}));
        CHECK(board.promotePawn({0, 4}, choice));
        const chess::Piece* whitePromoted = board.getPiece({0, 4});
        CHECK(whitePromoted != nullptr && whitePromoted->getType() == choice &&
              whitePromoted->getColor() == chess::PieceColor::White && whitePromoted->hasMoved());

        board.setPiece({6, 2}, std::make_unique<chess::Pawn>(chess::PieceColor::Black));
        CHECK(board.movePiece({6, 2}, {7, 2}));
        CHECK(board.promotePawn({7, 2}, choice));
        const chess::Piece* blackPromoted = board.getPiece({7, 2});
        CHECK(blackPromoted != nullptr && blackPromoted->getType() == choice &&
              blackPromoted->getColor() == chess::PieceColor::Black && blackPromoted->hasMoved());
    }
}

void testCheckAndCheckmateResult()
{
    chess::Game game(chess::Difficulty::Medium);
    CHECK(!game.isGameOver());
    CHECK(!game.getWinner().has_value());
    CHECK(!game.getLoser().has_value());
    CHECK(game.getDrawReason() == chess::DrawReason::None);

    // Scholar's style check (non-mate) -> GameStatus::Check
    CHECK(game.makeMove({6, 4}, {4, 4})); // 1. e4
    CHECK(game.makeMove({1, 4}, {3, 4})); // 1... e5
    CHECK(game.makeMove({7, 3}, {3, 7})); // 2. Qh5
    CHECK(game.makeMove({1, 6}, {2, 6})); // 2... g6
    CHECK(game.makeMove({3, 7}, {3, 4})); // 3. Qxe5+
    CHECK(game.getStatus() == chess::GameStatus::Check);
    CHECK(!game.isGameOver());
    CHECK(!game.getWinner().has_value());

    // Fool's Mate -> Checkmate with winner/loser and moves locked
    game.reset();
    CHECK(game.makeMove({6, 5}, {5, 5})); // 1. f3
    CHECK(game.makeMove({1, 4}, {3, 4})); // 1... e5
    CHECK(game.makeMove({6, 6}, {4, 6})); // 2. g4
    CHECK(game.makeMove({0, 3}, {4, 7})); // 2... Qh4#

    CHECK(game.isGameOver());
    CHECK(game.getStatus() == chess::GameStatus::Checkmate);
    CHECK(game.getDrawReason() == chess::DrawReason::None);
    CHECK(game.getWinner() == chess::PieceColor::Black);
    CHECK(game.getLoser() == chess::PieceColor::White);
    CHECK(!game.makeMove({6, 4}, {4, 4})); // Moves disabled after game over
}

void testStalemateResult()
{
    // Sam Loyd's 10-move stalemate from the standard starting position
    chess::Game game(chess::Difficulty::Medium);
    const std::pair<const char*, const char*> moves[] = {
        {"e2", "e3"}, {"a7", "a5"},
        {"d1", "h5"}, {"a8", "a6"},
        {"h5", "a5"}, {"h7", "h5"},
        {"h2", "h4"}, {"a6", "h6"},
        {"a5", "c7"}, {"f7", "f6"},
        {"c7", "d7"}, {"e8", "f7"},
        {"d7", "b7"}, {"d8", "d3"},
        {"b7", "b8"}, {"d3", "h7"},
        {"b8", "c8"}, {"f7", "g6"},
        {"c8", "e6"}
    };

    for (const auto& [fromStr, toStr] : moves)
    {
        const auto from = chess::Position::fromAlgebraic(fromStr);
        const auto to = chess::Position::fromAlgebraic(toStr);
        CHECK(from.has_value() && to.has_value());
        CHECK(game.makeMove(*from, *to));
    }

    CHECK(game.isGameOver());
    CHECK(game.getStatus() == chess::GameStatus::Stalemate);
    CHECK(game.getDrawReason() == chess::DrawReason::Stalemate);
    CHECK(!game.getWinner().has_value());
    CHECK(!game.getLoser().has_value());
    CHECK(!game.makeMove(*chess::Position::fromAlgebraic("g6"),
                         *chess::Position::fromAlgebraic("f7")));
}

void testRepetitionAndPositionIdentity()
{
    const chess::GameRules rules;
    const chess::MoveValidator validator;

    // 1. Castling rights affect position identity even when pieces return to starting squares
    {
        chess::Board b1;
        b1.setupStandardBoard();
        const std::string initialKey = rules.buildPositionKey(b1, chess::PieceColor::White, validator);

        CHECK(b1.movePiece({7, 6}, {5, 5})); // Ng1-f3
        CHECK(b1.movePiece({0, 6}, {2, 5})); // Ng8-f6
        CHECK(b1.movePiece({7, 7}, {7, 6})); // Rh1-g1 (loses WK castling right)
        CHECK(b1.movePiece({0, 7}, {0, 6})); // Rh8-g8 (loses BK castling right)
        CHECK(b1.movePiece({7, 6}, {7, 7})); // Rg1-h1
        CHECK(b1.movePiece({0, 6}, {0, 7})); // Rg8-h8
        CHECK(b1.movePiece({5, 5}, {7, 6})); // Nf3-g1
        CHECK(b1.movePiece({2, 5}, {0, 6})); // Nf6-g8

        const std::string lostRightsKey = rules.buildPositionKey(b1, chess::PieceColor::White, validator);
        CHECK(initialKey != lostRightsKey);
    }

    // 2. En passant enters position key ONLY when legally capturable
    {
        chess::Board b;
        b.setPiece({7, 4}, std::make_unique<chess::King>(chess::PieceColor::White));
        b.setPiece({0, 4}, std::make_unique<chess::King>(chess::PieceColor::Black));
        b.setPiece({6, 4}, std::make_unique<chess::Pawn>(chess::PieceColor::White)); // e2
        b.movePiece({6, 4}, {4, 4}); // e2->e4 (epTarget = e3, but NO black pawn can capture)
        const std::string noEpLegalKey = rules.buildPositionKey(b, chess::PieceColor::Black, validator);
        b.setEnPassantTarget(std::nullopt);
        const std::string clearedEpKey = rules.buildPositionKey(b, chess::PieceColor::Black, validator);
        CHECK(noEpLegalKey == clearedEpKey);

        // Now add Black pawn on d4: e2->e4 makes d4xe3 legal -> keys must differ!
        b.clear();
        b.setPiece({7, 4}, std::make_unique<chess::King>(chess::PieceColor::White));
        b.setPiece({0, 4}, std::make_unique<chess::King>(chess::PieceColor::Black));
        b.setPiece({6, 4}, std::make_unique<chess::Pawn>(chess::PieceColor::White)); // e2
        b.setPiece({4, 3}, std::make_unique<chess::Pawn>(chess::PieceColor::Black)); // d4
        b.movePiece({6, 4}, {4, 4});
        const std::string epLegalKey = rules.buildPositionKey(b, chess::PieceColor::Black, validator);
        b.setEnPassantTarget(std::nullopt);
        const std::string afterEpExpiredKey = rules.buildPositionKey(b, chess::PieceColor::Black, validator);
        CHECK(epLegalKey != afterEpExpiredKey);

        // Horizontal pin making d4xe3 ILLEGAL: Black Ka4, Black Pd4, White Rh4, White Pe2->e4
        b.clear();
        b.setPiece({7, 4}, std::make_unique<chess::King>(chess::PieceColor::White));
        b.setPiece({4, 0}, std::make_unique<chess::King>(chess::PieceColor::Black)); // a4
        b.setPiece({4, 3}, std::make_unique<chess::Pawn>(chess::PieceColor::Black)); // d4
        b.setPiece({4, 7}, std::make_unique<chess::Rook>(chess::PieceColor::White)); // h4
        b.setPiece({6, 4}, std::make_unique<chess::Pawn>(chess::PieceColor::White)); // e2
        b.movePiece({6, 4}, {4, 4}); // e2->e4; d4xe3 is illegal due to horizontal pin
        const std::string pinnedEpKey = rules.buildPositionKey(b, chess::PieceColor::Black, validator);
        b.setEnPassantTarget(std::nullopt);
        const std::string pinnedClearedKey = rules.buildPositionKey(b, chess::PieceColor::Black, validator);
        CHECK(pinnedEpKey == pinnedClearedKey);
    }

    // 3. Threefold claim (current + intended move) and automatic fivefold draw
    {
        chess::Game game(chess::Difficulty::Medium);
        auto shuffleOnce = [&game]()
        {
            CHECK(game.makeMove({7, 6}, {5, 5})); // Nf3
            CHECK(game.makeMove({0, 6}, {2, 5})); // Nf6
            CHECK(game.makeMove({5, 5}, {7, 6})); // Ng1
            CHECK(game.makeMove({2, 5}, {0, 6})); // Ng8
        };

        // Repeat once (count = 2): cannot claim yet, except by intended move on the 2nd cycle
        shuffleOnce();
        CHECK(game.getCurrentPositionCount() == 2);
        CHECK(!game.canClaimThreefoldRepetition());
        CHECK(!game.claimThreefoldRepetition());

        CHECK(game.makeMove({7, 6}, {5, 5}));
        CHECK(game.makeMove({0, 6}, {2, 5}));
        CHECK(game.makeMove({5, 5}, {7, 6}));
        CHECK(game.canClaimThreefoldRepetitionWithMove({2, 5}, {0, 6}));
        CHECK(game.makeMove({2, 5}, {0, 6})); // 3rd occurrence!

        // Must NOT auto-end at threefold; only becomes claimable
        CHECK(!game.isGameOver());
        CHECK(game.getCurrentPositionCount() == 3);
        CHECK(game.canClaimThreefoldRepetition());

        // Test claiming with intended move in a separate game
        chess::Game claimByMoveGame(chess::Difficulty::Medium);
        CHECK(claimByMoveGame.makeMove({7, 6}, {5, 5}));
        CHECK(claimByMoveGame.makeMove({0, 6}, {2, 5}));
        CHECK(claimByMoveGame.makeMove({5, 5}, {7, 6}));
        CHECK(claimByMoveGame.makeMove({2, 5}, {0, 6}));
        CHECK(claimByMoveGame.makeMove({7, 6}, {5, 5}));
        CHECK(claimByMoveGame.makeMove({0, 6}, {2, 5}));
        CHECK(claimByMoveGame.makeMove({5, 5}, {7, 6}));
        CHECK(claimByMoveGame.claimThreefoldRepetitionWithMove({2, 5}, {0, 6}));
        CHECK(claimByMoveGame.isGameOver());
        CHECK(claimByMoveGame.getStatus() == chess::GameStatus::Draw);
        CHECK(claimByMoveGame.getDrawReason() == chess::DrawReason::ThreefoldRepetition);

        // Continue original game to 4th and 5th occurrences -> automatic fivefold draw
        shuffleOnce();
        CHECK(!game.isGameOver());
        CHECK(game.getCurrentPositionCount() == 4);

        shuffleOnce();
        CHECK(game.isGameOver());
        CHECK(game.getStatus() == chess::GameStatus::Draw);
        CHECK(game.getDrawReason() == chess::DrawReason::FivefoldRepetition);
        CHECK(!game.makeMove({6, 4}, {4, 4}));
    }
}

void playQuietRookCycle(chess::Game& game, int halfMovesNeeded)
{
    // Open a- and h-files and sweep Ra3 (cols 0..7) & Rh6 (cols 1..7): lcm(14,12)=84 full moves
    CHECK(game.makeMove({6, 0}, {4, 0})); // a4
    CHECK(game.makeMove({1, 7}, {3, 7})); // h5
    CHECK(game.makeMove({7, 0}, {5, 0})); // Ra3
    CHECK(game.makeMove({0, 7}, {2, 7})); // Rh6

    int wCol = 0;
    int bCol = 7;
    int wDir = 1;
    int bDir = -1;
    int guard = 0;

    while (game.getHalfMoveClock() < halfMovesNeeded && guard < 300)
    {
        ++guard;
        if (game.getCurrentTurn() == chess::PieceColor::White)
        {
            if (wCol + wDir < 0 || wCol + wDir > 7)
            {
                wDir = -wDir;
            }
            const int nextCol = wCol + wDir;
            if (!game.makeMove({5, wCol}, {5, nextCol}))
            {
                CHECK(false);
                break;
            }
            wCol = nextCol;
        }
        else
        {
            if (bCol + bDir < 1 || bCol + bDir > 7)
            {
                bDir = -bDir;
            }
            const int nextCol = bCol + bDir;
            if (!game.makeMove({2, bCol}, {2, nextCol}))
            {
                CHECK(false);
                break;
            }
            bCol = nextCol;
        }
    }
}

void testMoveCountDrawRulesAndCheckmatePrecedence()
{
    // 1. Halfmove clock resets on pawn move and capture
    {
        chess::Game game(chess::Difficulty::Medium);
        CHECK(game.getHalfMoveClock() == 0);
        CHECK(game.makeMove({7, 6}, {5, 5})); // Nf3
        CHECK(game.getHalfMoveClock() == 1);
        CHECK(game.makeMove({0, 6}, {2, 5})); // Nf6
        CHECK(game.getHalfMoveClock() == 2);
        CHECK(game.makeMove({6, 4}, {4, 4})); // e4 (pawn move resets clock)
        CHECK(game.getHalfMoveClock() == 0);
    }

    // 2. Fifty-move claim (current + intended move) and 75-move automatic draw
    {
        chess::Game game50(chess::Difficulty::Medium);
        playQuietRookCycle(game50, 99);
        CHECK(game50.getHalfMoveClock() == 99);
        CHECK(!game50.isGameOver());
        CHECK(!game50.canClaimFiftyMoveRule());

        // Half-move 99 is Black's turn (2 setup moves + 97 loop moves)
        CHECK(game50.getCurrentTurn() == chess::PieceColor::Black);
        chess::Position bRookPos{2, 7};
        for (int c = 1; c < 8; ++c)
        {
            const auto* p = game50.getBoard().getPiece({2, c});
            if (p != nullptr && p->getColor() == chess::PieceColor::Black &&
                p->getType() == chess::PieceType::Rook)
            {
                bRookPos = {2, c};
                break;
            }
        }
        const chess::Position quietDest{2, bRookPos.col == 1 ? 2 : bRookPos.col - 1};
        CHECK(game50.canClaimFiftyMoveRuleWithMove(bRookPos, quietDest));
        CHECK(!game50.canClaimFiftyMoveRuleWithMove({1, 4}, {3, 4})); // Pawn move resets clock

        CHECK(game50.makeMove(bRookPos, quietDest));
        CHECK(game50.getHalfMoveClock() == 100);
        CHECK(!game50.isGameOver()); // Must NOT auto-draw at 50 moves
        CHECK(game50.canClaimFiftyMoveRule());
        CHECK(game50.claimFiftyMoveRule());
        CHECK(game50.isGameOver());
        CHECK(game50.getStatus() == chess::GameStatus::Draw);
        CHECK(game50.getDrawReason() == chess::DrawReason::FiftyMoveRule);

        // Automatic 75-move draw at 150 half-moves
        chess::Game game75(chess::Difficulty::Medium);
        playQuietRookCycle(game75, 150);
        CHECK(game75.getHalfMoveClock() == 150);
        CHECK(game75.isGameOver());
        CHECK(game75.getStatus() == chess::GameStatus::Draw);
        CHECK(game75.getDrawReason() == chess::DrawReason::SeventyFiveMoveRule);
        CHECK(!game75.makeMove({6, 4}, {4, 4}));
    }

    // 3. Checkmate takes precedence over 75-move rule on half-move 150
    {
        chess::Game gameMate150(chess::Difficulty::Medium);
        // Set up Fool's Mate diagonal + open a/h files; last pawn move leaves clock = 0 on White
        CHECK(gameMate150.makeMove({6, 0}, {4, 0})); // a4
        CHECK(gameMate150.makeMove({1, 7}, {3, 7})); // h5
        CHECK(gameMate150.makeMove({6, 5}, {5, 5})); // f3
        CHECK(gameMate150.makeMove({1, 4}, {3, 4})); // e5
        CHECK(gameMate150.makeMove({6, 6}, {4, 6})); // g4
        CHECK(gameMate150.makeMove({1, 1}, {2, 1})); // b6 (clock = 0, White to move)

        // Move rooks onto clear rank tracks: White Ra3 (cols 0..4), Black Rh6 (cols 2..7)
        CHECK(gameMate150.makeMove({7, 0}, {5, 0})); // half-move 1: Ra3
        CHECK(gameMate150.makeMove({0, 7}, {2, 7})); // half-move 2: Rh6

        // 9-square White Rook cycle (period 9) vs 6-col Black Rook sweep (period 10): lcm(9,10)=90
        const chess::Position whiteLoop[] = {
            {5, 4}, {4, 4}, {4, 2}, {5, 2}, {5, 3}, {4, 3}, {4, 1}, {5, 1}, {5, 0}
        };
        chess::Position wPos{5, 0};
        int wIdx = 0;
        int bCol = 7;
        int bDir = -1;
        int guard = 0;

        while (gameMate150.getHalfMoveClock() < 149 && guard < 300)
        {
            ++guard;
            if (gameMate150.getCurrentTurn() == chess::PieceColor::White)
            {
                const chess::Position nextPos = whiteLoop[wIdx];
                wIdx = (wIdx + 1) % 9;
                if (!gameMate150.makeMove(wPos, nextPos))
                {
                    CHECK(false);
                    break;
                }
                wPos = nextPos;
            }
            else
            {
                if (bCol + bDir < 2 || bCol + bDir > 7)
                {
                    bDir = -bDir;
                }
                const int nextCol = bCol + bDir;
                if (!gameMate150.makeMove({2, bCol}, {2, nextCol}))
                {
                    CHECK(false);
                    break;
                }
                bCol = nextCol;
            }
        }

        CHECK(gameMate150.getHalfMoveClock() == 149);
        CHECK(gameMate150.getCurrentTurn() == chess::PieceColor::Black);
        CHECK(!gameMate150.isGameOver());

        // Black plays Qd8->h4# on half-move 150 -> Checkmate MUST take precedence over 75-move draw!
        CHECK(gameMate150.makeMove({0, 3}, {4, 7}));
        CHECK(gameMate150.getHalfMoveClock() == 150);
        CHECK(gameMate150.isGameOver());
        CHECK(gameMate150.getStatus() == chess::GameStatus::Checkmate);
        CHECK(gameMate150.getDrawReason() == chess::DrawReason::None);
        CHECK(gameMate150.getWinner() == chess::PieceColor::Black);
    }
}

void testDeadPositionRules()
{
    const chess::GameRules rules;
    chess::Board board;

    // K vs K -> Dead
    board.clear();
    board.setPiece({7, 4}, std::make_unique<chess::King>(chess::PieceColor::White));
    board.setPiece({0, 4}, std::make_unique<chess::King>(chess::PieceColor::Black));
    CHECK(rules.isDeadPosition(board));

    // K+N vs K -> Dead
    board.setPiece({5, 5}, std::make_unique<chess::Knight>(chess::PieceColor::White));
    CHECK(rules.isDeadPosition(board));

    // K+N+N vs K -> NOT Dead (helpmate exists; cannot be forced != dead position)
    board.setPiece({5, 3}, std::make_unique<chess::Knight>(chess::PieceColor::White));
    CHECK(!rules.isDeadPosition(board));

    // K+N vs K+N -> NOT Dead
    board.removePiece({5, 3});
    board.setPiece({2, 2}, std::make_unique<chess::Knight>(chess::PieceColor::Black));
    CHECK(!rules.isDeadPosition(board));

    // K+B vs K -> Dead
    board.clear();
    board.setPiece({7, 4}, std::make_unique<chess::King>(chess::PieceColor::White));
    board.setPiece({0, 4}, std::make_unique<chess::King>(chess::PieceColor::Black));
    board.setPiece({5, 2}, std::make_unique<chess::Bishop>(chess::PieceColor::White)); // c3 (dark: 5+2=7)
    CHECK(rules.isDeadPosition(board));

    // K+B vs K+B same color (dark vs dark) -> Dead
    board.setPiece({2, 3}, std::make_unique<chess::Bishop>(chess::PieceColor::Black)); // d6 (dark: 2+3=5)
    CHECK(rules.isDeadPosition(board));

    // K+B vs K+B opposite colors (dark vs light) -> NOT Dead (helpmate exists)
    board.removePiece({2, 3});
    board.setPiece({2, 4}, std::make_unique<chess::Bishop>(chess::PieceColor::Black)); // e6 (light: 2+4=6)
    CHECK(!rules.isDeadPosition(board));

    // K+B vs K+N -> NOT Dead
    board.removePiece({2, 4});
    board.setPiece({2, 4}, std::make_unique<chess::Knight>(chess::PieceColor::Black));
    CHECK(!rules.isDeadPosition(board));
}

void testPlayerManagementAndScoring()
{
    // 1. Player identity, starting turn, point table, and King safety guard
    {
        chess::Game game(chess::Difficulty::Medium);
        CHECK(game.getPlayer1().getColor() == chess::PieceColor::White);
        CHECK(game.getPlayer1().getPlayerNumber() == 1);
        CHECK(game.getPlayer1().getDisplayName() == "Player 1");

        CHECK(game.getPlayer2().getColor() == chess::PieceColor::Black);
        CHECK(game.getPlayer2().getPlayerNumber() == 2);
        CHECK(game.getPlayer2().getDisplayName() == "Player 2");

        CHECK(game.getActivePlayer().getPlayerNumber() == 1);
        CHECK(game.getActivePlayer().getColor() == chess::PieceColor::White);
        CHECK(game.getPlayer1().getScore() == 0);
        CHECK(game.getPlayer2().getScore() == 0);

        const chess::GameRules rules;
        CHECK(rules.getPiecePointValue(chess::PieceType::Pawn) == 1);
        CHECK(rules.getPiecePointValue(chess::PieceType::Knight) == 3);
        CHECK(rules.getPiecePointValue(chess::PieceType::Bishop) == 3);
        CHECK(rules.getPiecePointValue(chess::PieceType::Rook) == 5);
        CHECK(rules.getPiecePointValue(chess::PieceType::Queen) == 9);
        CHECK(rules.getPiecePointValue(chess::PieceType::King) == 0);

        chess::Player standalonePlayer(chess::PieceColor::White);
        standalonePlayer.addCapturedPiece(chess::PieceType::King, 100);
        CHECK(standalonePlayer.getScore() == 0);
        CHECK(standalonePlayer.getCapturedPieces().empty());
    }

    // 2. Turn alternation, illegal move immutability, move simulation immutability, and promoted capture scoring
    {
        chess::Game game(chess::Difficulty::Medium);

        // Illegal move before any valid move leaves turn on Player 1 and scores at 0
        CHECK(!game.makeMove({1, 4}, {3, 4})); // Black cannot move first
        CHECK(game.getActivePlayer().getPlayerNumber() == 1);
        CHECK(game.getPlayer1().getScore() == 0);

        // Legal sequence leading to White promoting to Queen on b8 and Black capturing that Queen
        CHECK(game.makeMove({6, 0}, {4, 0})); // 1. a4
        CHECK(game.getActivePlayer().getPlayerNumber() == 2);
        CHECK(game.makeMove({1, 1}, {3, 1})); // 1... b5
        CHECK(game.getActivePlayer().getPlayerNumber() == 1);

        CHECK(game.makeMove({4, 0}, {3, 1})); // 2. axb5 (White captures Pawn: +1)
        CHECK(game.getPlayer1().getScore() == 1);
        CHECK(game.makeMove({1, 4}, {2, 4})); // 2... e6

        CHECK(game.makeMove({3, 1}, {2, 1})); // 3. b6
        CHECK(game.getActivePlayer().getPlayerNumber() == 2);
        CHECK(game.makeMove({0, 5}, {1, 4})); // 3... Be7

        CHECK(game.makeMove({2, 1}, {1, 0})); // 4. bxa7 (White captures Pawn: +1 -> 2)
        CHECK(game.getPlayer1().getScore() == 2);
        CHECK(game.makeMove({0, 6}, {2, 5})); // 4... Nf6

        // Simulate legal moves on promotion square -> must NOT modify scores or captured lists
        CHECK(!game.getLegalDestinations({1, 0}).empty());
        CHECK(game.getPlayer1().getScore() == 2);
        CHECK(game.getPlayer2().getScore() == 0);

        // 5. axb8=Q (White captures Knight +3 -> 5; turn pauses until promotion finishes)
        CHECK(game.makeMove({1, 0}, {0, 1}));
        CHECK(game.hasPendingPromotion());
        CHECK(game.getActivePlayer().getPlayerNumber() == 1);
        CHECK(game.getPlayer1().getScore() == 5);
        CHECK(game.completePromotion(chess::PieceType::Queen));
        CHECK(game.getActivePlayer().getPlayerNumber() == 2);

        // 5... Rxb8 (Black captures the newly promoted Queen -> +9 points, PieceType::Queen)
        CHECK(game.makeMove({0, 0}, {0, 1}));
        CHECK(game.getActivePlayer().getPlayerNumber() == 1);
        CHECK(game.getPlayer2().getScore() == 9);
        CHECK(game.getPlayer2().getCapturedPieces().size() == 1);
        CHECK(game.getPlayer2().getCapturedPieces()[0] == chess::PieceType::Queen);

        // Verify Player 1 captured [Pawn, Pawn, Knight] = 1 + 1 + 3 = 5
        const auto& p1Caps = game.getPlayer1().getCapturedPieces();
        CHECK(p1Caps.size() == 3);
        CHECK(p1Caps[0] == chess::PieceType::Pawn);
        CHECK(p1Caps[1] == chess::PieceType::Pawn);
        CHECK(p1Caps[2] == chess::PieceType::Knight);

        // Illegal move leaves scores untouched
        CHECK(!game.makeMove({7, 4}, {0, 4}));
        CHECK(game.getPlayer1().getScore() == 5);
        CHECK(game.getPlayer2().getScore() == 9);

        // Reset and startNewGame clear scores, captured lists, and restore Player 1's turn
        game.reset();
        CHECK(game.getActivePlayer().getPlayerNumber() == 1);
        CHECK(game.getPlayer1().getScore() == 0);
        CHECK(game.getPlayer2().getScore() == 0);
        CHECK(game.getPlayer1().getCapturedPieces().empty());
        CHECK(game.getPlayer2().getCapturedPieces().empty());

        CHECK(game.makeMove({6, 4}, {4, 4})); // e4
        CHECK(game.makeMove({1, 3}, {3, 3})); // d5
        CHECK(game.makeMove({4, 4}, {3, 3})); // exd5 (+1)
        CHECK(game.getPlayer1().getScore() == 1);
        game.startNewGame(chess::Difficulty::Expert);
        CHECK(game.getPlayer1().getScore() == 0);
        CHECK(game.getPlayer1().getCapturedPieces().empty());
        CHECK(game.getActivePlayer().getPlayerNumber() == 1);
    }

    // 3. Winner is NEVER determined by score: trailing player can win by Checkmate
    {
        chess::Game game(chess::Difficulty::Medium);
        // 1. b4 d5 2. b5 c6 3. bxc6 (White leads 1-0, e2 stays occupied) e5 4. f3 a6 5. g4 Qh4#
        CHECK(game.makeMove({6, 1}, {4, 1})); // 1. b4
        CHECK(game.makeMove({1, 3}, {3, 3})); // 1... d5
        CHECK(game.makeMove({4, 1}, {3, 1})); // 2. b5
        CHECK(game.makeMove({1, 2}, {2, 2})); // 2... c6
        CHECK(game.makeMove({3, 1}, {2, 2})); // 3. bxc6 (White score = 1, Black score = 0)
        CHECK(game.makeMove({1, 4}, {3, 4})); // 3... e5
        CHECK(game.makeMove({6, 5}, {5, 5})); // 4. f3
        CHECK(game.makeMove({1, 0}, {2, 0})); // 4... a6 (Black score stays 0)
        CHECK(game.makeMove({6, 6}, {4, 6})); // 5. g4
        CHECK(game.makeMove({0, 3}, {4, 7})); // 5... Qh4#

        CHECK(game.getPlayer1().getScore() == 1);
        CHECK(game.getPlayer2().getScore() == 0);
        CHECK(game.getStatus() == chess::GameStatus::Checkmate);
        CHECK(game.getWinner() == chess::PieceColor::Black);
        CHECK(game.getLoser() == chess::PieceColor::White);
    }

    // 4. All 4 promotion choices via Game::completePromotion() + repeated game restarts
    for (chess::PieceType choice :
         {chess::PieceType::Queen, chess::PieceType::Rook, chess::PieceType::Bishop, chess::PieceType::Knight})
    {
        chess::Game game(chess::Difficulty::Medium);
        const std::pair<chess::Position, chess::Position> seq[] = {
            {{6, 1}, {4, 1}}, {{1, 0}, {3, 0}},
            {{4, 1}, {3, 0}}, {{0, 1}, {2, 2}},
            {{3, 0}, {2, 0}}, {{2, 2}, {4, 1}},
            {{2, 0}, {1, 1}}, {{4, 1}, {3, 3}},
            {{1, 1}, {0, 0}}
        };
        for (const auto& [from, to] : seq)
        {
            CHECK(game.makeMove(from, to));
        }
        CHECK(game.hasPendingPromotion());
        CHECK(game.completePromotion(choice));
        const chess::Piece* promoted = game.getBoard().getPiece({0, 0});
        CHECK(promoted != nullptr && promoted->getType() == choice);
    }

    // Stress test: 25 repeated match cycles + restarts verify zero state/memory leakage
    {
        chess::Game game(chess::Difficulty::Expert, chess::GameMode::SinglePlayer);
        for (int i = 0; i < 25; ++i)
        {
            CHECK(game.makeMove({6, 4}, {4, 4}));
            CHECK(game.makeMove({1, 3}, {3, 3}));
            CHECK(game.makeMove({4, 4}, {3, 3}));
            CHECK(game.getPlayer1().getScore() == 1);
            game.reset();
            CHECK(game.getPlayer1().getScore() == 0);
            CHECK(game.getPlayer2().getScore() == 0);
            CHECK(game.getHalfMoveClock() == 0);
            CHECK(game.getCurrentPositionCount() == 1);
            CHECK(game.getDifficulty() == chess::Difficulty::Expert);
        }
    }

    // Player name normalization, validation, and restart preservation in Multiplayer
    {
        CHECK(chess::Player::normalizeName("  Alice   Marie  ") == "Alice   Marie");
        CHECK(chess::Player::normalizeName("1234567890123456789012345678").size() ==
              chess::Player::MAX_NAME_LENGTH);

        std::string err;
        CHECK(!chess::Player::validateMultiplayerNames("", "Bob", err));
        CHECK(!chess::Player::validateMultiplayerNames("   ", "Bob", err));
        CHECK(!chess::Player::validateMultiplayerNames("Alice", "alice", err));
        CHECK(!chess::Player::validateMultiplayerNames("  Alice ", "ALICE  ", err));
        CHECK(chess::Player::validateMultiplayerNames("  Alice Smith  ", "  Bob Jones ", err));

        chess::Game mpNamed;
        mpNamed.startNewGame(chess::GameMode::Multiplayer,
                             std::nullopt,
                             "  Alice Smith ",
                             "  Bob Jones  ");
        CHECK(mpNamed.getPlayer1().getName() == "Alice Smith");
        CHECK(mpNamed.getPlayer2().getName() == "Bob Jones");
        CHECK(mpNamed.getPlayerDisplayName(chess::PieceColor::White) == "Alice Smith");
        CHECK(mpNamed.getPlayerDisplayName(chess::PieceColor::Black) == "Bob Jones");

        CHECK(mpNamed.makeMove({6, 4}, {4, 4}));
        CHECK(mpNamed.makeMove({1, 3}, {3, 3}));
        CHECK(mpNamed.makeMove({4, 4}, {3, 3}));
        CHECK(mpNamed.getPlayer1().getScore() == 1);

        // Restart preserves player names while resetting board, scores, and captures
        mpNamed.reset();
        CHECK(mpNamed.getPlayer1().getName() == "Alice Smith");
        CHECK(mpNamed.getPlayer2().getName() == "Bob Jones");
        CHECK(mpNamed.getPlayer1().getScore() == 0);
        CHECK(mpNamed.getPlayer2().getScore() == 0);
        CHECK(mpNamed.getPlayer1().getCapturedPieces().empty());
        CHECK(mpNamed.getCurrentTurn() == chess::PieceColor::White);
    }
}

struct FenPosition
{
    chess::Board board;
    chess::PieceColor turn = chess::PieceColor::White;
};

FenPosition parseFen(const std::string& fen)
{
    FenPosition result;
    result.board.clear();

    std::istringstream iss(fen);
    std::string placement;
    std::string activeColor;
    std::string castling;
    std::string epStr;
    iss >> placement >> activeColor >> castling >> epStr;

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
        if (ch >= '1' && ch <= '8')
        {
            col += (ch - '0');
            continue;
        }

        const chess::PieceColor color =
            std::isupper(static_cast<unsigned char>(ch)) ? chess::PieceColor::White
                                                         : chess::PieceColor::Black;
        const char lower = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        std::unique_ptr<chess::Piece> piece;
        switch (lower)
        {
        case 'p':
            piece = std::make_unique<chess::Pawn>(color);
            break;
        case 'n':
            piece = std::make_unique<chess::Knight>(color);
            break;
        case 'b':
            piece = std::make_unique<chess::Bishop>(color);
            break;
        case 'r':
            piece = std::make_unique<chess::Rook>(color);
            break;
        case 'q':
            piece = std::make_unique<chess::Queen>(color);
            break;
        case 'k':
            piece = std::make_unique<chess::King>(color);
            break;
        default:
            break;
        }

        if (piece)
        {
            result.board.setPiece({row, col}, std::move(piece));
        }
        ++col;
    }

    result.turn = (activeColor == "b") ? chess::PieceColor::Black : chess::PieceColor::White;

    result.board.setCastlingRight(chess::PieceColor::White, true, castling.find('K') != std::string::npos);
    result.board.setCastlingRight(chess::PieceColor::White, false, castling.find('Q') != std::string::npos);
    result.board.setCastlingRight(chess::PieceColor::Black, true, castling.find('k') != std::string::npos);
    result.board.setCastlingRight(chess::PieceColor::Black, false, castling.find('q') != std::string::npos);

    if (epStr != "-")
    {
        result.board.setEnPassantTarget(chess::Position::fromAlgebraic(epStr));
    }

    return result;
}

std::uint64_t perft(const chess::Board& board,
                    chess::PieceColor turn,
                    int depth,
                    const chess::MoveValidator& validator)
{
    if (depth == 0)
    {
        return 1;
    }

    const std::vector<chess::Move> moves = validator.getAllLegalMoves(board, turn);
    if (depth == 1)
    {
        std::uint64_t count = 0;
        for (const auto& move : moves)
        {
            count += move.isPromotion ? 4ULL : 1ULL;
        }
        return count;
    }

    std::uint64_t total = 0;
    const chess::PieceColor nextTurn = chess::oppositeColor(turn);
    for (const auto& move : moves)
    {
        if (move.isPromotion)
        {
            for (chess::PieceType choice :
                 {chess::PieceType::Queen, chess::PieceType::Rook, chess::PieceType::Bishop, chess::PieceType::Knight})
            {
                chess::Board next(board);
                next.movePiece(move.from, move.to);
                next.promotePawn(move.to, choice);
                total += perft(next, nextTurn, depth - 1, validator);
            }
        }
        else
        {
            chess::Board next(board);
            next.movePiece(move.from, move.to);
            total += perft(next, nextTurn, depth - 1, validator);
        }
    }
    return total;
}

void testPerftMoveGeneration()
{
    const chess::MoveValidator validator;

    // 1. Standard starting position: Depth 1..4
    {
        chess::Board startBoard;
        startBoard.setupStandardBoard();
        CHECK(perft(startBoard, chess::PieceColor::White, 1, validator) == 20ULL);
        CHECK(perft(startBoard, chess::PieceColor::White, 2, validator) == 400ULL);
        CHECK(perft(startBoard, chess::PieceColor::White, 3, validator) == 8902ULL);
        CHECK(perft(startBoard, chess::PieceColor::White, 4, validator) == 197281ULL);
    }

    // 2. CPW Position 2 ("Kiwipete"): castling, captures, pins, checks
    {
        const auto pos = parseFen("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
        CHECK(perft(pos.board, pos.turn, 1, validator) == 48ULL);
        CHECK(perft(pos.board, pos.turn, 2, validator) == 2039ULL);
        CHECK(perft(pos.board, pos.turn, 3, validator) == 97862ULL);
    }

    // 3. CPW Position 3: en passant discovered-check pins, rook checks, endgame promotions
    {
        const auto pos = parseFen("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1");
        CHECK(perft(pos.board, pos.turn, 1, validator) == 14ULL);
        CHECK(perft(pos.board, pos.turn, 2, validator) == 191ULL);
        CHECK(perft(pos.board, pos.turn, 3, validator) == 2812ULL);
        CHECK(perft(pos.board, pos.turn, 4, validator) == 43238ULL);
    }

    // 4. CPW Position 5: promotions, captures, castling, discovered checks
    {
        const auto pos = parseFen("rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8");
        CHECK(perft(pos.board, pos.turn, 1, validator) == 44ULL);
        CHECK(perft(pos.board, pos.turn, 2, validator) == 1486ULL);
        CHECK(perft(pos.board, pos.turn, 3, validator) == 62379ULL);
    }
}

void testFideLawsSanAndEdgeCases()
{
    const chess::MoveValidator validator;

    // 1. Article 8 / Appendix C: Standard Algebraic Notation & disambiguation
    {
        chess::Game game;
        CHECK(game.makeMove(*chess::Position::fromAlgebraic("e2"), *chess::Position::fromAlgebraic("e4")));
        CHECK(game.makeMove(*chess::Position::fromAlgebraic("d7"), *chess::Position::fromAlgebraic("d5")));
        CHECK(game.makeMove(*chess::Position::fromAlgebraic("e4"), *chess::Position::fromAlgebraic("d5")));
        CHECK(game.makeMove(*chess::Position::fromAlgebraic("c7"), *chess::Position::fromAlgebraic("c6")));
        CHECK(game.makeMove(*chess::Position::fromAlgebraic("b1"), *chess::Position::fromAlgebraic("c3")));
        CHECK(game.makeMove(*chess::Position::fromAlgebraic("e7"), *chess::Position::fromAlgebraic("e5")));
        CHECK(game.makeMove(*chess::Position::fromAlgebraic("d5"), *chess::Position::fromAlgebraic("e6"))); // en passant

        const auto& hist = game.getMoveHistory();
        CHECK(hist.size() == 7);
        CHECK(hist[0].notation == "e4");
        CHECK(hist[2].notation == "exd5");
        CHECK(hist[4].notation == "Nc3");
        CHECK(hist[6].notation == "dxe6 e.p.");
    }

    // 2. Knight file, rank, and 3-queen full disambiguation + promotion + mate result notation
    {
        chess::Game g;
        chess::GameSnapshot snap = g.exportSnapshot();
        snap.pieces = {
            {*chess::Position::fromAlgebraic("a8"), chess::PieceType::King, chess::PieceColor::Black, true},
            {*chess::Position::fromAlgebraic("h1"), chess::PieceType::King, chess::PieceColor::White, true},
            {*chess::Position::fromAlgebraic("e1"), chess::PieceType::Knight, chess::PieceColor::White, true},
            {*chess::Position::fromAlgebraic("g1"), chess::PieceType::Knight, chess::PieceColor::White, true}
        };
        snap.castlingRights = chess::CastlingRights{};
        CHECK(g.restoreFromSnapshot(snap));
        CHECK(g.makeMove(*chess::Position::fromAlgebraic("g1"), *chess::Position::fromAlgebraic("f3")));
        CHECK(g.getMoveHistory().back().notation == "Ngf3");
    }
    {
        chess::Game g;
        chess::GameSnapshot snap = g.exportSnapshot();
        snap.pieces = {
            {*chess::Position::fromAlgebraic("a8"), chess::PieceType::King, chess::PieceColor::Black, true},
            {*chess::Position::fromAlgebraic("h1"), chess::PieceType::King, chess::PieceColor::White, true},
            {*chess::Position::fromAlgebraic("g5"), chess::PieceType::Knight, chess::PieceColor::White, true},
            {*chess::Position::fromAlgebraic("g1"), chess::PieceType::Knight, chess::PieceColor::White, true}
        };
        snap.castlingRights = chess::CastlingRights{};
        CHECK(g.restoreFromSnapshot(snap));
        CHECK(g.makeMove(*chess::Position::fromAlgebraic("g5"), *chess::Position::fromAlgebraic("f3")));
        CHECK(g.getMoveHistory().back().notation == "N5f3");
    }
    {
        chess::Game g;
        chess::GameSnapshot snap = g.exportSnapshot();
        snap.pieces = {
            {*chess::Position::fromAlgebraic("h8"), chess::PieceType::King, chess::PieceColor::Black, true},
            {*chess::Position::fromAlgebraic("g1"), chess::PieceType::King, chess::PieceColor::White, true},
            {*chess::Position::fromAlgebraic("a1"), chess::PieceType::Queen, chess::PieceColor::White, true},
            {*chess::Position::fromAlgebraic("a5"), chess::PieceType::Queen, chess::PieceColor::White, true},
            {*chess::Position::fromAlgebraic("e1"), chess::PieceType::Queen, chess::PieceColor::White, true}
        };
        snap.castlingRights = chess::CastlingRights{};
        CHECK(g.restoreFromSnapshot(snap));
        CHECK(g.makeMove(*chess::Position::fromAlgebraic("a1"), *chess::Position::fromAlgebraic("e5")));
        CHECK(g.getMoveHistory().back().notation == "Qa1e5+");
    }
    {
        // Result notation check: Fool's Mate -> 0-1 + Qh4#
        chess::Game fools;
        CHECK(fools.makeMove(*chess::Position::fromAlgebraic("f2"), *chess::Position::fromAlgebraic("f3")));
        CHECK(fools.makeMove(*chess::Position::fromAlgebraic("e7"), *chess::Position::fromAlgebraic("e5")));
        CHECK(fools.makeMove(*chess::Position::fromAlgebraic("g2"), *chess::Position::fromAlgebraic("g4")));
        CHECK(fools.makeMove(*chess::Position::fromAlgebraic("d8"), *chess::Position::fromAlgebraic("h4")));
        CHECK(fools.getMoveHistory().back().notation == "Qh4#");
        CHECK(fools.getResultNotation() == "0-1");
    }

    // 3. Article 3.8.b: Castling allowed when Rook OR queenside b1 square is attacked
    {
        const auto pos = parseFen("r3k2r/8/8/8/8/1b6/8/R3K2R w KQ - 0 1");
        // Black Bishop on b3 attacks a2/c2? Wait put Black Rook on b8 attacking b1 and Rook on h8 attacking h1:
        const auto rookAtkPos = parseFen("1r2k2r/8/8/8/8/8/8/R3K2R w KQ - 0 1");
        CHECK(validator.isLegalMove(rookAtkPos.board,
                                    *chess::Position::fromAlgebraic("e1"),
                                    *chess::Position::fromAlgebraic("g1"),
                                    chess::PieceColor::White));
        CHECK(validator.isLegalMove(rookAtkPos.board,
                                    *chess::Position::fromAlgebraic("e1"),
                                    *chess::Position::fromAlgebraic("c1"),
                                    chess::PieceColor::White));
        (void)pos;
    }

    // 4. Article 3.9: Pinned piece STILL delivers check to enemy king (cannot walk into pinned piece attack)
    {
        const auto pinnedAtkPos = parseFen("4k3/4r3/8/8/3K4/8/8/4R3 w - - 0 1");
        // Black Rook on e7 is pinned to Black King e8 by White Rook e1, yet still attacks d7/e7-file and White King on d4 cannot step to e5/e4/e3!
        CHECK(!validator.isLegalMove(pinnedAtkPos.board,
                                     *chess::Position::fromAlgebraic("d4"),
                                     *chess::Position::fromAlgebraic("e4"),
                                     chess::PieceColor::White));
        CHECK(!validator.isLegalMove(pinnedAtkPos.board,
                                     *chess::Position::fromAlgebraic("d4"),
                                     *chess::Position::fromAlgebraic("e5"),
                                     chess::PieceColor::White));
    }

    // 5. Article 3.1 / 3.8.a: King cannot move adjacent to enemy king or capture a protected piece
    {
        const auto kingAdjPos = parseFen("8/8/8/4k3/8/4K3/8/8 w - - 0 1");
        CHECK(!validator.isLegalMove(kingAdjPos.board,
                                     *chess::Position::fromAlgebraic("e3"),
                                     *chess::Position::fromAlgebraic("e4"),
                                     chess::PieceColor::White));

        const auto protectedPos = parseFen("4k3/4p3/4n3/8/4K3/8/8/8 w - - 0 1");
        // Black Knight on e6 is defended by Pawn on f7? Put Pawn on d7 defending e6:
        const auto prot2 = parseFen("4k3/3p4/4n3/4K3/8/8/8/8 w - - 0 1");
        CHECK(!validator.isLegalMove(prot2.board,
                                     *chess::Position::fromAlgebraic("e5"),
                                     *chess::Position::fromAlgebraic("e6"),
                                     chess::PieceColor::White));
        (void)kingAdjPos;
        (void)protectedPos;
    }
}

} // namespace

int main(int argc, char* argv[])
{
    bool runPerft5 = false;
    for (int i = 1; i < argc; ++i)
    {
        if (std::string(argv[i]) == "--perft5")
        {
            runPerft5 = true;
        }
    }

    testTypesAndPositions();
    testInitialBoardArrangementAndQueries();
    testPolymorphicPiecesAndDeepCopy();
    testPieceMovementPatterns();
    testPinAndCheckValidation();
    testInvalidMovesLeaveGameStateUntouched();
    testGameFlowScoringAndFoolsMate();
    testCastlingRules();
    testEnPassantRules();
    testPawnPromotionRules();
    testCheckAndCheckmateResult();
    testStalemateResult();
    testRepetitionAndPositionIdentity();
    testMoveCountDrawRulesAndCheckmatePrecedence();
    testDeadPositionRules();
    testPlayerManagementAndScoring();
    testPerftMoveGeneration();
    testFideLawsSanAndEdgeCases();

    if (runPerft5)
    {
        const chess::MoveValidator validator;
        chess::Board startBoard;
        startBoard.setupStandardBoard();
        const unsigned long long d5 = perft(startBoard, chess::PieceColor::White, 5, validator);
        CHECK(d5 == 4865609ULL);
        std::cout << "Perft Depth 5 verified: " << d5 << '\n';
    }

    if (g_failures > 0)
    {
        return 1;
    }

    std::cout << "All core OOP chess engine tests passed.\n";
    return 0;
}
