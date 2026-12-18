#pragma once

#include "gui/AppSession.hpp"
#include "input/InputHandler.hpp"
#include "resources/ResourceManager.hpp"

#include <SFML/Graphics/RenderWindow.hpp>

#include <filesystem>

namespace chess::gui
{

// Owns the desktop window, assets, and main game loop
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

    sf::RenderWindow m_window;
    resources::ResourceManager m_resources;
    input::InputHandler m_input;
    AppSession m_session;
    bool m_isMinimized = false;
};

} // namespace chess::gui
