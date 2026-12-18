#pragma once

#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Event.hpp>

#include <optional>
#include <vector>

namespace chess::input
{

enum class InputEventType
{
    LeftPressed,
    LeftReleased,
    RightPressed,
    MouseMoved,
    EscapePressed,
    TextEntered,
    BackspacePressed,
    DeletePressed,
    TabPressed,
    EnterPressed,
    LeftArrowPressed,
    RightArrowPressed,
    UpArrowPressed,
    DownArrowPressed,
    HomePressed,
    EndPressed
};

struct InputEvent
{
    InputEventType type;
    sf::Vector2i position{0, 0};
    char textChar = '\0';
    bool shift = false;
};

// Translates raw SFML events into ordered per-frame window, mouse, and key events
class InputHandler
{
public:
    void beginFrame();
    void handleEvent(const sf::Event& event);

    bool isCloseRequested() const;
    std::optional<sf::Vector2u> consumeResize();
    const std::vector<InputEvent>& getEvents() const;
    sf::Vector2i getMousePosition() const;

private:
    bool m_closeRequested = false;
    std::optional<sf::Vector2u> m_pendingResize;
    sf::Vector2i m_mousePosition{0, 0};
    std::vector<InputEvent> m_events;
};

} // namespace chess::input
