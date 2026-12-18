#include "input/InputHandler.hpp"

#include <SFML/Window/Mouse.hpp>

#include <cmath>

namespace chess::input
{

void InputHandler::beginFrame()
{
    m_mouse.leftJustPressed = false;
    m_mouse.leftJustReleased = false;
    m_pendingResize.reset();
}

void InputHandler::handleEvent(const sf::Event& event)
{
    if (event.is<sf::Event::Closed>())
    {
        m_closeRequested = true;
        return;
    }

    if (const auto* resized = event.getIf<sf::Event::Resized>())
    {
        m_pendingResize = resized->size;
        return;
    }

    if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (pressed->button == sf::Mouse::Button::Left)
        {
            m_mouse.position = pressed->position;
            m_mouse.pressOrigin = pressed->position;
            m_mouse.leftDown = true;
            m_mouse.leftJustPressed = true;
            m_mouse.isDragging = false;
        }
        return;
    }

    if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
    {
        m_mouse.position = moved->position;
        if (m_mouse.leftDown && !m_mouse.isDragging)
        {
            const float dx = static_cast<float>(m_mouse.position.x - m_mouse.pressOrigin.x);
            const float dy = static_cast<float>(m_mouse.position.y - m_mouse.pressOrigin.y);
            if (std::hypot(dx, dy) >= DRAG_THRESHOLD_PIXELS)
            {
                m_mouse.isDragging = true;
            }
        }
        return;
    }

    if (const auto* released = event.getIf<sf::Event::MouseButtonReleased>())
    {
        if (released->button == sf::Mouse::Button::Left)
        {
            m_mouse.position = released->position;
            m_mouse.leftDown = false;
            m_mouse.leftJustReleased = true;
            m_mouse.isDragging = false;
        }
    }
}

bool InputHandler::isCloseRequested() const
{
    return m_closeRequested;
}

std::optional<sf::Vector2u> InputHandler::consumeResize()
{
    const auto resize = m_pendingResize;
    m_pendingResize.reset();
    return resize;
}

const MouseState& InputHandler::getMouseState() const
{
    return m_mouse;
}

} // namespace chess::input
