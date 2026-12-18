#pragma once

#include "engine/Board.hpp"
#include "engine/ChessTypes.hpp"
#include "engine/Move.hpp"
#include "engine/MoveValidator.hpp"
#include "engine/Position.hpp"
#include "game/GameRules.hpp"
#include "game/Player.hpp"

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace chess
{

struct PieceSnapshot
{
    Position position;
    PieceType type = PieceType::Pawn;
    PieceColor color = PieceColor::White;
    bool hasMoved = false;
};

struct GameSnapshot
{
    std::string gameId;
    GameMode gameMode = GameMode::Multiplayer;
    std::optional<Difficulty> difficulty;
    PieceColor currentTurn = PieceColor::White;
    GameStatus status = GameStatus::InProgress;
    GameState state = GameState::Playing;
    DrawReason drawReason = DrawReason::None;
    int halfMoveClock = 0;
    int fullMoveNumber = 1;
    CastlingRights castlingRights;
    std::optional<Position> enPassantTarget;
    int whiteScore = 0;
    int blackScore = 0;
    std::string player1Name = "Player 1";
    std::string player2Name = "Player 2";
    std::vector<PieceType> whiteCaptured;
    std::vector<PieceType> blackCaptured;
    std::vector<PieceSnapshot> pieces;
    std::unordered_map<std::string, int> positionCounts;
    std::vector<MoveRecord> moveHistory;
};

// Coordinates a complete chess match, tracking in-memory repetition, move clocks, and results
class Game
{
public:
    explicit Game(GameMode mode = GameMode::Multiplayer,
                  std::optional<Difficulty> difficulty = std::nullopt);
    explicit Game(Difficulty difficulty, GameMode mode = GameMode::SinglePlayer);

    void startNewGame(GameMode mode,
                      std::optional<Difficulty> difficulty = std::nullopt,
                      const std::string& player1Name = "Player 1",
                      const std::string& player2Name = "Player 2");
    void startNewGame(Difficulty difficulty, GameMode mode = GameMode::SinglePlayer);
    void reset();

    const Board& getBoard() const;
    const Player& getPlayer(PieceColor color) const;
    const Player& getPlayer1() const;
    const Player& getPlayer2() const;
    const Player& getActivePlayer() const;
    std::string getPlayerDisplayName(PieceColor color) const;
    PieceColor getCurrentTurn() const;
    GameMode getGameMode() const;
    bool isSinglePlayer() const;
    bool isComputerTurn() const;
    Difficulty getEffectiveDifficulty() const;
    std::optional<Difficulty> getDifficulty() const;
    GameStatus getStatus() const;
    GameState getState() const;
    DrawReason getDrawReason() const;

    bool isGameOver() const;
    std::optional<PieceColor> getWinner() const;
    std::optional<PieceColor> getLoser() const;
    std::string getResultNotation() const;

    int getHalfMoveClock() const;
    int getFullMoveNumber() const;
    int getCurrentPositionCount() const;
    const std::string& getGameId() const;
    const std::vector<MoveRecord>& getMoveHistory() const;
    bool canSaveGame() const;

    GameSnapshot exportSnapshot() const;
    bool restoreFromSnapshot(const GameSnapshot& snapshot);

    bool hasPendingPromotion() const;
    std::optional<Position> getPendingPromotionSquare() const;

    bool isMoveHighlightingEnabled() const;
    std::vector<Position> getLegalDestinations(const Position& from) const;

    bool makeMove(const Position& from,
                  const Position& to,
                  std::optional<PieceType> promotionChoice = std::nullopt);
    bool completePromotion(PieceType promotionType);

    bool canClaimThreefoldRepetition() const;
    bool canClaimThreefoldRepetitionWithMove(
        const Position& from,
        const Position& to,
        std::optional<PieceType> promotionChoice = std::nullopt) const;
    bool claimThreefoldRepetition();
    bool claimThreefoldRepetitionWithMove(
        const Position& from,
        const Position& to,
        std::optional<PieceType> promotionChoice = std::nullopt);

    bool canClaimFiftyMoveRule() const;
    bool canClaimFiftyMoveRuleWithMove(
        const Position& from,
        const Position& to,
        std::optional<PieceType> promotionChoice = std::nullopt) const;
    bool claimFiftyMoveRule();
    bool claimFiftyMoveRuleWithMove(
        const Position& from,
        const Position& to,
        std::optional<PieceType> promotionChoice = std::nullopt);

private:
    struct ClaimSimulation
    {
        bool valid = false;
        Board nextBoard;
        PieceColor nextTurn = PieceColor::White;
        int nextHalfMoveClock = 0;
        bool isCheckmate = false;
        bool isCapture = false;
        bool isEnPassant = false;
        bool isPromotion = false;
    };

    struct PendingMove
    {
        Position from;
        Position to;
        PieceType pieceType = PieceType::Pawn;
        bool isCapture = false;
        std::optional<PieceType> capturedType = std::nullopt;
        bool isCastling = false;
        bool isEnPassant = false;
        std::string disambiguation;
    };

    Player& getMutableActivePlayer();
    std::string computeSanDisambiguation(const Position& from,
                                         const Position& to,
                                         PieceType pieceType,
                                         PieceColor activeColor) const;
    void recordCurrentPosition();
    void finalizeTurn(bool resetsHalfMoveClock);
    void appendCompletedMoveRecord(const PendingMove& pending,
                                   PieceColor playerColor,
                                   std::optional<PieceType> promotionChoice,
                                   GameStatus resultingStatus);
    void applyDrawResult(DrawReason reason);
    void commitMoveForClaim(const Position& from,
                            const Position& to,
                            std::optional<PieceType> promotionChoice,
                            const ClaimSimulation& sim);
    ClaimSimulation simulateMoveForClaim(const Position& from,
                                         const Position& to,
                                         std::optional<PieceType> promotionChoice) const;

    Board m_board;
    Player m_whitePlayer;
    Player m_blackPlayer;
    MoveValidator m_validator;
    GameRules m_rules;

    std::string m_gameId;
    GameMode m_mode = GameMode::Multiplayer;
    std::optional<Difficulty> m_difficulty;
    PieceColor m_currentTurn = PieceColor::White;
    GameStatus m_status = GameStatus::InProgress;
    GameState m_state = GameState::Playing;
    DrawReason m_drawReason = DrawReason::None;

    int m_halfMoveClock = 0;
    int m_fullMoveNumber = 1;
    std::unordered_map<std::string, int> m_positionCounts;
    std::vector<MoveRecord> m_moveHistory;
    std::optional<Position> m_pendingPromotionSquare;
    std::optional<PendingMove> m_pendingMove;
};

} // namespace chess
