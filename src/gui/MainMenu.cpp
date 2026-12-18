#include "gui/MainMenu.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>

#include <algorithm>
#include <cmath>

namespace chess::gui
{

namespace
{

const sf::Color MENU_CARD_FILL(48, 48, 48);
const sf::Color MENU_CARD_BORDER(96, 96, 96);
const sf::Color MENU_TITLE_COLOR(238, 238, 238);
const sf::Color MENU_SUBTITLE_COLOR(176, 176, 176);

} // namespace

MainMenu::MainMenu()
    : m_playButton({}, "Play Game")
    , m_loadGameButton({}, "Load Game")
    , m_historyButton({}, "Game History")
    , m_exitButton({}, "Exit")
    , m_singlePlayerButton({}, "Single Player")
    , m_multiplayerButton({}, "Multiplayer")
    , m_modeBackButton({}, "Back")
    , m_easyButton({}, "Easy")
    , m_mediumButton({}, "Medium")
    , m_expertButton({}, "Expert")
    , m_difficultyBackButton({}, "Back")
{
}

void MainMenu::resetToRoot()
{
    m_view = MenuView::Root;
    resetAllButtons();
}

void MainMenu::resetAllButtons()
{
    m_playButton.resetInteraction();
    m_loadGameButton.resetInteraction();
    m_historyButton.resetInteraction();
    m_exitButton.resetInteraction();
    m_singlePlayerButton.resetInteraction();
    m_multiplayerButton.resetInteraction();
    m_modeBackButton.resetInteraction();
    m_easyButton.resetInteraction();
    m_mediumButton.resetInteraction();
    m_expertButton.resetInteraction();
    m_difficultyBackButton.resetInteraction();
}

MenuView MainMenu::getCurrentView() const
{
    return m_view;
}

GameMode MainMenu::getSelectedMode() const
{
    return m_selectedMode;
}

void MainMenu::updateLayout(sf::Vector2u windowSize)
{
    if (windowSize.x == 0u || windowSize.y == 0u)
    {
        return;
    }

    const float w = static_cast<float>(windowSize.x);
    const float h = static_cast<float>(windowSize.y);

    const float cardW = std::clamp(w * 0.44f, 300.f, 440.f);
    const float cardH = std::clamp(h * 0.70f, 370.f, 520.f);
    const float cardX = std::floor((w - cardW) * 0.5f);
    const float cardY = std::floor((h - cardH) * 0.5f);
    m_cardBounds = sf::FloatRect({cardX, cardY}, {cardW, cardH});

    const float btnW = std::floor(cardW * 0.72f);
    const float btnH = std::clamp(cardH * 0.112f, 38.f, 50.f);
    const float btnX = std::floor(cardX + (cardW - btnW) * 0.5f);
    const float gap = std::floor(btnH * 0.28f);

    // Root buttons (Play Game, Load Game, Game History, Exit)
    const float rootStartY = std::floor(cardY + cardH * 0.34f);
    m_playButton.setBounds(sf::FloatRect({btnX, rootStartY}, {btnW, btnH}));
    m_loadGameButton.setBounds(
        sf::FloatRect({btnX, rootStartY + (btnH + gap)}, {btnW, btnH}));
    m_historyButton.setBounds(
        sf::FloatRect({btnX, rootStartY + 2.f * (btnH + gap)}, {btnW, btnH}));
    m_exitButton.setBounds(
        sf::FloatRect({btnX, rootStartY + 3.f * (btnH + gap)}, {btnW, btnH}));

    // Mode Select buttons (Single Player, Multiplayer, Back)
    const float modeStartY = std::floor(cardY + cardH * 0.38f);
    m_singlePlayerButton.setBounds(sf::FloatRect({btnX, modeStartY}, {btnW, btnH}));
    m_multiplayerButton.setBounds(
        sf::FloatRect({btnX, modeStartY + (btnH + gap)}, {btnW, btnH}));
    m_modeBackButton.setBounds(
        sf::FloatRect({btnX, modeStartY + 2.f * (btnH + gap)}, {btnW, btnH}));

    // Difficulty buttons (Easy, Medium, Expert, Back)
    const float diffStartY = std::floor(cardY + cardH * 0.34f);
    m_easyButton.setBounds(sf::FloatRect({btnX, diffStartY}, {btnW, btnH}));
    m_mediumButton.setBounds(
        sf::FloatRect({btnX, diffStartY + (btnH + gap)}, {btnW, btnH}));
    m_expertButton.setBounds(
        sf::FloatRect({btnX, diffStartY + 2.f * (btnH + gap)}, {btnW, btnH}));
    m_difficultyBackButton.setBounds(
        sf::FloatRect({btnX, diffStartY + 3.f * (btnH + gap)}, {btnW, btnH}));
}

void MainMenu::handleMouseMove(sf::Vector2f viewPos)
{
    if (m_view == MenuView::Root)
    {
        m_playButton.handleMouseMove(viewPos);
        m_loadGameButton.handleMouseMove(viewPos);
        m_historyButton.handleMouseMove(viewPos);
        m_exitButton.handleMouseMove(viewPos);
    }
    else if (m_view == MenuView::ModeSelect)
    {
        m_singlePlayerButton.handleMouseMove(viewPos);
        m_multiplayerButton.handleMouseMove(viewPos);
        m_modeBackButton.handleMouseMove(viewPos);
    }
    else
    {
        m_easyButton.handleMouseMove(viewPos);
        m_mediumButton.handleMouseMove(viewPos);
        m_expertButton.handleMouseMove(viewPos);
        m_difficultyBackButton.handleMouseMove(viewPos);
    }
}

void MainMenu::handleLeftPress(sf::Vector2f viewPos)
{
    if (m_view == MenuView::Root)
    {
        m_playButton.handleLeftPress(viewPos);
        m_loadGameButton.handleLeftPress(viewPos);
        m_historyButton.handleLeftPress(viewPos);
        m_exitButton.handleLeftPress(viewPos);
    }
    else if (m_view == MenuView::ModeSelect)
    {
        m_singlePlayerButton.handleLeftPress(viewPos);
        m_multiplayerButton.handleLeftPress(viewPos);
        m_modeBackButton.handleLeftPress(viewPos);
    }
    else
    {
        m_easyButton.handleLeftPress(viewPos);
        m_mediumButton.handleLeftPress(viewPos);
        m_expertButton.handleLeftPress(viewPos);
        m_difficultyBackButton.handleLeftPress(viewPos);
    }
}

MenuAction MainMenu::handleLeftRelease(sf::Vector2f viewPos)
{
    if (m_view == MenuView::Root)
    {
        if (m_playButton.handleLeftRelease(viewPos))
        {
            resetAllButtons();
            m_view = MenuView::ModeSelect;
            return MenuAction::None;
        }
        if (m_loadGameButton.handleLeftRelease(viewPos))
        {
            return MenuAction::OpenLoadGame;
        }
        if (m_historyButton.handleLeftRelease(viewPos))
        {
            return MenuAction::OpenGameHistory;
        }
        if (m_exitButton.handleLeftRelease(viewPos))
        {
            return MenuAction::Exit;
        }
        return MenuAction::None;
    }

    if (m_view == MenuView::ModeSelect)
    {
        if (m_singlePlayerButton.handleLeftRelease(viewPos))
        {
            m_selectedMode = GameMode::SinglePlayer;
            resetAllButtons();
            m_view = MenuView::DifficultySelect;
            return MenuAction::None;
        }
        if (m_multiplayerButton.handleLeftRelease(viewPos))
        {
            m_selectedMode = GameMode::Multiplayer;
            resetAllButtons();
            m_view = MenuView::DifficultySelect;
            return MenuAction::None;
        }
        if (m_modeBackButton.handleLeftRelease(viewPos))
        {
            resetAllButtons();
            m_view = MenuView::Root;
            return MenuAction::None;
        }
        return MenuAction::None;
    }

    if (m_easyButton.handleLeftRelease(viewPos))
    {
        return MenuAction::StartEasy;
    }
    if (m_mediumButton.handleLeftRelease(viewPos))
    {
        return MenuAction::StartMedium;
    }
    if (m_expertButton.handleLeftRelease(viewPos))
    {
        return MenuAction::StartExpert;
    }
    if (m_difficultyBackButton.handleLeftRelease(viewPos))
    {
        resetAllButtons();
        m_view = MenuView::ModeSelect;
        return MenuAction::None;
    }
    return MenuAction::None;
}

void MainMenu::handleEscape()
{
    if (m_view == MenuView::DifficultySelect)
    {
        resetAllButtons();
        m_view = MenuView::ModeSelect;
    }
    else if (m_view == MenuView::ModeSelect)
    {
        resetToRoot();
    }
}

void MainMenu::render(sf::RenderTarget& target, const sf::Font* font) const
{
    sf::RectangleShape card(m_cardBounds.size);
    card.setPosition(m_cardBounds.position);
    card.setFillColor(MENU_CARD_FILL);
    card.setOutlineColor(MENU_CARD_BORDER);
    card.setOutlineThickness(2.f);
    target.draw(card);

    if (font != nullptr)
    {
        const unsigned int titleSize =
            static_cast<unsigned int>(std::clamp(m_cardBounds.size.y * 0.095f, 26.f, 44.f));
        const unsigned int subSize =
            static_cast<unsigned int>(std::clamp(m_cardBounds.size.y * 0.036f, 12.f, 17.f));

        sf::Text title(*font, "CHESS", titleSize);
        title.setFillColor(MENU_TITLE_COLOR);
        title.setOrigin(title.getLocalBounds().getCenter());
        title.setPosition({m_cardBounds.getCenter().x,
                           m_cardBounds.position.y + m_cardBounds.size.y * 0.135f});
        target.draw(title);

        std::string subLabel = "Desktop Strategy Game";
        if (m_view == MenuView::ModeSelect)
        {
            subLabel = "Select Game Mode";
        }
        else if (m_view == MenuView::DifficultySelect)
        {
            subLabel = (m_selectedMode == GameMode::SinglePlayer)
                           ? "Single Player - Select Difficulty"
                           : "Multiplayer - Select Difficulty";
        }

        sf::Text subtitle(*font, subLabel, subSize);
        subtitle.setFillColor(MENU_SUBTITLE_COLOR);
        subtitle.setOrigin(subtitle.getLocalBounds().getCenter());
        subtitle.setPosition({m_cardBounds.getCenter().x,
                              m_cardBounds.position.y + m_cardBounds.size.y * 0.225f});
        target.draw(subtitle);
    }

    if (m_view == MenuView::Root)
    {
        m_playButton.render(target, font);
        m_loadGameButton.render(target, font);
        m_historyButton.render(target, font);
        m_exitButton.render(target, font);
    }
    else if (m_view == MenuView::ModeSelect)
    {
        m_singlePlayerButton.render(target, font);
        m_multiplayerButton.render(target, font);
        m_modeBackButton.render(target, font);
    }
    else
    {
        m_easyButton.render(target, font);
        m_mediumButton.render(target, font);
        m_expertButton.render(target, font);
        m_difficultyBackButton.render(target, font);
    }
}

const Button& MainMenu::getPlayButton() const { return m_playButton; }
const Button& MainMenu::getLoadGameButton() const { return m_loadGameButton; }
const Button& MainMenu::getHistoryButton() const { return m_historyButton; }
const Button& MainMenu::getExitButton() const { return m_exitButton; }
const Button& MainMenu::getSinglePlayerButton() const { return m_singlePlayerButton; }
const Button& MainMenu::getMultiplayerButton() const { return m_multiplayerButton; }
const Button& MainMenu::getModeBackButton() const { return m_modeBackButton; }
const Button& MainMenu::getEasyButton() const { return m_easyButton; }
const Button& MainMenu::getMediumButton() const { return m_mediumButton; }
const Button& MainMenu::getExpertButton() const { return m_expertButton; }
const Button& MainMenu::getDifficultyBackButton() const { return m_difficultyBackButton; }

} // namespace chess::gui
