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

    if (const auto* textEntered = event.getIf<sf::Event::TextEntered>())
    {
        // Filter control characters; Backspace, Delete, Tab, Enter, and Escape are handled via KeyPressed
        if (textEntered->unicode >= 32u && textEntered->unicode <= 126u)
        {
            InputEvent ev{InputEventType::TextEntered, m_mousePosition};
            ev.textChar = static_cast<char>(textEntered->unicode);
            m_events.push_back(ev);
        }
        return;
    }

    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
    {
        InputEvent ev{InputEventType::EscapePressed, m_mousePosition};
        ev.shift = keyPressed->shift;

        switch (keyPressed->code)
        {
        case sf::Keyboard::Key::Escape:
            ev.type = InputEventType::EscapePressed;
            m_events.push_back(ev);
            break;
        case sf::Keyboard::Key::Backspace:
            ev.type = InputEventType::BackspacePressed;
            m_events.push_back(ev);
            break;
        case sf::Keyboard::Key::Delete:
            ev.type = InputEventType::DeletePressed;
            m_events.push_back(ev);
            break;
        case sf::Keyboard::Key::Tab:
            ev.type = InputEventType::TabPressed;
            m_events.push_back(ev);
            break;
        case sf::Keyboard::Key::Enter:
            ev.type = InputEventType::EnterPressed;
            m_events.push_back(ev);
            break;
        case sf::Keyboard::Key::Left:
            ev.type = InputEventType::LeftArrowPressed;
            m_events.push_back(ev);
            break;
        case sf::Keyboard::Key::Right:
            ev.type = InputEventType::RightArrowPressed;
            m_events.push_back(ev);
            break;
        case sf::Keyboard::Key::Up:
            ev.type = InputEventType::UpArrowPressed;
            m_events.push_back(ev);
            break;
        case sf::Keyboard::Key::Down:
            ev.type = InputEventType::DownArrowPressed;
            m_events.push_back(ev);
            break;
        case sf::Keyboard::Key::Home:
            ev.type = InputEventType::HomePressed;
            m_events.push_back(ev);
            break;
        case sf::Keyboard::Key::End:
            ev.type = InputEventType::EndPressed;
            m_events.push_back(ev);
            break;
        default:
            if (keyPressed->scancode == sf::Keyboard::Scancode::Escape)
            {
                ev.type = InputEventType::EscapePressed;
                m_events.push_back(ev);
            }
            break;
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
