#include "gui/Button.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace chess::gui
{

namespace
{

struct ButtonPalette
{
    sf::Color fill;
    sf::Color outline;
    sf::Color text;
};

ButtonPalette paletteForState(ButtonState state)
{
    switch (state)
    {
    case ButtonState::Hovered:
        return {sf::Color(86, 86, 86), sf::Color(186, 186, 186), sf::Color(250, 250, 250)};
    case ButtonState::Pressed:
        return {sf::Color(44, 44, 44), sf::Color(210, 210, 210), sf::Color(215, 215, 215)};
    case ButtonState::Disabled:
        return {sf::Color(42, 42, 42), sf::Color(70, 70, 70), sf::Color(115, 115, 115)};
    case ButtonState::Normal:
    default:
        return {sf::Color(64, 64, 64), sf::Color(130, 130, 130), sf::Color(235, 235, 235)};
    }
}

} // namespace

Button::Button(const sf::FloatRect& bounds, std::string label)
    : m_bounds(bounds)
    , m_label(std::move(label))
{
}

void Button::setBounds(const sf::FloatRect& bounds)
{
    m_bounds = bounds;
}

const sf::FloatRect& Button::getBounds() const
{
    return m_bounds;
}

void Button::setLabel(std::string label)
{
    m_label = std::move(label);
}

const std::string& Button::getLabel() const
{
    return m_label;
}

void Button::setEnabled(bool enabled)
{
    m_enabled = enabled;
    if (!m_enabled)
    {
        resetInteraction();
    }
}

bool Button::isEnabled() const
{
    return m_enabled;
}

ButtonState Button::getVisualState() const
{
    if (!m_enabled)
    {
        return ButtonState::Disabled;
    }
    if (m_pressed)
    {
        return ButtonState::Pressed;
    }
    if (m_hovered)
    {
        return ButtonState::Hovered;
    }
    return ButtonState::Normal;
}

void Button::handleMouseMove(sf::Vector2f viewPos)
{
    if (!m_enabled)
    {
        m_hovered = false;
        m_pressed = false;
        return;
    }
    m_hovered = m_bounds.contains(viewPos);
}

void Button::handleLeftPress(sf::Vector2f viewPos)
{
    if (!m_enabled)
    {
        return;
    }
    m_hovered = m_bounds.contains(viewPos);
    m_pressed = m_hovered;
}

bool Button::handleLeftRelease(sf::Vector2f viewPos)
{
    const bool clicked = m_enabled && m_pressed && m_bounds.contains(viewPos);
    m_pressed = false;
    m_hovered = m_enabled && m_bounds.contains(viewPos);
    return clicked;
}

void Button::resetInteraction()
{
    m_hovered = false;
    m_pressed = false;
}

void Button::render(sf::RenderTarget& target, const sf::Font* font) const
{
    const ButtonPalette pal = paletteForState(getVisualState());

    sf::RectangleShape rect(m_bounds.size);
    rect.setPosition(m_bounds.position);
    rect.setFillColor(pal.fill);
    rect.setOutlineColor(pal.outline);
    rect.setOutlineThickness(2.f);
    target.draw(rect);

    if (font == nullptr || m_label.empty())
    {
        return;
    }

    const unsigned int charSize =
        static_cast<unsigned int>(std::clamp(m_bounds.size.y * 0.40f, 13.f, 24.f));
    sf::Text text(*font, m_label, charSize);
    text.setFillColor(pal.text);
    text.setOrigin(text.getLocalBounds().getCenter());
    const float pressOffsetY = (getVisualState() == ButtonState::Pressed) ? 1.f : 0.f;
    text.setPosition({std::floor(m_bounds.getCenter().x),
                      std::floor(m_bounds.getCenter().y + pressOffsetY)});
    target.draw(text);
}

} // namespace chess::gui
