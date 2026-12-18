#pragma once

#include "engine/ChessTypes.hpp"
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
    ModeSelect,
    DifficultySelect
};

enum class MenuAction
{
    None,
    StartMultiplayer,
    StartEasy,
    StartMedium,
    StartExpert,
    OpenLoadGame,
    OpenGameHistory,
    Exit
};

// Neutral-grayscale Main Menu (Play Game -> Single Player -> Difficulty | Multiplayer -> Start)
class MainMenu
{
public:
    MainMenu();

    void resetToRoot();
    MenuView getCurrentView() const;
    GameMode getSelectedMode() const;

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

    const Button& getSinglePlayerButton() const;
    const Button& getMultiplayerButton() const;
    const Button& getModeBackButton() const;

    const Button& getEasyButton() const;
    const Button& getMediumButton() const;
    const Button& getExpertButton() const;
    const Button& getDifficultyBackButton() const;

private:
    void resetAllButtons();

    MenuView m_view = MenuView::Root;
    GameMode m_selectedMode = GameMode::Multiplayer;
    sf::FloatRect m_cardBounds{{0.f, 0.f}, {0.f, 0.f}};

    Button m_playButton;
    Button m_loadGameButton;
    Button m_historyButton;
    Button m_exitButton;

    Button m_singlePlayerButton;
    Button m_multiplayerButton;
    Button m_modeBackButton;

    Button m_easyButton;
    Button m_mediumButton;
    Button m_expertButton;
    Button m_difficultyBackButton;
};

} // namespace chess::gui
