#pragma once

#include "engine/Board.hpp"
#include "engine/ChessTypes.hpp"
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

// Coordinates a complete chess match, tracking in-memory repetition, move clocks, and results
class Game
{
public:
    explicit Game(Difficulty difficulty = Difficulty::Medium);

    void startNewGame(Difficulty difficulty);
    void reset();

    const Board& getBoard() const;
    const Player& getPlayer(PieceColor color) const;
    const Player& getPlayer1() const;
    const Player& getPlayer2() const;
    const Player& getActivePlayer() const;
    PieceColor getCurrentTurn() const;
    Difficulty getDifficulty() const;
    GameStatus getStatus() const;
    GameState getState() const;
    DrawReason getDrawReason() const;

    bool isGameOver() const;
    std::optional<PieceColor> getWinner() const;
    std::optional<PieceColor> getLoser() const;

    int getHalfMoveClock() const;
    int getCurrentPositionCount() const;

    bool hasPendingPromotion() const;
    std::optional<Position> getPendingPromotionSquare() const;

    bool isMoveHighlightingEnabled() const;
    std::vector<Position> getLegalDestinations(const Position& from) const;

    bool makeMove(const Position& from, const Position& to);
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

    Player& getMutableActivePlayer();
    void recordCurrentPosition();
    void finalizeTurn(bool resetsHalfMoveClock);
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

    Difficulty m_difficulty = Difficulty::Medium;
    PieceColor m_currentTurn = PieceColor::White;
    GameStatus m_status = GameStatus::InProgress;
    GameState m_state = GameState::Playing;
    DrawReason m_drawReason = DrawReason::None;

    int m_halfMoveClock = 0;
    std::unordered_map<std::string, int> m_positionCounts;
    std::optional<Position> m_pendingPromotionSquare;
};

} // namespace chess
