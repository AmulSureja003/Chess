#include "gui/Renderer.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RectangleShape.hpp>

#include <algorithm>

namespace chess::gui
{

namespace
{

const sf::Color BACKGROUND_COLOR(36, 36, 36);
const sf::Color PANEL_FILL_COLOR(50, 50, 50);
const sf::Color BOARD_FRAME_COLOR(58, 58, 58);
const sf::Color BORDER_COLOR(96, 96, 96);

} // namespace

void Renderer::updateLayout(sf::Vector2u windowSize)
{
    const float width = static_cast<float>(std::max(1u, windowSize.x));
    const float height = static_cast<float>(std::max(1u, windowSize.y));
    constexpr float padding = 24.f;

    // Maintain a square board container and responsive HUD panel across window sizes
    if (width >= height * 1.15f)
    {
        const float sidebarWidth = std::clamp(width * 0.28f, 220.f, 340.f);
        const float availableW = std::max(100.f, width - sidebarWidth - (3.f * padding));
        const float availableH = std::max(100.f, height - (2.f * padding));
        const float boardSide = std::min(availableW, availableH);

        const float totalW = boardSide + padding + sidebarWidth;
        const float startX = std::max(padding, (width - totalW) * 0.5f);
        const float boardY = std::max(padding, (height - boardSide) * 0.5f);

        m_boardArea = sf::FloatRect({startX, boardY}, {boardSide, boardSide});
        m_sidebarArea = sf::FloatRect(
            {startX + boardSide + padding, boardY},
            {sidebarWidth, boardSide}
        );
    }
    else
    {
        const float sidebarHeight = std::clamp(height * 0.24f, 120.f, 220.f);
        const float availableW = std::max(100.f, width - (2.f * padding));
        const float availableH = std::max(100.f, height - sidebarHeight - (3.f * padding));
        const float boardSide = std::min(availableW, availableH);

        const float boardX = std::max(padding, (width - boardSide) * 0.5f);
        const float startY = std::max(padding, (height - (boardSide + padding + sidebarHeight)) * 0.5f);

        m_boardArea = sf::FloatRect({boardX, startY}, {boardSide, boardSide});
        m_sidebarArea = sf::FloatRect(
            {boardX, startY + boardSide + padding},
            {boardSide, sidebarHeight}
        );
    }
}

void Renderer::clear(sf::RenderWindow& window) const
{
    window.clear(BACKGROUND_COLOR);
}

void Renderer::render(sf::RenderWindow& window,
                      const resources::ResourceManager& /*resources*/,
                      GameState /*state*/) const
{
    sf::RectangleShape boardContainer(m_boardArea.size);
    boardContainer.setPosition(m_boardArea.position);
    boardContainer.setFillColor(BOARD_FRAME_COLOR);
    boardContainer.setOutlineColor(BORDER_COLOR);
    boardContainer.setOutlineThickness(2.f);
    window.draw(boardContainer);

    sf::RectangleShape sidebarContainer(m_sidebarArea.size);
    sidebarContainer.setPosition(m_sidebarArea.position);
    sidebarContainer.setFillColor(PANEL_FILL_COLOR);
    sidebarContainer.setOutlineColor(BORDER_COLOR);
    sidebarContainer.setOutlineThickness(2.f);
    window.draw(sidebarContainer);
}

void Renderer::display(sf::RenderWindow& window) const
{
    window.display();
}

const sf::FloatRect& Renderer::getBoardArea() const
{
    return m_boardArea;
}

const sf::FloatRect& Renderer::getSidebarArea() const
{
    return m_sidebarArea;
}

} // namespace chess::gui
