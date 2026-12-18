#pragma once

namespace chess
{

// Standard 8x8 chessboard dimension shared across engine and UI layers
inline constexpr int BOARD_SIZE = 8;

enum class PieceType
{
    Pawn,
    Knight,
    Bishop,
    Rook,
    Queen,
    King
};

enum class PieceColor
{
    White,
    Black
};

enum class GameMode
{
    SinglePlayer,
    Multiplayer
};

enum class Difficulty
{
    Easy,
    Medium,
    Expert
};

enum class GameStatus
{
    InProgress,
    Check,
    Checkmate,
    Stalemate,
    Draw
};

enum class GameState
{
    MainMenu,
    Playing,
    PromotionPending,
    GameOver
};

enum class DrawReason
{
    None,
    Stalemate,
    DeadPosition,
    ThreefoldRepetition,
    FivefoldRepetition,
    FiftyMoveRule,
    SeventyFiveMoveRule
};

PieceColor oppositeColor(PieceColor color);

} // namespace chess
