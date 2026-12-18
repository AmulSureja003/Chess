#pragma once

#include "engine/ChessTypes.hpp"
#include "gui/Renderer.hpp"
#include "input/InputHandler.hpp"
#include "resources/ResourceManager.hpp"

#include <SFML/Graphics/RenderWindow.hpp>

namespace chess::gui
{

// Owns the desktop window and executes the standard event-update-render loop
class Application
{
public:
    Application();

    int run();

private:
    void processEvents();
    void update(float deltaSeconds);

    sf::RenderWindow m_window;
    resources::ResourceManager m_resources;
    input::InputHandler m_input;
    Renderer m_renderer;
    GameState m_appState = GameState::MainMenu;
};

} // namespace chess::gui
