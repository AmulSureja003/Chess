#include "input/BoardController.hpp"
#include "pieces/Piece.hpp"

#include <algorithm>
#include <cmath>

namespace chess::input
{

void BoardController::setModalDialogOpen(bool open)
{
    m_modalDialogOpen = open;
    if (m_modalDialogOpen)
    {
        clearSelection();
    }
}

bool BoardController::isModalDialogOpen() const
{
    return m_modalDialogOpen;
}

bool BoardController::isBoardBlocked(const Game& game) const
{
    return m_modalDialogOpen ||
           game.hasPendingPromotion() ||
           game.isGameOver() ||
           game.isComputerTurn();
}

void BoardController::handleLeftPress(sf::Vector2f viewPos,
                                      Game& game,
                                      const gui::Renderer& renderer)
{
    processLeftPress(viewPos, game, renderer,
                     [&game](const Position& from, const Position& to)
                     {
                         return game.makeMove(from, to);
                     });
}

void BoardController::handleLeftPress(sf::Vector2f viewPos,
                                      GameController& controller,
                                      const gui::Renderer& renderer)
{
    if (controller.isComputerThinking())
    {
        clearSelection();
        return;
    }

    processLeftPress(viewPos, controller.getGame(), renderer,
                     [&controller](const Position& from, const Position& to)
                     {
                         return controller.tryHumanMove(from, to);
                     });
}

void BoardController::processLeftPress(sf::Vector2f viewPos,
                                       const Game& game,
                                       const gui::Renderer& renderer,
                                       const MoveExecutor& executeMove)
{
    if (isBoardBlocked(game))
    {
        clearSelection();
        return;
    }

    const std::optional<Position> clicked = renderer.pixelToBoard(viewPos);
    if (!clicked.has_value())
    {
        clearSelection();
        return;
    }

    // Selecting or switching to a friendly piece also arms drag-and-drop from that square
    if (game.getBoard().isFriendlyPiece(*clicked, game.getCurrentTurn()))
    {
        m_visualState.selectedSquare = *clicked;
        m_legalDestinations = game.getLegalDestinations(*clicked);
        m_visualState.legalMoveHighlights.clear();
        m_visualState.legalCaptureHighlights.clear();

        // Populate visual move/capture highlights strictly in Easy and Medium modes
        if (game.isMoveHighlightingEnabled())
        {
            const Board& board = game.getBoard();
            const Piece* selectedPiece = board.getPiece(*clicked);
            const PieceColor turn = game.getCurrentTurn();
            const std::optional<Position> epTarget = board.getEnPassantTarget();

            for (const Position& dest : m_legalDestinations)
            {
                const bool isNormalCapture = board.isOpponentPiece(dest, turn);
                const bool isEnPassantCapture =
                    selectedPiece != nullptr &&
                    selectedPiece->getType() == PieceType::Pawn &&
                    epTarget.has_value() &&
                    dest == *epTarget &&
                    dest.col != clicked->col &&
                    board.isEmpty(dest);

                if (isNormalCapture || isEnPassantCapture)
                {
                    m_visualState.legalCaptureHighlights.push_back(dest);
                }
                else
                {
                    m_visualState.legalMoveHighlights.push_back(dest);
                }
            }
        }

        m_dragCandidate = *clicked;
        m_pressOrigin = viewPos;
        m_visualState.dragCursorPos = viewPos;
        m_visualState.isDragging = false;
        m_visualState.draggingFrom.reset();
        return;
    }

    // Clicking a legal destination executes click-to-move once and clears drag/selection
    if (m_visualState.selectedSquare.has_value() && isLegalDestination(*clicked))
    {
        executeMove(*m_visualState.selectedSquare, *clicked);
    }

    clearSelection();
}

void BoardController::handleMouseMove(sf::Vector2f viewPos, const Game& game)
{
    if (isBoardBlocked(game))
    {
        clearSelection();
        return;
    }

    if (!m_dragCandidate.has_value())
    {
        return;
    }

    m_visualState.dragCursorPos = viewPos;
    if (!m_visualState.isDragging)
    {
        const float dx = viewPos.x - m_pressOrigin.x;
        const float dy = viewPos.y - m_pressOrigin.y;
        if (std::hypot(dx, dy) >= DRAG_THRESHOLD_PIXELS)
        {
            m_visualState.isDragging = true;
            m_visualState.draggingFrom = m_dragCandidate;
        }
    }
}

void BoardController::handleLeftRelease(sf::Vector2f viewPos,
                                        Game& game,
                                        const gui::Renderer& renderer)
{
    processLeftRelease(viewPos, game, renderer,
                       [&game](const Position& from, const Position& to)
                       {
                           return game.makeMove(from, to);
                       });
}

void BoardController::handleLeftRelease(sf::Vector2f viewPos,
                                        GameController& controller,
                                        const gui::Renderer& renderer)
{
    if (controller.isComputerThinking())
    {
        clearSelection();
        return;
    }

    processLeftRelease(viewPos, controller.getGame(), renderer,
                       [&controller](const Position& from, const Position& to)
                       {
                           return controller.tryHumanMove(from, to);
                       });
}

void BoardController::processLeftRelease(sf::Vector2f viewPos,
                                         const Game& game,
                                         const gui::Renderer& renderer,
                                         const MoveExecutor& executeMove)
{
    if (isBoardBlocked(game))
    {
        clearSelection();
        return;
    }

    if (m_visualState.isDragging && m_visualState.draggingFrom.has_value())
    {
        const Position origin = *m_visualState.draggingFrom;
        const std::optional<Position> dropSquare = renderer.pixelToBoard(viewPos);

        bool moved = false;
        if (dropSquare.has_value() && *dropSquare != origin && isLegalDestination(*dropSquare))
        {
            moved = executeMove(origin, *dropSquare);
        }

        if (moved)
        {
            clearSelection();
        }
        else if (dropSquare.has_value() && *dropSquare == origin)
        {
            // Returned to origin square: snap piece back and keep it selected
            m_visualState.isDragging = false;
            m_visualState.draggingFrom.reset();
            m_dragCandidate.reset();
        }
        else
        {
            // Invalid drop elsewhere or off-board: return piece to origin and clear selection
            clearSelection();
        }
        return;
    }

    // Normal click release: disarm drag candidate while keeping selectedSquare intact
    m_dragCandidate.reset();
}

void BoardController::handleRightClick()
{
    clearSelection();
}

void BoardController::handleEscape()
{
    if (m_modalDialogOpen)
    {
        m_modalDialogOpen = false;
    }
    clearSelection();
}

void BoardController::clearSelection()
{
    m_visualState.selectedSquare.reset();
    m_visualState.legalMoveHighlights.clear();
    m_visualState.legalCaptureHighlights.clear();
    m_visualState.draggingFrom.reset();
    m_visualState.isDragging = false;
    m_dragCandidate.reset();
    m_legalDestinations.clear();
}

void BoardController::updateCheckIndicator(const Game& game)
{
    const GameStatus status = game.getStatus();
    if (status == GameStatus::Check || status == GameStatus::Checkmate)
    {
        m_visualState.checkedKingSquare = game.getBoard().findKing(game.getCurrentTurn());
    }
    else
    {
        m_visualState.checkedKingSquare.reset();
    }
}

const gui::BoardVisualState& BoardController::getVisualState() const
{
    return m_visualState;
}

const std::vector<Position>& BoardController::getSelectedLegalDestinations() const
{
    return m_legalDestinations;
}

bool BoardController::isLegalDestination(const Position& target) const
{
    return std::find(m_legalDestinations.begin(), m_legalDestinations.end(), target) !=
           m_legalDestinations.end();
}

} // namespace chess::input
