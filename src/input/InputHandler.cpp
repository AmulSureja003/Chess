#include "input/InputHandler.hpp"

#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

namespace chess::input
{

void InputHandler::beginFrame()
{
    m_events.clear();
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
        m_mousePosition = pressed->position;
        if (pressed->button == sf::Mouse::Button::Left)
        {
            m_events.push_back(InputEvent{InputEventType::LeftPressed, pressed->position});
        }
        else if (pressed->button == sf::Mouse::Button::Right)
        {
            m_events.push_back(InputEvent{InputEventType::RightPressed, pressed->position});
        }
        return;
    }

    if (const auto* released = event.getIf<sf::Event::MouseButtonReleased>())
    {
        m_mousePosition = released->position;
        if (released->button == sf::Mouse::Button::Left)
        {
            m_events.push_back(InputEvent{InputEventType::LeftReleased, released->position});
        }
        return;
    }

    if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
    {
        m_mousePosition = moved->position;
        m_events.push_back(InputEvent{InputEventType::MouseMoved, moved->position});
        return;
    }

    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
    {
        if (keyPressed->scancode == sf::Keyboard::Scancode::Escape ||
            keyPressed->code == sf::Keyboard::Key::Escape)
        {
            m_events.push_back(InputEvent{InputEventType::EscapePressed, m_mousePosition});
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

const std::vector<InputEvent>& InputHandler::getEvents() const
{
    return m_events;
}

sf::Vector2i InputHandler::getMousePosition() const
{
    return m_mousePosition;
}

} // namespace chess::input
