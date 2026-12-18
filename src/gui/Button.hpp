#pragma once

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include <string>

namespace chess::gui
{

enum class ButtonState
{
    Normal,
    Hovered,
    Pressed,
    Disabled
};

// Reusable grayscale UI button supporting normal, hover, pressed, and disabled states
class Button
{
public:
    Button() = default;
    Button(const sf::FloatRect& bounds, std::string label);

    void setBounds(const sf::FloatRect& bounds);
    const sf::FloatRect& getBounds() const;

    void setLabel(std::string label);
    const std::string& getLabel() const;

    void setEnabled(bool enabled);
    bool isEnabled() const;
    ButtonState getVisualState() const;

    void handleMouseMove(sf::Vector2f viewPos);
    void handleLeftPress(sf::Vector2f viewPos);
    bool handleLeftRelease(sf::Vector2f viewPos);
    void resetInteraction();

    void render(sf::RenderTarget& target, const sf::Font* font) const;

private:
    sf::FloatRect m_bounds{{0.f, 0.f}, {0.f, 0.f}};
    std::string m_label;
    bool m_enabled = true;
    bool m_hovered = false;
    bool m_pressed = false;
};

} // namespace chess::gui
