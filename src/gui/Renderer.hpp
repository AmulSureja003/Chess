#pragma once

#include "engine/ChessTypes.hpp"
#include "resources/ResourceManager.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Vector2.hpp>

namespace chess::gui
{

// Pure rendering layer responsible for neutral-grayscale layout and SFML frame output
class Renderer
{
public:
    void updateLayout(sf::Vector2u windowSize);

    void clear(sf::RenderWindow& window) const;
    void render(sf::RenderWindow& window,
                const resources::ResourceManager& resources,
                GameState state) const;
    void display(sf::RenderWindow& window) const;

    const sf::FloatRect& getBoardArea() const;
    const sf::FloatRect& getSidebarArea() const;

private:
    sf::FloatRect m_boardArea{{0.f, 0.f}, {0.f, 0.f}};
    sf::FloatRect m_sidebarArea{{0.f, 0.f}, {0.f, 0.f}};
};

} // namespace chess::gui
