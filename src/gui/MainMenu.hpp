#pragma once

#include "gui/Button.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

namespace chess::gui
{

enum class MenuView
{
    Root,
    DifficultySelect
};

enum class MenuAction
{
    None,
    StartEasy,
    StartMedium,
    StartExpert,
    OpenLoadGame,
    OpenGameHistory,
    Exit
};

// Neutral-grayscale Main Menu (Play Game, Load Game, Game History, Exit + Difficulty Select)
class MainMenu
{
public:
    MainMenu();

    void resetToRoot();
    MenuView getCurrentView() const;

    void updateLayout(sf::Vector2u windowSize);

    void handleMouseMove(sf::Vector2f viewPos);
    void handleLeftPress(sf::Vector2f viewPos);
    MenuAction handleLeftRelease(sf::Vector2f viewPos);
    void handleEscape();

    void render(sf::RenderTarget& target, const sf::Font* font) const;

    const Button& getPlayButton() const;
    const Button& getLoadGameButton() const;
    const Button& getHistoryButton() const;
    const Button& getExitButton() const;
    const Button& getEasyButton() const;
    const Button& getMediumButton() const;
    const Button& getExpertButton() const;

private:
    MenuView m_view = MenuView::Root;
    sf::FloatRect m_cardBounds{{0.f, 0.f}, {0.f, 0.f}};

    Button m_playButton;
    Button m_loadGameButton;
    Button m_historyButton;
    Button m_exitButton;

    Button m_easyButton;
    Button m_mediumButton;
    Button m_expertButton;
};

} // namespace chess::gui
