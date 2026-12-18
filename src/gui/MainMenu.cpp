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
    , m_exitButton({}, "Exit")
    , m_easyButton({}, "Easy")
    , m_mediumButton({}, "Medium")
    , m_expertButton({}, "Expert")
{
}

void MainMenu::resetToRoot()
{
    m_view = MenuView::Root;
    m_playButton.resetInteraction();
    m_exitButton.resetInteraction();
    m_easyButton.resetInteraction();
    m_mediumButton.resetInteraction();
    m_expertButton.resetInteraction();
}

MenuView MainMenu::getCurrentView() const
{
    return m_view;
}

void MainMenu::updateLayout(sf::Vector2u windowSize)
{
    if (windowSize.x == 0u || windowSize.y == 0u)
    {
        return;
    }

    const float w = static_cast<float>(windowSize.x);
    const float h = static_cast<float>(windowSize.y);

    const float cardW = std::clamp(w * 0.42f, 280.f, 420.f);
    const float cardH = std::clamp(h * 0.56f, 300.f, 440.f);
    const float cardX = std::floor((w - cardW) * 0.5f);
    const float cardY = std::floor((h - cardH) * 0.5f);
    m_cardBounds = sf::FloatRect({cardX, cardY}, {cardW, cardH});

    const float btnW = std::floor(cardW * 0.72f);
    const float btnH = std::clamp(cardH * 0.145f, 42.f, 58.f);
    const float btnX = std::floor(cardX + (cardW - btnW) * 0.5f);
    const float gap = std::floor(btnH * 0.34f);

    // Root buttons (Play Game, Exit) centered below title area
    const float rootStartY = std::floor(cardY + cardH * 0.42f);
    m_playButton.setBounds(sf::FloatRect({btnX, rootStartY}, {btnW, btnH}));
    m_exitButton.setBounds(sf::FloatRect({btnX, rootStartY + btnH + gap}, {btnW, btnH}));

    // Difficulty buttons (Easy, Medium, Expert) evenly spaced below title area
    const float diffStartY = std::floor(cardY + cardH * 0.35f);
    m_easyButton.setBounds(sf::FloatRect({btnX, diffStartY}, {btnW, btnH}));
    m_mediumButton.setBounds(sf::FloatRect({btnX, diffStartY + btnH + gap}, {btnW, btnH}));
    m_expertButton.setBounds(sf::FloatRect({btnX, diffStartY + 2.f * (btnH + gap)}, {btnW, btnH}));
}

void MainMenu::handleMouseMove(sf::Vector2f viewPos)
{
    if (m_view == MenuView::Root)
    {
        m_playButton.handleMouseMove(viewPos);
        m_exitButton.handleMouseMove(viewPos);
    }
    else
    {
        m_easyButton.handleMouseMove(viewPos);
        m_mediumButton.handleMouseMove(viewPos);
        m_expertButton.handleMouseMove(viewPos);
    }
}

void MainMenu::handleLeftPress(sf::Vector2f viewPos)
{
    if (m_view == MenuView::Root)
    {
        m_playButton.handleLeftPress(viewPos);
        m_exitButton.handleLeftPress(viewPos);
    }
    else
    {
        m_easyButton.handleLeftPress(viewPos);
        m_mediumButton.handleLeftPress(viewPos);
        m_expertButton.handleLeftPress(viewPos);
    }
}

MenuAction MainMenu::handleLeftRelease(sf::Vector2f viewPos)
{
    if (m_view == MenuView::Root)
    {
        if (m_playButton.handleLeftRelease(viewPos))
        {
            m_exitButton.resetInteraction();
            m_view = MenuView::DifficultySelect;
            return MenuAction::None;
        }
        if (m_exitButton.handleLeftRelease(viewPos))
        {
            return MenuAction::Exit;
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
    return MenuAction::None;
}

void MainMenu::handleEscape()
{
    if (m_view == MenuView::DifficultySelect)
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
            static_cast<unsigned int>(std::clamp(m_cardBounds.size.y * 0.11f, 26.f, 44.f));
        const unsigned int subSize =
            static_cast<unsigned int>(std::clamp(m_cardBounds.size.y * 0.045f, 12.f, 18.f));

        sf::Text title(*font, "CHESS", titleSize);
        title.setFillColor(MENU_TITLE_COLOR);
        title.setOrigin(title.getLocalBounds().getCenter());
        title.setPosition({m_cardBounds.getCenter().x,
                           m_cardBounds.position.y + m_cardBounds.size.y * 0.16f});
        target.draw(title);

        const std::string subLabel =
            (m_view == MenuView::Root) ? "Player 1 vs Player 2" : "Select Difficulty";
        sf::Text subtitle(*font, subLabel, subSize);
        subtitle.setFillColor(MENU_SUBTITLE_COLOR);
        subtitle.setOrigin(subtitle.getLocalBounds().getCenter());
        subtitle.setPosition({m_cardBounds.getCenter().x,
                              m_cardBounds.position.y + m_cardBounds.size.y * 0.26f});
        target.draw(subtitle);
    }

    if (m_view == MenuView::Root)
    {
        m_playButton.render(target, font);
        m_exitButton.render(target, font);
    }
    else
    {
        m_easyButton.render(target, font);
        m_mediumButton.render(target, font);
        m_expertButton.render(target, font);
    }
}

const Button& MainMenu::getPlayButton() const
{
    return m_playButton;
}

const Button& MainMenu::getExitButton() const
{
    return m_exitButton;
}

const Button& MainMenu::getEasyButton() const
{
    return m_easyButton;
}

const Button& MainMenu::getMediumButton() const
{
    return m_mediumButton;
}

const Button& MainMenu::getExpertButton() const
{
    return m_expertButton;
}

} // namespace chess::gui
