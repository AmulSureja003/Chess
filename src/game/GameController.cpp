#include "game/GameController.hpp"

namespace chess
{

GameController::GameController(ai::AISearchConfig aiConfig)
    : m_computerPlayer(aiConfig)
{
}

GameController::~GameController()
{
    stopThinking();
}

void GameController::startNewGame(GameMode mode,
                                  std::optional<Difficulty> difficulty,
                                  const std::string& player1Name,
                                  const std::string& player2Name)
{
    stopThinking();
    m_game.startNewGame(mode, difficulty, player1Name, player2Name);
    triggerComputerMoveIfNeeded();
}

void GameController::restart()
{
    stopThinking();
    m_game.reset();
    triggerComputerMoveIfNeeded();
}

bool GameController::restoreFromSnapshot(const GameSnapshot& snapshot)
{
    stopThinking();
    if (!m_game.restoreFromSnapshot(snapshot))
    {
        return false;
    }

    // If a Single Player game was saved on the Computer's turn, resume AI search automatically
    triggerComputerMoveIfNeeded();
    return true;
}

void GameController::stopThinking()
{
    ++m_generationToken;
    m_computerPlayer.cancelAndJoin();
}

bool GameController::isHumanInteractionAllowed() const
{
    return m_game.getState() == GameState::Playing &&
           !m_game.isComputerTurn() &&
           !m_computerPlayer.isThinking();
}

bool GameController::isComputerThinking() const
{
    return m_computerPlayer.isThinking() || m_game.isComputerTurn();
}

bool GameController::tryHumanMove(const Position& from, const Position& to)
{
    if (!isHumanInteractionAllowed())
    {
        return false;
    }

    if (!m_game.makeMove(from, to))
    {
        return false;
    }

    ++m_generationToken;
    triggerComputerMoveIfNeeded();
    return true;
}

bool GameController::completeHumanPromotion(PieceType promotionType)
{
    if (m_computerPlayer.isThinking())
    {
        return false;
    }

    if (!m_game.completePromotion(promotionType))
    {
        return false;
    }

    ++m_generationToken;
    triggerComputerMoveIfNeeded();
    return true;
}

bool GameController::claimThreefoldRepetition()
{
    if (!isHumanInteractionAllowed())
    {
        return false;
    }

    if (!m_game.claimThreefoldRepetition())
    {
        return false;
    }

    stopThinking();
    return true;
}

bool GameController::claimFiftyMoveRule()
{
    if (!isHumanInteractionAllowed())
    {
        return false;
    }

    if (!m_game.claimFiftyMoveRule())
    {
        return false;
    }

    stopThinking();
    return true;
}

bool GameController::update()
{
    if (!m_game.isComputerTurn())
    {
        return false;
    }

    const std::optional<Move> readyMove = m_computerPlayer.consumeReadyMove(m_generationToken);
    if (!readyMove.has_value())
    {
        return false;
    }

    const std::optional<PieceType> promo =
        readyMove->isPromotion
            ? std::optional<PieceType>(readyMove->promotionType.value_or(PieceType::Queen))
            : std::nullopt;

    if (!m_game.makeMove(readyMove->from, readyMove->to, promo))
    {
        return false;
    }

    ++m_generationToken;
    return true;
}

const Game& GameController::getGame() const
{
    return m_game;
}

Game& GameController::getMutableGame()
{
    return m_game;
}

std::uint64_t GameController::getGenerationToken() const
{
    return m_generationToken;
}

void GameController::triggerComputerMoveIfNeeded()
{
    if (m_game.isComputerTurn())
    {
        m_computerPlayer.startSearch(
            m_game.getBoard(),
            PieceColor::Black,
            m_game.getEffectiveDifficulty(),
            m_generationToken);
    }
}

} // namespace chess
