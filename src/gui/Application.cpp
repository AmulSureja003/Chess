#include "gui/Application.hpp"

#include <SFML/Config.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/Window/VideoMode.hpp>
#include <SFML/Window/WindowEnums.hpp>

#include <algorithm>
#include <iostream>
#include <optional>

namespace chess::gui
{

namespace
{

constexpr unsigned int INITIAL_WINDOW_WIDTH = 1024u;
constexpr unsigned int INITIAL_WINDOW_HEIGHT = 720u;
constexpr unsigned int TARGET_FPS = 60u;

} // namespace

Application::Application()
    : m_window(sf::VideoMode({INITIAL_WINDOW_WIDTH, INITIAL_WINDOW_HEIGHT}),
               "Chess",
               sf::Style::Default,
               sf::State::Windowed)
{
    // Cap frame rate to avoid unnecessary CPU/GPU usage while keeping input responsive
    m_window.setFramerateLimit(TARGET_FPS);
    m_renderer.updateLayout(m_window.getSize());
}

int Application::run()
{
    std::cout << "C++ Standard: " << __cplusplus << '\n';
    std::cout << "SFML Version: " << SFML_VERSION_MAJOR << '.'
              << SFML_VERSION_MINOR << '.' << SFML_VERSION_PATCH << '\n';

    sf::Clock frameClock;

    while (m_window.isOpen())
    {
        const float deltaSeconds = frameClock.restart().asSeconds();

        // 1. Process SFML events
        processEvents();

        // 2. Update application state
        update(deltaSeconds);
        if (!m_window.isOpen())
        {
            break;
        }

        // 3. Clear window, 4. Render screen, 5. Display frame
        m_renderer.clear(m_window);
        m_renderer.render(m_window, m_resources, m_appState);
        m_renderer.display(m_window);
    }

    return 0;
}

void Application::processEvents()
{
    m_input.beginFrame();

    while (const std::optional event = m_window.pollEvent())
    {
        m_input.handleEvent(*event);
    }
}

void Application::update(float /*deltaSeconds*/)
{
    if (m_input.isCloseRequested())
    {
        m_window.close();
        return;
    }

    if (const auto resizedSize = m_input.consumeResize())
    {
        const unsigned int safeW = std::max(1u, resizedSize->x);
        const unsigned int safeH = std::max(1u, resizedSize->y);
        const sf::FloatRect visibleArea(
            {0.f, 0.f},
            {static_cast<float>(safeW), static_cast<float>(safeH)}
        );
        m_window.setView(sf::View(visibleArea));
        m_renderer.updateLayout({safeW, safeH});
    }
}

} // namespace chess::gui
