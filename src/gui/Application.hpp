#pragma once

#include "engine/ChessTypes.hpp"
#include "game/Game.hpp"
#include "gui/GameplayHud.hpp"
#include "gui/MainMenu.hpp"
#include "gui/Renderer.hpp"
#include "input/BoardController.hpp"
#include "input/InputHandler.hpp"
#include "resources/ResourceManager.hpp"

#include <SFML/Graphics/RenderWindow.hpp>

#include <filesystem>

namespace chess::gui
{

enum class ApplicationScreen
{
    MainMenu,
    Playing
};

// Owns the desktop window, engine instance, resources, menus, and main game loop
class Application
{
public:
    explicit Application(const std::filesystem::path& executablePath = {});

    static bool loadChessAssets(resources::ResourceManager& resources,
                                const std::filesystem::path& assetsRoot);
    static std::filesystem::path resolveAssetsDirectory(
        const std::filesystem::path& executablePath = {});

    int run();

private:
    void processEvents();
    void update(float deltaSeconds);
    void handleMenuEvent(const input::InputEvent& ev, sf::Vector2f viewPos);
    void handleGameplayEvent(const input::InputEvent& ev, sf::Vector2f viewPos);

    sf::RenderWindow m_window;
    resources::ResourceManager m_resources;
    input::InputHandler m_input;
    input::BoardController m_boardController;
    MainMenu m_mainMenu;
    GameplayHud m_hud;
    Renderer m_renderer;
    Game m_game;
    ApplicationScreen m_screen = ApplicationScreen::MainMenu;
};

} // namespace chess::gui
