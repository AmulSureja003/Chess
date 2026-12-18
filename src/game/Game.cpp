#include "game/Game.hpp"
#include "pieces/Piece.hpp"

#include <atomic>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace chess
{

namespace
{

std::string generateUniqueGameId()
{
    static std::atomic<unsigned long long> s_counter{0};
    const unsigned long long seq = ++s_counter;

    const auto now = std::chrono::system_clock::now();
    const std::time_t rawTime = std::chrono::system_clock::to_time_t(now);
    std::tm localTm{};
#if defined(_WIN32)
    localtime_s(&localTm, &rawTime);
#else
    localtime_r(&rawTime, &localTm);
#endif

    std::ostringstream oss;
    oss << "game-" << std::put_time(&localTm, "%Y%m%d-%H%M%S") << '-' << seq;
    return oss.str();
}

char pieceLetter(PieceType type)
{
    switch (type)
    {
    case PieceType::Pawn:
        return '\0';
    case PieceType::Knight:
        return 'N';
    case PieceType::Bishop:
        return 'B';
    case PieceType::Rook:
        return 'R';
    case PieceType::Queen:
        return 'Q';
    case PieceType::King:
        return 'K';
    }
    return '\0';
}

std::string buildMoveNotation(PieceType pieceType,
                              const Position& from,
                              const Position& to,
                              const std::string& disambiguation,
                              bool isCapture,
                              bool isCastling,
                              bool isEnPassant,
                              std::optional<PieceType> promotionType,
                              bool givesCheck,
                              bool givesCheckmate)
{
    std::string text;
    if (isCastling)
    {
        text = (to.col == 6) ? "O-O" : "O-O-O";
    }
    else if (pieceType == PieceType::Pawn)
    {
        if (isCapture)
        {
            text.push_back(static_cast<char>('a' + from.col));
            text.push_back('x');
        }
        text += to.toAlgebraic();
        if (promotionType.has_value())
        {
            text.push_back('=');
            const char promoChar = pieceLetter(*promotionType);
            text.push_back((promoChar != '\0') ? promoChar : 'Q');
        }
        if (isEnPassant)
        {
            text += " e.p.";
        }
    }
    else
    {
        const char letter = pieceLetter(pieceType);
        if (letter != '\0')
        {
            text.push_back(letter);
        }
        text += disambiguation;
        if (isCapture)
        {
            text.push_back('x');
        }
        text += to.toAlgebraic();
    }

    if (givesCheckmate)
    {
        text.push_back('#');
    }
    else if (givesCheck)
    {
        text.push_back('+');
    }
    return text;
}

std::optional<Difficulty> normalizeDifficultyForMode(GameMode mode,
                                                     std::optional<Difficulty> difficulty)
{
    if (mode != GameMode::SinglePlayer)
    {
        return std::nullopt;
    }
    return difficulty.value_or(Difficulty::Medium);
}

} // namespace

Game::Game(GameMode mode, std::optional<Difficulty> difficulty)
    : m_whitePlayer(PieceColor::White)
    , m_blackPlayer(PieceColor::Black)
    , m_mode(mode)
    , m_difficulty(normalizeDifficultyForMode(mode, difficulty))
{
    reset();
}

Game::Game(Difficulty difficulty, GameMode mode)
    : Game(mode, difficulty)
{
}

void Game::startNewGame(GameMode mode,
                        std::optional<Difficulty> difficulty,
                        const std::string& player1Name,
                        const std::string& player2Name)
{
    m_mode = mode;
    m_difficulty = normalizeDifficultyForMode(mode, difficulty);
    if (mode == GameMode::Multiplayer)
    {
        m_whitePlayer.setName(player1Name);
        m_blackPlayer.setName(player2Name);
    }
    else
    {
        m_whitePlayer.setName("Player 1");
        m_blackPlayer.setName("Player 2");
    }
    reset();
}

void Game::startNewGame(Difficulty difficulty, GameMode mode)
{
    startNewGame(mode, std::optional<Difficulty>(difficulty));
}

void Game::reset()
{
    m_board.setupStandardBoard();
    m_whitePlayer.reset();
    m_blackPlayer.reset();
    m_gameId = generateUniqueGameId();
    m_currentTurn = PieceColor::White;
    m_status = GameStatus::InProgress;
    m_state = GameState::Playing;
    m_drawReason = DrawReason::None;
    m_halfMoveClock = 0;
    m_fullMoveNumber = 1;
    m_positionCounts.clear();
    m_moveHistory.clear();
    m_pendingPromotionSquare = std::nullopt;
    m_pendingMove = std::nullopt;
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

std::string Game::getPlayerDisplayName(PieceColor color) const
{
    return getPlayer(color).getDisplayName(m_mode);
}

PieceColor Game::getCurrentTurn() const
{
    return m_currentTurn;
}

GameMode Game::getGameMode() const
{
    return m_mode;
}

bool Game::isSinglePlayer() const
{
    return m_mode == GameMode::SinglePlayer;
}

bool Game::isComputerTurn() const
{
    return m_mode == GameMode::SinglePlayer &&
           m_currentTurn == PieceColor::Black &&
           m_state == GameState::Playing &&
           !hasPendingPromotion() &&
           !isGameOver();
}

std::optional<Difficulty> Game::getDifficulty() const
{
    return m_difficulty;
}

Difficulty Game::getEffectiveDifficulty() const
{
    return m_difficulty.value_or(Difficulty::Medium);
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

std::string Game::getResultNotation() const
{
    if (m_status == GameStatus::Checkmate)
    {
        return (oppositeColor(m_currentTurn) == PieceColor::White) ? "1-0" : "0-1";
    }
    if (m_status == GameStatus::Stalemate || m_status == GameStatus::Draw)
    {
        return "1/2-1/2";
    }
    return "*";
}

int Game::getHalfMoveClock() const
{
    return m_halfMoveClock;
}

int Game::getFullMoveNumber() const
{
    return m_fullMoveNumber;
}

int Game::getCurrentPositionCount() const
{
    const std::string key = m_rules.buildPositionKey(m_board, m_currentTurn, m_validator);
    const auto it = m_positionCounts.find(key);
    return (it != m_positionCounts.end()) ? it->second : 0;
}

const std::string& Game::getGameId() const
{
    return m_gameId;
}

const std::vector<MoveRecord>& Game::getMoveHistory() const
{
    return m_moveHistory;
}

bool Game::canSaveGame() const
{
    return m_state == GameState::Playing && !hasPendingPromotion() && !isGameOver();
}

GameSnapshot Game::exportSnapshot() const
{
    GameSnapshot snapshot;
    snapshot.gameId = m_gameId;
    snapshot.gameMode = m_mode;
    snapshot.difficulty = m_difficulty;
    snapshot.currentTurn = m_currentTurn;
    snapshot.status = m_status;
    snapshot.state = m_state;
    snapshot.drawReason = m_drawReason;
    snapshot.halfMoveClock = m_halfMoveClock;
    snapshot.fullMoveNumber = m_fullMoveNumber;
    snapshot.castlingRights = m_board.getCastlingRights();
    snapshot.enPassantTarget = m_board.getEnPassantTarget();
    snapshot.whiteScore = m_whitePlayer.getScore();
    snapshot.blackScore = m_blackPlayer.getScore();
    snapshot.player1Name = m_whitePlayer.getName();
    snapshot.player2Name = m_blackPlayer.getName();
    snapshot.whiteCaptured = m_whitePlayer.getCapturedPieces();
    snapshot.blackCaptured = m_blackPlayer.getCapturedPieces();
    snapshot.positionCounts = m_positionCounts;
    snapshot.moveHistory = m_moveHistory;

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const Position pos{row, col};
            const Piece* piece = m_board.getPiece(pos);
            if (piece != nullptr)
            {
                snapshot.pieces.push_back(PieceSnapshot{
                    pos,
                    piece->getType(),
                    piece->getColor(),
                    piece->hasMoved()
                });
            }
        }
    }

    return snapshot;
}

bool Game::restoreFromSnapshot(const GameSnapshot& snapshot)
{
    if (snapshot.gameId.empty() ||
        snapshot.state != GameState::Playing ||
        snapshot.halfMoveClock < 0 ||
        snapshot.fullMoveNumber < 1 ||
        snapshot.whiteScore < 0 ||
        snapshot.blackScore < 0)
    {
        return false;
    }

    if (snapshot.status != GameStatus::InProgress && snapshot.status != GameStatus::Check)
    {
        return false;
    }

    if (snapshot.enPassantTarget.has_value() && !Board::isWithinBounds(*snapshot.enPassantTarget))
    {
        return false;
    }

    Board restoredBoard;
    restoredBoard.clear();

    int whiteKings = 0;
    int blackKings = 0;
    for (const PieceSnapshot& entry : snapshot.pieces)
    {
        if (!Board::isWithinBounds(entry.position) || !restoredBoard.isEmpty(entry.position))
        {
            return false;
        }
        auto piece = Board::createPiece(entry.type, entry.color, entry.hasMoved);
        if (!piece)
        {
            return false;
        }
        if (entry.type == PieceType::King)
        {
            if (entry.color == PieceColor::White)
            {
                ++whiteKings;
            }
            else
            {
                ++blackKings;
            }
        }
        restoredBoard.setPiece(entry.position, std::move(piece));
    }

    if (whiteKings != 1 || blackKings != 1)
    {
        return false;
    }

    restoredBoard.setCastlingRights(snapshot.castlingRights);
    restoredBoard.setEnPassantTarget(snapshot.enPassantTarget);

    // Ensure restored board is actually still playable (not checkmate, stalemate, or dead position)
    const GameStatus evaluatedStatus =
        m_rules.evaluateStatus(restoredBoard, snapshot.currentTurn, m_validator);
    if (evaluatedStatus == GameStatus::Checkmate ||
        evaluatedStatus == GameStatus::Stalemate ||
        m_rules.isDeadPosition(restoredBoard))
    {
        return false;
    }

    m_board = std::move(restoredBoard);
    if (snapshot.gameMode == GameMode::Multiplayer)
    {
        m_whitePlayer.setName(snapshot.player1Name);
        m_blackPlayer.setName(snapshot.player2Name);
    }
    else
    {
        m_whitePlayer.setName("Player 1");
        m_blackPlayer.setName("Player 2");
    }
    m_whitePlayer.restoreState(snapshot.whiteScore, snapshot.whiteCaptured);
    m_blackPlayer.restoreState(snapshot.blackScore, snapshot.blackCaptured);
    m_gameId = snapshot.gameId;
    m_mode = snapshot.gameMode;
    m_difficulty = normalizeDifficultyForMode(snapshot.gameMode, snapshot.difficulty);
    m_currentTurn = snapshot.currentTurn;
    m_status = evaluatedStatus;
    m_state = GameState::Playing;
    m_drawReason = DrawReason::None;
    m_halfMoveClock = snapshot.halfMoveClock;
    m_fullMoveNumber = snapshot.fullMoveNumber;
    m_positionCounts = snapshot.positionCounts;
    m_moveHistory = snapshot.moveHistory;
    m_pendingPromotionSquare = std::nullopt;
    m_pendingMove = std::nullopt;

    const std::string currentKey = m_rules.buildPositionKey(m_board, m_currentTurn, m_validator);
    if (m_positionCounts.find(currentKey) == m_positionCounts.end())
    {
        m_positionCounts[currentKey] = 1;
    }

    return true;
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
    return m_rules.isMoveHighlightingEnabled(m_mode, m_difficulty);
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

bool Game::makeMove(const Position& from,
                    const Position& to,
                    std::optional<PieceType> promotionChoice)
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

    if (selectedMove->isPromotion && promotionChoice.has_value() &&
        (*promotionChoice == PieceType::Pawn || *promotionChoice == PieceType::King))
    {
        return false;
    }

    const Piece* movingPiece = m_board.getPiece(from);
    const bool isPawnMove = (movingPiece != nullptr && movingPiece->getType() == PieceType::Pawn);
    const bool resetsHalfMoveClock = isPawnMove || selectedMove->isCapture;

    PendingMove pending;
    pending.from = from;
    pending.to = to;
    pending.pieceType = (movingPiece != nullptr) ? movingPiece->getType() : PieceType::Pawn;
    pending.isCapture = selectedMove->isCapture;
    pending.isCastling = selectedMove->isCastling;
    pending.isEnPassant = selectedMove->isEnPassant;
    pending.disambiguation =
        computeSanDisambiguation(from, to, pending.pieceType, m_currentTurn);

    if (selectedMove->isCapture)
    {
        const Position capturedPos =
            selectedMove->isEnPassant ? Position{from.row, to.col} : to;
        const Piece* captured = m_board.getPiece(capturedPos);
        if (captured != nullptr)
        {
            pending.capturedType = captured->getType();
            getMutableActivePlayer().addCapturedPiece(captured->getType(), captured->getPointValue());
        }
    }

    if (!m_board.movePiece(from, to))
    {
        return false;
    }

    m_pendingMove = pending;

    if (selectedMove->isPromotion)
    {
        m_pendingPromotionSquare = to;
        m_state = GameState::PromotionPending;
        if (promotionChoice.has_value())
        {
            return completePromotion(*promotionChoice);
        }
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
    const PendingMove pending = m_pendingMove.value_or(PendingMove{});
    m_pendingMove = std::nullopt;

    const PieceColor nextTurn = oppositeColor(m_currentTurn);
    const GameStatus boardStatus = m_rules.evaluateStatus(m_board, nextTurn, m_validator);
    appendCompletedMoveRecord(pending, m_currentTurn, promotionType, boardStatus);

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

std::string Game::computeSanDisambiguation(const Position& from,
                                           const Position& to,
                                           PieceType pieceType,
                                           PieceColor activeColor) const
{
    if (pieceType == PieceType::Pawn || pieceType == PieceType::King)
    {
        return {};
    }

    bool anyOther = false;
    bool sameFile = false;
    bool sameRank = false;

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const Position otherPos{row, col};
            if (otherPos == from)
            {
                continue;
            }
            const Piece* piece = m_board.getPiece(otherPos);
            if (piece == nullptr || piece->getColor() != activeColor ||
                piece->getType() != pieceType)
            {
                continue;
            }

            if (m_validator.isLegalMove(m_board, otherPos, to, activeColor))
            {
                anyOther = true;
                if (otherPos.col == from.col)
                {
                    sameFile = true;
                }
                if (otherPos.row == from.row)
                {
                    sameRank = true;
                }
            }
        }
    }

    if (!anyOther)
    {
        return {};
    }

    const char fileChar = static_cast<char>('a' + from.col);
    const char rankChar = static_cast<char>('8' - from.row);
    if (!sameFile)
    {
        return std::string{fileChar};
    }
    if (!sameRank)
    {
        return std::string{rankChar};
    }
    return std::string{fileChar, rankChar};
}

void Game::recordCurrentPosition()
{
    const std::string key = m_rules.buildPositionKey(m_board, m_currentTurn, m_validator);
    ++m_positionCounts[key];
}

void Game::finalizeTurn(bool resetsHalfMoveClock)
{
    const PieceColor movingPlayer = m_currentTurn;
    m_halfMoveClock = resetsHalfMoveClock ? 0 : (m_halfMoveClock + 1);
    m_currentTurn = oppositeColor(m_currentTurn);

    const std::string key = m_rules.buildPositionKey(m_board, m_currentTurn, m_validator);
    const int occurrences = ++m_positionCounts[key];

    const GameStatus boardStatus = m_rules.evaluateStatus(m_board, m_currentTurn, m_validator);

    if (m_pendingMove.has_value())
    {
        appendCompletedMoveRecord(*m_pendingMove, movingPlayer, std::nullopt, boardStatus);
        m_pendingMove = std::nullopt;
    }

    if (movingPlayer == PieceColor::Black)
    {
        ++m_fullMoveNumber;
    }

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

void Game::appendCompletedMoveRecord(const PendingMove& pending,
                                     PieceColor playerColor,
                                     std::optional<PieceType> promotionChoice,
                                     GameStatus resultingStatus)
{
    const bool givesCheck = (resultingStatus == GameStatus::Check);
    const bool givesCheckmate = (resultingStatus == GameStatus::Checkmate);

    MoveRecord record;
    record.fullMoveNumber = m_fullMoveNumber;
    record.playerColor = playerColor;
    record.pieceType = pending.pieceType;
    record.from = pending.from;
    record.to = pending.to;
    record.isCapture = pending.isCapture;
    record.capturedType = pending.capturedType;
    record.isCastling = pending.isCastling;
    record.isEnPassant = pending.isEnPassant;
    record.promotionType = promotionChoice;
    record.givesCheck = givesCheck;
    record.givesCheckmate = givesCheckmate;
    record.notation = buildMoveNotation(pending.pieceType,
                                        pending.from,
                                        pending.to,
                                        pending.disambiguation,
                                        pending.isCapture,
                                        pending.isCastling,
                                        pending.isEnPassant,
                                        promotionChoice,
                                        givesCheck,
                                        givesCheckmate);
    m_moveHistory.push_back(std::move(record));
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
    const Piece* movingPiece = m_board.getPiece(from);
    PendingMove pending;
    pending.from = from;
    pending.to = to;
    pending.pieceType = (movingPiece != nullptr) ? movingPiece->getType() : PieceType::Pawn;
    pending.isCapture = sim.isCapture;
    pending.isCastling = (pending.pieceType == PieceType::King && std::abs(to.col - from.col) == 2);
    pending.isEnPassant = sim.isEnPassant;
    pending.disambiguation =
        computeSanDisambiguation(from, to, pending.pieceType, m_currentTurn);

    if (sim.isCapture)
    {
        const Position capturedPos = sim.isEnPassant ? Position{from.row, to.col} : to;
        const Piece* captured = m_board.getPiece(capturedPos);
        if (captured != nullptr)
        {
            pending.capturedType = captured->getType();
            getMutableActivePlayer().addCapturedPiece(captured->getType(), captured->getPointValue());
        }
    }

    m_board.movePiece(from, to);
    if (sim.isPromotion && promotionChoice.has_value())
    {
        m_board.promotePawn(to, *promotionChoice);
    }

    const GameStatus nextStatus = m_rules.evaluateStatus(m_board, sim.nextTurn, m_validator);
    appendCompletedMoveRecord(
        pending,
        m_currentTurn,
        sim.isPromotion ? promotionChoice : std::nullopt,
        nextStatus);

    if (m_currentTurn == PieceColor::Black)
    {
        ++m_fullMoveNumber;
    }

    m_halfMoveClock = sim.nextHalfMoveClock;
    m_currentTurn = sim.nextTurn;
    m_pendingMove = std::nullopt;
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
