#pragma once

#include "ai/ComputerPlayer.hpp"
#include "engine/ChessTypes.hpp"
#include "engine/Position.hpp"
#include "game/Game.hpp"

#include <cstdint>
#include <optional>

namespace chess
{

// Orchestrates match turns, gating human interaction during computer search and managing cancellation
class GameController
{
public:
    GameController() = default;
    explicit GameController(ai::AISearchConfig aiConfig);
    ~GameController();

    GameController(const GameController&) = delete;
    GameController& operator=(const GameController&) = delete;

    void startNewGame(GameMode mode,
                      std::optional<Difficulty> difficulty = std::nullopt,
                      const std::string& player1Name = "Player 1",
                      const std::string& player2Name = "Player 2");
    void restart();
    bool restoreFromSnapshot(const GameSnapshot& snapshot);
    void stopThinking();

    bool isHumanInteractionAllowed() const;
    bool isComputerThinking() const;

    bool tryHumanMove(const Position& from, const Position& to);
    bool completeHumanPromotion(PieceType promotionType);
    bool claimThreefoldRepetition();
    bool claimFiftyMoveRule();

    // Polls completed background AI search; returns true if a computer move was applied
    bool update();

    const Game& getGame() const;
    Game& getMutableGame();
    std::uint64_t getGenerationToken() const;

private:
    void triggerComputerMoveIfNeeded();

    Game m_game;
    ai::ComputerPlayer m_computerPlayer;
    std::uint64_t m_generationToken = 1;
};

} // namespace chess
