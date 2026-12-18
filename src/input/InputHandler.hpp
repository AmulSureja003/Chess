#pragma once

#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Event.hpp>

#include <optional>

namespace chess::input
{

struct MouseState
{
    sf::Vector2i position{0, 0};
    sf::Vector2i pressOrigin{0, 0};
    bool leftDown = false;
    bool leftJustPressed = false;
    bool leftJustReleased = false;
    bool isDragging = false;
};

// Translates raw SFML window and mouse events into per-frame input state
class InputHandler
{
public:
    void beginFrame();
    void handleEvent(const sf::Event& event);

    bool isCloseRequested() const;
    std::optional<sf::Vector2u> consumeResize();
    const MouseState& getMouseState() const;

private:
    static constexpr float DRAG_THRESHOLD_PIXELS = 6.0f;

    bool m_closeRequested = false;
    std::optional<sf::Vector2u> m_pendingResize;
    MouseState m_mouse;
};

} // namespace chess::input
