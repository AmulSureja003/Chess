#pragma once

#include "engine/ChessTypes.hpp"
#include "game/Game.hpp"
#include "gui/Button.hpp"
#include "resources/ResourceManager.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include <string>

namespace chess::gui
{

enum class HudAction
{
    None,
    SaveGame,
    RestartGame,
    MainMenu,
    ClaimDraw
};

// Renders synchronized player info, scores, captured pieces, match status, and action buttons
class GameplayHud
{
public:
    GameplayHud();

    void updateLayout(const sf::FloatRect& sidebarBounds);
    void syncWithGame(const Game& game);
    void setComputerThinking(bool thinking);

    void handleMouseMove(sf::Vector2f viewPos);
    void handleLeftPress(sf::Vector2f viewPos);
    HudAction handleLeftRelease(sf::Vector2f viewPos);

    void render(sf::RenderTarget& target,
                const resources::ResourceManager& resources,
                const Game& game) const;

    static std::string difficultyLabel(Difficulty difficulty);
    static std::string statusLabel(const Game& game, bool computerThinking = false);

    const sf::FloatRect& getStatusCardBounds() const;
    const sf::FloatRect& getPlayer1CardBounds() const;
    const sf::FloatRect& getPlayer2CardBounds() const;
    const Button& getSaveButton() const;
    const Button& getRestartButton() const;
    const Button& getMainMenuButton() const;
    const Button& getClaimDrawButton() const;
    bool isClaimDrawVisible() const;

private:
    void drawPlayerCard(sf::RenderTarget& target,
                        const resources::ResourceManager& resources,
                        const sf::FloatRect& cardBounds,
                        const Player& player,
                        GameMode mode,
                        bool isActiveTurn,
                        const sf::Font* font) const;

    sf::FloatRect m_bounds{{0.f, 0.f}, {0.f, 0.f}};
    sf::FloatRect m_statusCard{{0.f, 0.f}, {0.f, 0.f}};
    sf::FloatRect m_player2Card{{0.f, 0.f}, {0.f, 0.f}};
    sf::FloatRect m_player1Card{{0.f, 0.f}, {0.f, 0.f}};

    Button m_claimDrawButton;
    Button m_saveButton;
    Button m_restartButton;
    Button m_mainMenuButton;
    bool m_claimDrawVisible = false;
    bool m_computerThinking = false;
};

} // namespace chess::gui
