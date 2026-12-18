#pragma once

#include "engine/Position.hpp"
#include "game/Game.hpp"
#include "game/GameController.hpp"
#include "gui/Renderer.hpp"

#include <SFML/System/Vector2.hpp>

#include <functional>
#include <optional>
#include <vector>

namespace chess::input
{

// Manages board selection, click-to-move, drag-and-drop, and interaction blocking
class BoardController
{
public:
    void setModalDialogOpen(bool open);
    bool isModalDialogOpen() const;
    bool isBoardBlocked(const Game& game) const;

    void handleLeftPress(sf::Vector2f viewPos, Game& game, const gui::Renderer& renderer);
    void handleLeftPress(sf::Vector2f viewPos,
                         GameController& controller,
                         const gui::Renderer& renderer);
    void handleMouseMove(sf::Vector2f viewPos, const Game& game);
    void handleLeftRelease(sf::Vector2f viewPos, Game& game, const gui::Renderer& renderer);
    void handleLeftRelease(sf::Vector2f viewPos,
                           GameController& controller,
                           const gui::Renderer& renderer);
    void handleRightClick();
    void handleEscape();

    void clearSelection();
    void updateCheckIndicator(const Game& game);

    const gui::BoardVisualState& getVisualState() const;
    const std::vector<Position>& getSelectedLegalDestinations() const;

private:
    using MoveExecutor = std::function<bool(const Position&, const Position&)>;

    void processLeftPress(sf::Vector2f viewPos,
                          const Game& game,
                          const gui::Renderer& renderer,
                          const MoveExecutor& executeMove);
    void processLeftRelease(sf::Vector2f viewPos,
                            const Game& game,
                            const gui::Renderer& renderer,
                            const MoveExecutor& executeMove);
    bool isLegalDestination(const Position& target) const;

    static constexpr float DRAG_THRESHOLD_PIXELS = 6.0f;

    gui::BoardVisualState m_visualState;
    std::vector<Position> m_legalDestinations;

    std::optional<Position> m_dragCandidate;
    sf::Vector2f m_pressOrigin{0.f, 0.f};
    bool m_modalDialogOpen = false;
};

} // namespace chess::input
