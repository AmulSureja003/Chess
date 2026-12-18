#pragma once

#include "ai/ChessAI.hpp"
#include "engine/ChessTypes.hpp"
#include "game/Game.hpp"
#include "game/GameController.hpp"
#include "gui/GameHistoryDetailsScreen.hpp"
#include "gui/GameHistoryScreen.hpp"
#include "gui/GameplayHud.hpp"
#include "gui/MainMenu.hpp"
#include "gui/ModalDialog.hpp"
#include "gui/PlayerNameDialog.hpp"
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
    ModeSelection,
    PlayerNameEntry,
    DifficultySelection,
    SavedGames,
    GameHistory,
    GameHistoryDetails,
    Playing,
    Promotion,
    Confirmation,
    GameOver
};

// Coordinates application states, async AI turns, modal dialogs, persistence, and gameplay UI
class AppSession
{
public:
    explicit AppSession(storage::FileStorage storage = {},
                        ai::AISearchConfig aiConfig = {});
    ~AppSession();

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
    bool isComputerThinking() const;
    const Game& getGame() const;
    const GameController& getGameController() const;
    const MainMenu& getMainMenu() const;
    const PlayerNameDialog& getPlayerNameDialog() const;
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
    void handlePlayerNameInput(const input::InputEvent& ev, sf::Vector2f viewPos);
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
    void startNewGame(GameMode mode,
                      std::optional<Difficulty> difficulty = std::nullopt,
                      const std::string& player1Name = "Player 1",
                      const std::string& player2Name = "Player 2");
    void restartCurrentGame();
    void returnToMainMenu();
    void handleSaveAction();
    bool saveCurrentMatchWithErrorDialog(AppState returnState);
    void syncPostBoardAction();
    void recordCompletedGameIfNeeded();
    AppState mapMenuViewToState() const;

    AppState m_state = AppState::MainMenu;
    AppState m_confirmationReturnState = AppState::MainMenu;
    sf::Vector2u m_windowSize{1024u, 720u};
    float m_transitionAlpha = 0.f;
    bool m_hasUnsavedProgress = false;
    std::string m_pendingTargetId;
    std::string m_lastRecordedGameId;

    GameController m_controller;
    storage::SaveGameManager m_saveManager;
    storage::GameHistoryManager m_historyManager;

    MainMenu m_mainMenu;
    PlayerNameDialog m_playerNameDialog;
    SavedGamesScreen m_savedGamesScreen;
    GameHistoryScreen m_historyScreen;
    GameHistoryDetailsScreen m_historyDetailsScreen;
    GameplayHud m_hud;
    ModalDialog m_dialog;
    Renderer m_renderer;
    input::BoardController m_boardController;
};

} // namespace chess::gui
