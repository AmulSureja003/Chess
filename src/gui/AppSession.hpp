#pragma once

#include "engine/ChessTypes.hpp"
#include "game/Game.hpp"
#include "gui/GameHistoryDetailsScreen.hpp"
#include "gui/GameHistoryScreen.hpp"
#include "gui/GameplayHud.hpp"
#include "gui/MainMenu.hpp"
#include "gui/ModalDialog.hpp"
#include "gui/Renderer.hpp"
#include "gui/SavedGamesScreen.hpp"
#include "input/BoardController.hpp"
#include "input/InputHandler.hpp"
#include "resources/ResourceManager.hpp"
#include "storage/FileStorage.hpp"
#include "storage/GameHistoryManager.hpp"
#include "storage/SaveGameManager.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include <string>

namespace chess::gui
{

enum class AppState
{
    MainMenu,
    DifficultySelection,
    SavedGames,
    GameHistory,
    GameHistoryDetails,
    Playing,
    Promotion,
    Confirmation,
    GameOver
};

// Coordinates top-level application states, modal dialogs, persistence, and gameplay subsystems
class AppSession
{
public:
    explicit AppSession(storage::FileStorage storage = {});

    void updateLayout(sf::Vector2u windowSize);
    void update(float deltaSeconds);
    bool handleInputEvent(const input::InputEvent& ev, sf::Vector2f viewPos);
    void render(sf::RenderTarget& target, const resources::ResourceManager& resources) const;

    // Handles native window close button requests cleanly
    bool requestWindowClose();

    // Explicit guarded transitions (preventing duplicate dialogs and invalid transitions)
    bool requestRestartConfirmation();
    bool requestMainMenuConfirmation();
    bool requestExitConfirmation();
    bool requestClaimDrawConfirmation();

    AppState getState() const;
    bool hasUnsavedProgress() const;
    const Game& getGame() const;
    const MainMenu& getMainMenu() const;
    const SavedGamesScreen& getSavedGamesScreen() const;
    const GameHistoryScreen& getHistoryScreen() const;
    const GameHistoryDetailsScreen& getHistoryDetailsScreen() const;
    const GameplayHud& getHud() const;
    const ModalDialog& getDialog() const;
    const Renderer& getRenderer() const;
    const input::BoardController& getBoardController() const;
    const storage::SaveGameManager& getSaveManager() const;
    const storage::GameHistoryManager& getHistoryManager() const;

private:
    bool handleMenuInput(const input::InputEvent& ev, sf::Vector2f viewPos);
    void handleSavedGamesInput(const input::InputEvent& ev, sf::Vector2f viewPos);
    void handleHistoryInput(const input::InputEvent& ev, sf::Vector2f viewPos);
    void handleHistoryDetailsInput(const input::InputEvent& ev, sf::Vector2f viewPos);
    void handlePlayingInput(const input::InputEvent& ev, sf::Vector2f viewPos);
    bool handleDialogInput(const input::InputEvent& ev, sf::Vector2f viewPos);

    void openSavedGamesScreen();
    void openHistoryScreen();
    void openNotification(const std::string& title,
                          const std::string& message,
                          AppState returnState);
    void startNewGame(Difficulty difficulty);
    void restartCurrentGame();
    void returnToMainMenu();
    void handleSaveAction();
    bool saveCurrentMatchWithErrorDialog(AppState returnState);
    void syncPostBoardAction();
    void recordCompletedGameIfNeeded();

    AppState m_state = AppState::MainMenu;
    AppState m_confirmationReturnState = AppState::MainMenu;
    sf::Vector2u m_windowSize{1024u, 720u};
    float m_transitionAlpha = 0.f;
    bool m_hasUnsavedProgress = false;
    std::string m_pendingTargetId;
    std::string m_lastRecordedGameId;

    Game m_game;
    storage::SaveGameManager m_saveManager;
    storage::GameHistoryManager m_historyManager;

    MainMenu m_mainMenu;
    SavedGamesScreen m_savedGamesScreen;
    GameHistoryScreen m_historyScreen;
    GameHistoryDetailsScreen m_historyDetailsScreen;
    GameplayHud m_hud;
    ModalDialog m_dialog;
    Renderer m_renderer;
    input::BoardController m_boardController;
};

} // namespace chess::gui
