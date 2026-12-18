#include "gui/Application.hpp"

#include <SFML/Config.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/System/Clock.hpp>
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
constexpr unsigned int TARGET_FPS = 60u;

} // namespace

Application::Application(const std::filesystem::path& executablePath)
    : m_window(sf::VideoMode({INITIAL_WINDOW_WIDTH, INITIAL_WINDOW_HEIGHT}),
               "Chess",
               sf::Style::Default,
               sf::State::Windowed)
    , m_game(Difficulty::Medium)
{
    m_window.setFramerateLimit(TARGET_FPS);
    const sf::Vector2u size = m_window.getSize();
    m_renderer.updateLayout(size);
    m_hud.updateLayout(m_renderer.getSidebarArea());
    m_hud.syncWithGame(m_game);
    m_mainMenu.updateLayout(size);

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

        m_renderer.clear(m_window);
        if (m_screen == ApplicationScreen::MainMenu)
        {
            m_mainMenu.render(m_window, m_resources.getFont("ui_bold"));
        }
        else
        {
            m_renderer.render(m_window, m_resources, m_game, m_boardController.getVisualState());
            m_hud.render(m_window, m_resources, m_game);
        }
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
        m_hud.updateLayout(m_renderer.getSidebarArea());
        m_mainMenu.updateLayout({safeW, safeH});
    }

    for (const auto& ev : m_input.getEvents())
    {
        const sf::Vector2f viewPos = m_window.mapPixelToCoords(ev.position);
        if (m_screen == ApplicationScreen::MainMenu)
        {
            handleMenuEvent(ev, viewPos);
            if (!m_window.isOpen())
            {
                return;
            }
        }
        else
        {
            handleGameplayEvent(ev, viewPos);
        }
    }
}

void Application::handleMenuEvent(const input::InputEvent& ev, sf::Vector2f viewPos)
{
    switch (ev.type)
    {
    case input::InputEventType::MouseMoved:
        m_mainMenu.handleMouseMove(viewPos);
        break;
    case input::InputEventType::LeftPressed:
        m_mainMenu.handleLeftPress(viewPos);
        break;
    case input::InputEventType::LeftReleased:
    {
        const MenuAction action = m_mainMenu.handleLeftRelease(viewPos);
        switch (action)
        {
        case MenuAction::StartEasy:
            m_game.startNewGame(Difficulty::Easy);
            m_boardController.clearSelection();
            m_hud.syncWithGame(m_game);
            m_screen = ApplicationScreen::Playing;
            break;
        case MenuAction::StartMedium:
            m_game.startNewGame(Difficulty::Medium);
            m_boardController.clearSelection();
            m_hud.syncWithGame(m_game);
            m_screen = ApplicationScreen::Playing;
            break;
        case MenuAction::StartExpert:
            m_game.startNewGame(Difficulty::Expert);
            m_boardController.clearSelection();
            m_hud.syncWithGame(m_game);
            m_screen = ApplicationScreen::Playing;
            break;
        case MenuAction::Exit:
            m_window.close();
            break;
        case MenuAction::None:
            break;
        }
        break;
    }
    case input::InputEventType::EscapePressed:
        m_mainMenu.handleEscape();
        break;
    case input::InputEventType::RightPressed:
        break;
    }
}

void Application::handleGameplayEvent(const input::InputEvent& ev, sf::Vector2f viewPos)
{
    switch (ev.type)
    {
    case input::InputEventType::LeftPressed:
        if (m_renderer.getSidebarArea().contains(viewPos))
        {
            m_hud.handleLeftPress(viewPos);
        }
        else
        {
            m_boardController.handleLeftPress(viewPos, m_game, m_renderer);
        }
        break;
    case input::InputEventType::MouseMoved:
        m_hud.handleMouseMove(viewPos);
        m_boardController.handleMouseMove(viewPos, m_game);
        break;
    case input::InputEventType::LeftReleased:
    {
        const HudAction action = m_hud.handleLeftRelease(viewPos);
        if (action == HudAction::ClaimDraw)
        {
            if (m_game.canClaimThreefoldRepetition())
            {
                m_game.claimThreefoldRepetition();
            }
            else if (m_game.canClaimFiftyMoveRule())
            {
                m_game.claimFiftyMoveRule();
            }
            m_boardController.clearSelection();
        }
        else if (action == HudAction::RestartGame)
        {
            m_game.reset();
            m_boardController.clearSelection();
        }
        else if (action == HudAction::MainMenu)
        {
            m_boardController.clearSelection();
            m_mainMenu.resetToRoot();
            m_screen = ApplicationScreen::MainMenu;
            return;
        }
        else
        {
            m_boardController.handleLeftRelease(viewPos, m_game, m_renderer);
        }
        break;
    }
    case input::InputEventType::RightPressed:
        m_boardController.handleRightClick();
        break;
    case input::InputEventType::EscapePressed:
        m_boardController.handleEscape();
        break;
    }

    m_hud.syncWithGame(m_game);
}

} // namespace chess::gui
