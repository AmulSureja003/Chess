#pragma once

#include "engine/ChessTypes.hpp"
#include "game/Game.hpp"
#include "gui/GameplayHud.hpp"
#include "gui/MainMenu.hpp"
#include "gui/ModalDialog.hpp"
#include "gui/Renderer.hpp"
#include "input/BoardController.hpp"
#include "input/InputHandler.hpp"
#include "resources/ResourceManager.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

namespace chess::gui
{

enum class AppState
{
    MainMenu,
    DifficultySelection,
    Playing,
    Promotion,
    Confirmation,
    GameOver
};

// Coordinates the 6 top-level application states, modal dialogs, and gameplay subsystems
class AppSession
{
public:
    AppSession();

    void updateLayout(sf::Vector2u windowSize);
    void update(float deltaSeconds);
    bool handleInputEvent(const input::InputEvent& ev, sf::Vector2f viewPos);
    void render(sf::RenderTarget& target, const resources::ResourceManager& resources) const;

    // Explicit guarded transitions (preventing duplicate dialogs and invalid transitions)
    bool requestRestartConfirmation();
    bool requestMainMenuConfirmation();
    bool requestExitConfirmation();
    bool requestClaimDrawConfirmation();

    AppState getState() const;
    const Game& getGame() const;
    const MainMenu& getMainMenu() const;
    const GameplayHud& getHud() const;
    const ModalDialog& getDialog() const;
    const Renderer& getRenderer() const;
    const input::BoardController& getBoardController() const;

private:
    bool handleMenuInput(const input::InputEvent& ev, sf::Vector2f viewPos);
    void handlePlayingInput(const input::InputEvent& ev, sf::Vector2f viewPos);
    bool handleDialogInput(const input::InputEvent& ev, sf::Vector2f viewPos);

    void startNewGame(Difficulty difficulty);
    void restartCurrentGame();
    void returnToMainMenu();
    void syncPostBoardAction();

    AppState m_state = AppState::MainMenu;
    AppState m_confirmationReturnState = AppState::MainMenu;
    sf::Vector2u m_windowSize{1024u, 720u};
    float m_transitionAlpha = 0.f;

    Game m_game;
    MainMenu m_mainMenu;
    GameplayHud m_hud;
    ModalDialog m_dialog;
    Renderer m_renderer;
    input::BoardController m_boardController;
};

} // namespace chess::gui
