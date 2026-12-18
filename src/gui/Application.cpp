#include "gui/Application.hpp"

#include <SFML/Config.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/System/Sleep.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/Window/ContextSettings.hpp>
#include <SFML/Window/VideoMode.hpp>
#include <SFML/Window/WindowEnums.hpp>

#include <algorithm>
#include <array>
#include <iostream>
#include <optional>
#include <utility>

namespace chess::gui
{

namespace
{

constexpr unsigned int INITIAL_WINDOW_WIDTH = 1024u;
constexpr unsigned int INITIAL_WINDOW_HEIGHT = 720u;
constexpr unsigned int MIN_WINDOW_WIDTH = 760u;
constexpr unsigned int MIN_WINDOW_HEIGHT = 580u;
constexpr unsigned int TARGET_FPS = 60u;

sf::ContextSettings createContextSettings()
{
    sf::ContextSettings settings;
    settings.antiAliasingLevel = 4u;
    return settings;
}

} // namespace

Application::Application(const std::filesystem::path& executablePath)
    : m_window(sf::VideoMode({INITIAL_WINDOW_WIDTH, INITIAL_WINDOW_HEIGHT}),
               "Chess",
               sf::Style::Default,
               sf::State::Windowed,
               createContextSettings())
{
    m_window.setMinimumSize(sf::Vector2u{MIN_WINDOW_WIDTH, MIN_WINDOW_HEIGHT});
    m_window.setFramerateLimit(TARGET_FPS);
    m_session.updateLayout(m_window.getSize());

    const std::filesystem::path assetsDir = resolveAssetsDirectory(executablePath);
    loadChessAssets(m_resources, assetsDir);
}

bool Application::loadChessAssets(resources::ResourceManager& resources,
                                  const std::filesystem::path& assetsRoot)
{
    bool allLoaded = true;

    if (!resources.loadFont("ui_bold", assetsRoot / "fonts" / "DejaVuSans-Bold.ttf"))
    {
        allLoaded = false;
    }

    static const std::array<std::pair<const char*, const char*>, 12> pieceAssets = {{
        {"w_pawn", "w_pawn.png"},
        {"w_knight", "w_knight.png"},
        {"w_bishop", "w_bishop.png"},
        {"w_rook", "w_rook.png"},
        {"w_queen", "w_queen.png"},
        {"w_king", "w_king.png"},
        {"b_pawn", "b_pawn.png"},
        {"b_knight", "b_knight.png"},
        {"b_bishop", "b_bishop.png"},
        {"b_rook", "b_rook.png"},
        {"b_queen", "b_queen.png"},
        {"b_king", "b_king.png"}
    }};

    for (const auto& [key, fileName] : pieceAssets)
    {
        if (!resources.loadTexture(key, assetsRoot / "pieces" / fileName))
        {
            allLoaded = false;
        }
    }

    return allLoaded;
}

std::filesystem::path Application::resolveAssetsDirectory(
    const std::filesystem::path& executablePath)
{
    std::vector<std::filesystem::path> candidates;
    if (!executablePath.empty())
    {
        const auto exeDir = std::filesystem::absolute(executablePath).parent_path();
        candidates.push_back(exeDir / "assets");
        candidates.push_back(exeDir.parent_path() / "assets");
        candidates.push_back(exeDir.parent_path().parent_path() / "assets");
    }

    const auto cwd = std::filesystem::current_path();
    candidates.push_back(cwd / "assets");
    candidates.push_back(cwd.parent_path() / "assets");

    for (const auto& candidate : candidates)
    {
        if (std::filesystem::exists(candidate) && std::filesystem::is_directory(candidate))
        {
            return candidate;
        }
    }

    return cwd / "assets";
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

        processEvents();
        update(deltaSeconds);
        if (!m_window.isOpen())
        {
            break;
        }

        // Avoid wasted GPU/CPU frames when minimized or zero-sized
        if (m_isMinimized)
        {
            sf::sleep(sf::milliseconds(50));
            continue;
        }

        m_session.render(m_window, m_resources);
        m_window.display();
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

void Application::update(float deltaSeconds)
{
    if (m_input.isCloseRequested())
    {
        m_window.close();
        return;
    }

    if (const auto resizedSize = m_input.consumeResize())
    {
        if (resizedSize->x == 0u || resizedSize->y == 0u)
        {
            m_isMinimized = true;
            return;
        }

        m_isMinimized = false;
        const sf::FloatRect visibleArea(
            {0.f, 0.f},
            {static_cast<float>(resizedSize->x), static_cast<float>(resizedSize->y)}
        );
        m_window.setView(sf::View(visibleArea));
        m_session.updateLayout(*resizedSize);
    }

    const sf::Vector2u currentSize = m_window.getSize();
    if (currentSize.x == 0u || currentSize.y == 0u)
    {
        m_isMinimized = true;
        return;
    }
    m_isMinimized = false;

    m_session.update(deltaSeconds);

    for (const auto& ev : m_input.getEvents())
    {
        const sf::Vector2f viewPos = m_window.mapPixelToCoords(ev.position);
        if (m_session.handleInputEvent(ev, viewPos))
        {
            m_window.close();
            return;
        }
    }
}

} // namespace chess::gui
