#include "game/Game.hpp"
#include "pieces/Piece.hpp"

namespace chess
{

Game::Game(Difficulty difficulty)
    : m_whitePlayer(PieceColor::White)
    , m_blackPlayer(PieceColor::Black)
    , m_difficulty(difficulty)
{
    reset();
}

void Game::startNewGame(Difficulty difficulty)
{
    m_difficulty = difficulty;
    reset();
}

void Game::reset()
{
    m_board.setupStandardBoard();
    m_whitePlayer.reset();
    m_blackPlayer.reset();
    m_currentTurn = PieceColor::White;
    m_status = GameStatus::InProgress;
    m_state = GameState::Playing;
    m_drawReason = DrawReason::None;
    m_halfMoveClock = 0;
    m_positionCounts.clear();
    m_pendingPromotionSquare = std::nullopt;
    recordCurrentPosition();
}

const Board& Game::getBoard() const
{
    return m_board;
}

const Player& Game::getPlayer(PieceColor color) const
{
    return (color == PieceColor::White) ? m_whitePlayer : m_blackPlayer;
}

const Player& Game::getPlayer1() const
{
    return m_whitePlayer;
}

const Player& Game::getPlayer2() const
{
    return m_blackPlayer;
}

const Player& Game::getActivePlayer() const
{
    return (m_currentTurn == PieceColor::White) ? m_whitePlayer : m_blackPlayer;
}

PieceColor Game::getCurrentTurn() const
{
    return m_currentTurn;
}

Difficulty Game::getDifficulty() const
{
    return m_difficulty;
}

GameStatus Game::getStatus() const
{
    return m_status;
}

GameState Game::getState() const
{
    return m_state;
}

DrawReason Game::getDrawReason() const
{
    return m_drawReason;
}

bool Game::isGameOver() const
{
    return m_state == GameState::GameOver;
}

std::optional<PieceColor> Game::getWinner() const
{
    if (m_status == GameStatus::Checkmate)
    {
        return oppositeColor(m_currentTurn);
    }
    return std::nullopt;
}

std::optional<PieceColor> Game::getLoser() const
{
    if (m_status == GameStatus::Checkmate)
    {
        return m_currentTurn;
    }
    return std::nullopt;
}

int Game::getHalfMoveClock() const
{
    return m_halfMoveClock;
}

int Game::getCurrentPositionCount() const
{
    const std::string key = m_rules.buildPositionKey(m_board, m_currentTurn, m_validator);
    const auto it = m_positionCounts.find(key);
    return (it != m_positionCounts.end()) ? it->second : 0;
}

bool Game::hasPendingPromotion() const
{
    return m_state == GameState::PromotionPending && m_pendingPromotionSquare.has_value();
}

std::optional<Position> Game::getPendingPromotionSquare() const
{
    return m_pendingPromotionSquare;
}

bool Game::isMoveHighlightingEnabled() const
{
    return m_rules.isMoveHighlightingEnabled(m_difficulty);
}

std::vector<Position> Game::getLegalDestinations(const Position& from) const
{
    std::vector<Position> destinations;
    if (m_state != GameState::Playing || !m_board.isFriendlyPiece(from, m_currentTurn))
    {
        return destinations;
    }

    const std::vector<Move> legalMoves = m_validator.getLegalMoves(m_board, from);
    destinations.reserve(legalMoves.size());
    for (const Move& move : legalMoves)
    {
        destinations.push_back(move.to);
    }
    return destinations;
}

bool Game::makeMove(const Position& from, const Position& to)
{
    if (m_state != GameState::Playing || !m_board.isFriendlyPiece(from, m_currentTurn))
    {
        return false;
    }

    std::optional<Move> selectedMove;
    for (const Move& move : m_validator.getLegalMoves(m_board, from))
    {
        if (move.to == to)
        {
            selectedMove = move;
            break;
        }
    }

    if (!selectedMove.has_value())
    {
        return false;
    }

    const Piece* movingPiece = m_board.getPiece(from);
    const bool isPawnMove = (movingPiece != nullptr && movingPiece->getType() == PieceType::Pawn);
    const bool resetsHalfMoveClock = isPawnMove || selectedMove->isCapture;

    if (selectedMove->isCapture)
    {
        const Position capturedPos =
            selectedMove->isEnPassant ? Position{from.row, to.col} : to;
        const Piece* captured = m_board.getPiece(capturedPos);
        if (captured != nullptr)
        {
            getMutableActivePlayer().addCapturedPiece(captured->getType(), captured->getPointValue());
        }
    }

    if (!m_board.movePiece(from, to))
    {
        return false;
    }

    if (selectedMove->isPromotion)
    {
        m_pendingPromotionSquare = to;
        m_state = GameState::PromotionPending;
        return true;
    }

    finalizeTurn(resetsHalfMoveClock);
    return true;
}

bool Game::completePromotion(PieceType promotionType)
{
    if (!hasPendingPromotion())
    {
        return false;
    }

    if (!m_board.promotePawn(*m_pendingPromotionSquare, promotionType))
    {
        return false;
    }

    m_pendingPromotionSquare = std::nullopt;
    // Promotion always completes a pawn move, so the halfmove clock resets
    finalizeTurn(true);
    return true;
}

bool Game::canClaimThreefoldRepetition() const
{
    return m_state == GameState::Playing && getCurrentPositionCount() >= 3;
}

bool Game::canClaimThreefoldRepetitionWithMove(
    const Position& from,
    const Position& to,
    std::optional<PieceType> promotionChoice) const
{
    const ClaimSimulation sim = simulateMoveForClaim(from, to, promotionChoice);
    if (!sim.valid || sim.isCheckmate)
    {
        return false;
    }

    const std::string nextKey =
        m_rules.buildPositionKey(sim.nextBoard, sim.nextTurn, m_validator);
    const auto it = m_positionCounts.find(nextKey);
    return it != m_positionCounts.end() && it->second >= 2;
}

bool Game::claimThreefoldRepetition()
{
    if (!canClaimThreefoldRepetition())
    {
        return false;
    }

    applyDrawResult(DrawReason::ThreefoldRepetition);
    return true;
}

bool Game::claimThreefoldRepetitionWithMove(
    const Position& from,
    const Position& to,
    std::optional<PieceType> promotionChoice)
{
    if (!canClaimThreefoldRepetitionWithMove(from, to, promotionChoice))
    {
        return false;
    }

    const ClaimSimulation sim = simulateMoveForClaim(from, to, promotionChoice);
    commitMoveForClaim(from, to, promotionChoice, sim);
    applyDrawResult(DrawReason::ThreefoldRepetition);
    return true;
}

bool Game::canClaimFiftyMoveRule() const
{
    return m_state == GameState::Playing && m_halfMoveClock >= 100;
}

bool Game::canClaimFiftyMoveRuleWithMove(
    const Position& from,
    const Position& to,
    std::optional<PieceType> promotionChoice) const
{
    const ClaimSimulation sim = simulateMoveForClaim(from, to, promotionChoice);
    if (!sim.valid || sim.isCheckmate)
    {
        return false;
    }

    return sim.nextHalfMoveClock >= 100;
}

bool Game::claimFiftyMoveRule()
{
    if (!canClaimFiftyMoveRule())
    {
        return false;
    }

    applyDrawResult(DrawReason::FiftyMoveRule);
    return true;
}

bool Game::claimFiftyMoveRuleWithMove(
    const Position& from,
    const Position& to,
    std::optional<PieceType> promotionChoice)
{
    if (!canClaimFiftyMoveRuleWithMove(from, to, promotionChoice))
    {
        return false;
    }

    const ClaimSimulation sim = simulateMoveForClaim(from, to, promotionChoice);
    commitMoveForClaim(from, to, promotionChoice, sim);
    applyDrawResult(DrawReason::FiftyMoveRule);
    return true;
}

Player& Game::getMutableActivePlayer()
{
    return (m_currentTurn == PieceColor::White) ? m_whitePlayer : m_blackPlayer;
}

void Game::recordCurrentPosition()
{
    const std::string key = m_rules.buildPositionKey(m_board, m_currentTurn, m_validator);
    ++m_positionCounts[key];
}

void Game::finalizeTurn(bool resetsHalfMoveClock)
{
    m_halfMoveClock = resetsHalfMoveClock ? 0 : (m_halfMoveClock + 1);
    m_currentTurn = oppositeColor(m_currentTurn);

    const std::string key = m_rules.buildPositionKey(m_board, m_currentTurn, m_validator);
    const int occurrences = ++m_positionCounts[key];

    const GameStatus boardStatus = m_rules.evaluateStatus(m_board, m_currentTurn, m_validator);

    // Checkmate and stalemate take precedence over automatic repetition and move-count draws
    if (boardStatus == GameStatus::Checkmate)
    {
        m_status = GameStatus::Checkmate;
        m_drawReason = DrawReason::None;
        m_state = GameState::GameOver;
        return;
    }

    if (boardStatus == GameStatus::Stalemate)
    {
        applyDrawResult(DrawReason::Stalemate);
        m_status = GameStatus::Stalemate;
        return;
    }

    if (m_rules.isDeadPosition(m_board))
    {
        applyDrawResult(DrawReason::DeadPosition);
        return;
    }

    if (occurrences >= 5)
    {
        applyDrawResult(DrawReason::FivefoldRepetition);
        return;
    }

    if (m_halfMoveClock >= 150)
    {
        applyDrawResult(DrawReason::SeventyFiveMoveRule);
        return;
    }

    m_status = boardStatus;
    m_drawReason = DrawReason::None;
    m_state = GameState::Playing;
}

void Game::applyDrawResult(DrawReason reason)
{
    m_status = GameStatus::Draw;
    m_drawReason = reason;
    m_state = GameState::GameOver;
}

void Game::commitMoveForClaim(const Position& from,
                              const Position& to,
                              std::optional<PieceType> promotionChoice,
                              const ClaimSimulation& sim)
{
    if (sim.isCapture)
    {
        const Position capturedPos = sim.isEnPassant ? Position{from.row, to.col} : to;
        const Piece* captured = m_board.getPiece(capturedPos);
        if (captured != nullptr)
        {
            getMutableActivePlayer().addCapturedPiece(captured->getType(), captured->getPointValue());
        }
    }

    m_board.movePiece(from, to);
    if (sim.isPromotion && promotionChoice.has_value())
    {
        m_board.promotePawn(to, *promotionChoice);
    }

    m_halfMoveClock = sim.nextHalfMoveClock;
    m_currentTurn = sim.nextTurn;
    recordCurrentPosition();
}

Game::ClaimSimulation Game::simulateMoveForClaim(
    const Position& from,
    const Position& to,
    std::optional<PieceType> promotionChoice) const
{
    ClaimSimulation sim;
    if (m_state != GameState::Playing || !m_board.isFriendlyPiece(from, m_currentTurn))
    {
        return sim;
    }

    std::optional<Move> selectedMove;
    for (const Move& move : m_validator.getLegalMoves(m_board, from))
    {
        if (move.to == to)
        {
            selectedMove = move;
            break;
        }
    }

    if (!selectedMove.has_value())
    {
        return sim;
    }

    const Piece* movingPiece = m_board.getPiece(from);
    const bool isPawnMove = (movingPiece != nullptr && movingPiece->getType() == PieceType::Pawn);

    sim.nextBoard = m_board;
    if (!sim.nextBoard.movePiece(from, to))
    {
        return sim;
    }

    if (selectedMove->isPromotion)
    {
        if (!promotionChoice.has_value() || !sim.nextBoard.promotePawn(to, *promotionChoice))
        {
            return sim;
        }
    }

    sim.valid = true;
    sim.nextTurn = oppositeColor(m_currentTurn);
    sim.nextHalfMoveClock = (isPawnMove || selectedMove->isCapture) ? 0 : (m_halfMoveClock + 1);
    sim.isCapture = selectedMove->isCapture;
    sim.isEnPassant = selectedMove->isEnPassant;
    sim.isPromotion = selectedMove->isPromotion;
    sim.isCheckmate =
        m_rules.evaluateStatus(sim.nextBoard, sim.nextTurn, m_validator) == GameStatus::Checkmate;
    return sim;
}

} // namespace chess
