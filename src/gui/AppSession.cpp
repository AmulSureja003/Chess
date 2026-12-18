#include "gui/AppSession.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RectangleShape.hpp>

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

namespace chess::gui
{

AppSession::AppSession(storage::FileStorage storage, ai::AISearchConfig aiConfig)
    : m_controller(aiConfig)
    , m_saveManager(storage)
    , m_historyManager(std::move(storage))
{
    updateLayout({1024u, 720u});
    m_hud.syncWithGame(m_controller.getGame());
}

AppSession::~AppSession()
{
    m_controller.stopThinking();
}

void AppSession::updateLayout(sf::Vector2u windowSize)
{
    if (windowSize.x == 0u || windowSize.y == 0u)
    {
        return;
    }

    m_windowSize = windowSize;
    m_renderer.updateLayout(windowSize);
    m_hud.updateLayout(m_renderer.getSidebarArea());
    m_mainMenu.updateLayout(windowSize);
    m_playerNameDialog.updateLayout(windowSize);
    m_savedGamesScreen.updateLayout(windowSize);
    m_historyScreen.updateLayout(windowSize);
    m_historyDetailsScreen.updateLayout(windowSize);
    m_dialog.updateLayout(windowSize);
}

void AppSession::update(float deltaSeconds)
{
    if (m_transitionAlpha > 0.f)
    {
        m_transitionAlpha = std::max(0.f, m_transitionAlpha - (deltaSeconds * 4.5f));
    }

    // Apply finished background computer moves only while actively in Playing state
    if (m_state == AppState::Playing && m_controller.update())
    {
        m_hasUnsavedProgress = true;
        syncPostBoardAction();
    }
    else if (m_state == AppState::Playing)
    {
        m_hud.setComputerThinking(m_controller.isComputerThinking());
    }
}

bool AppSession::handleInputEvent(const input::InputEvent& ev, sf::Vector2f viewPos)
{
    switch (m_state)
    {
    case AppState::MainMenu:
    case AppState::ModeSelection:
    case AppState::DifficultySelection:
        return handleMenuInput(ev, viewPos);
    case AppState::PlayerNameEntry:
        handlePlayerNameInput(ev, viewPos);
        return false;
    case AppState::SavedGames:
        handleSavedGamesInput(ev, viewPos);
        return false;
    case AppState::GameHistory:
        handleHistoryInput(ev, viewPos);
        return false;
    case AppState::GameHistoryDetails:
        handleHistoryDetailsInput(ev, viewPos);
        return false;
    case AppState::Playing:
        handlePlayingInput(ev, viewPos);
        return false;
    case AppState::Promotion:
    case AppState::Confirmation:
    case AppState::GameOver:
        return handleDialogInput(ev, viewPos);
    }
    return false;
}

void AppSession::render(sf::RenderTarget& target,
                        const resources::ResourceManager& resources) const
{
    m_renderer.clear(target);
    const sf::Font* font = resources.getFont("ui_bold");
    const Game& game = m_controller.getGame();

    const AppState sceneState =
        (m_state == AppState::Confirmation) ? m_confirmationReturnState : m_state;

    switch (sceneState)
    {
    case AppState::MainMenu:
    case AppState::ModeSelection:
    case AppState::DifficultySelection:
        m_mainMenu.render(target, font);
        break;
    case AppState::PlayerNameEntry:
        m_playerNameDialog.render(target, font);
        break;
    case AppState::SavedGames:
        m_savedGamesScreen.render(target, font);
        break;
    case AppState::GameHistory:
        m_historyScreen.render(target, font);
        break;
    case AppState::GameHistoryDetails:
        m_historyDetailsScreen.render(target, font);
        break;
    case AppState::Playing:
    case AppState::Promotion:
    case AppState::GameOver:
    case AppState::Confirmation:
        m_renderer.render(target, resources, game, m_boardController.getVisualState());
        m_hud.render(target, resources, game);
        break;
    }

    if (m_dialog.isOpen())
    {
        m_dialog.render(target, resources);
    }

    if (m_transitionAlpha > 0.005f)
    {
        const auto alpha =
            static_cast<std::uint8_t>(std::clamp(m_transitionAlpha * 255.f, 0.f, 255.f));
        sf::RectangleShape fadeOverlay(
            {static_cast<float>(m_windowSize.x), static_cast<float>(m_windowSize.y)});
        fadeOverlay.setPosition({0.f, 0.f});
        fadeOverlay.setFillColor(sf::Color(34, 34, 34, alpha));
        target.draw(fadeOverlay);
    }
}

bool AppSession::requestWindowClose()
{
    const Game& game = m_controller.getGame();
    if ((m_state == AppState::Playing || m_state == AppState::Promotion) &&
        !game.isGameOver() && m_hasUnsavedProgress)
    {
        if (!m_dialog.isOpen() && m_dialog.openUnfinishedExitConfirmation(game.canSaveGame()))
        {
            m_confirmationReturnState = m_state;
            m_boardController.setModalDialogOpen(true);
            m_state = AppState::Confirmation;
        }
        return false;
    }

    m_controller.stopThinking();
    return true;
}

bool AppSession::requestRestartConfirmation()
{
    if (m_state != AppState::Playing || m_dialog.isOpen())
    {
        return false;
    }
    if (!m_dialog.openRestartConfirmation())
    {
        return false;
    }
    m_confirmationReturnState = AppState::Playing;
    m_boardController.setModalDialogOpen(true);
    m_state = AppState::Confirmation;
    return true;
}

bool AppSession::requestMainMenuConfirmation()
{
    if (m_state != AppState::Playing || m_dialog.isOpen())
    {
        return false;
    }

    const Game& game = m_controller.getGame();
    const bool opened = (!game.isGameOver() && m_hasUnsavedProgress)
                            ? m_dialog.openUnfinishedMainMenuConfirmation(game.canSaveGame())
                            : m_dialog.openMainMenuConfirmation();
    if (!opened)
    {
        return false;
    }
    m_confirmationReturnState = AppState::Playing;
    m_boardController.setModalDialogOpen(true);
    m_state = AppState::Confirmation;
    return true;
}

bool AppSession::requestExitConfirmation()
{
    if ((m_state != AppState::MainMenu &&
         m_state != AppState::ModeSelection &&
         m_state != AppState::DifficultySelection) ||
        m_dialog.isOpen())
    {
        return false;
    }
    if (!m_dialog.openExitConfirmation())
    {
        return false;
    }
    m_confirmationReturnState = m_state;
    m_state = AppState::Confirmation;
    return true;
}

bool AppSession::requestClaimDrawConfirmation()
{
    if (m_state != AppState::Playing || m_dialog.isOpen() ||
        m_controller.isComputerThinking())
    {
        return false;
    }

    const Game& game = m_controller.getGame();
    const bool canThreefold = game.canClaimThreefoldRepetition();
    const bool canFiftyMove = game.canClaimFiftyMoveRule();
    if (!canThreefold && !canFiftyMove)
    {
        return false;
    }

    std::string reason = "Claim a draw by ";
    if (canThreefold && canFiftyMove)
    {
        reason += "Threefold Repetition or Fifty-Move Rule?";
    }
    else if (canThreefold)
    {
        reason += "Threefold Repetition?";
    }
    else
    {
        reason += "Fifty-Move Rule?";
    }

    if (!m_dialog.openClaimDrawConfirmation(reason))
    {
        return false;
    }

    m_confirmationReturnState = AppState::Playing;
    m_boardController.setModalDialogOpen(true);
    m_state = AppState::Confirmation;
    return true;
}

AppState AppSession::getState() const
{
    return m_state;
}

bool AppSession::hasUnsavedProgress() const
{
    return m_hasUnsavedProgress;
}

bool AppSession::isComputerThinking() const
{
    return m_controller.isComputerThinking();
}

const Game& AppSession::getGame() const
{
    return m_controller.getGame();
}

const GameController& AppSession::getGameController() const
{
    return m_controller;
}

const MainMenu& AppSession::getMainMenu() const
{
    return m_mainMenu;
}

const PlayerNameDialog& AppSession::getPlayerNameDialog() const
{
    return m_playerNameDialog;
}

const SavedGamesScreen& AppSession::getSavedGamesScreen() const
{
    return m_savedGamesScreen;
}

const GameHistoryScreen& AppSession::getHistoryScreen() const
{
    return m_historyScreen;
}

const GameHistoryDetailsScreen& AppSession::getHistoryDetailsScreen() const
{
    return m_historyDetailsScreen;
}

const GameplayHud& AppSession::getHud() const
{
    return m_hud;
}

const ModalDialog& AppSession::getDialog() const
{
    return m_dialog;
}

const Renderer& AppSession::getRenderer() const
{
    return m_renderer;
}

const input::BoardController& AppSession::getBoardController() const
{
    return m_boardController;
}

const storage::SaveGameManager& AppSession::getSaveManager() const
{
    return m_saveManager;
}

const storage::GameHistoryManager& AppSession::getHistoryManager() const
{
    return m_historyManager;
}

AppState AppSession::mapMenuViewToState() const
{
    switch (m_mainMenu.getCurrentView())
    {
    case MenuView::Root:
        return AppState::MainMenu;
    case MenuView::ModeSelect:
        return AppState::ModeSelection;
    case MenuView::DifficultySelect:
        return AppState::DifficultySelection;
    }
    return AppState::MainMenu;
}

bool AppSession::handleMenuInput(const input::InputEvent& ev, sf::Vector2f viewPos)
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
        const AppState previousState = m_state;
        const MenuAction action = m_mainMenu.handleLeftRelease(viewPos);
        m_state = mapMenuViewToState();
        if (m_state != previousState && action == MenuAction::None)
        {
            m_transitionAlpha = 0.45f;
        }

        switch (action)
        {
        case MenuAction::StartMultiplayer:
            m_playerNameDialog.reset();
            m_playerNameDialog.updateLayout(m_windowSize);
            m_transitionAlpha = 0.45f;
            m_state = AppState::PlayerNameEntry;
            break;
        case MenuAction::StartEasy:
            startNewGame(GameMode::SinglePlayer, Difficulty::Easy);
            break;
        case MenuAction::StartMedium:
            startNewGame(GameMode::SinglePlayer, Difficulty::Medium);
            break;
        case MenuAction::StartExpert:
            startNewGame(GameMode::SinglePlayer, Difficulty::Expert);
            break;
        case MenuAction::OpenLoadGame:
            openSavedGamesScreen();
            break;
        case MenuAction::OpenGameHistory:
            openHistoryScreen();
            break;
        case MenuAction::Exit:
            requestExitConfirmation();
            break;
        case MenuAction::None:
            break;
        }
        break;
    }
    case input::InputEventType::EscapePressed:
    {
        const AppState previousState = m_state;
        m_mainMenu.handleEscape();
        m_state = mapMenuViewToState();
        if (m_state != previousState)
        {
            m_transitionAlpha = 0.45f;
        }
        break;
    }
    case input::InputEventType::RightPressed:
    default:
        break;
    }
    return false;
}

void AppSession::handlePlayerNameInput(const input::InputEvent& ev, sf::Vector2f viewPos)
{
    const PlayerNameAction action = m_playerNameDialog.handleInputEvent(ev, viewPos);
    if (action == PlayerNameAction::StartGame)
    {
        startNewGame(GameMode::Multiplayer,
                     std::nullopt,
                     m_playerNameDialog.getPlayer1Name(),
                     m_playerNameDialog.getPlayer2Name());
    }
    else if (action == PlayerNameAction::Back)
    {
        m_transitionAlpha = 0.45f;
        m_state = AppState::ModeSelection;
    }
}

void AppSession::handleSavedGamesInput(const input::InputEvent& ev, sf::Vector2f viewPos)
{
    switch (ev.type)
    {
    case input::InputEventType::MouseMoved:
        m_savedGamesScreen.handleMouseMove(viewPos);
        break;
    case input::InputEventType::LeftPressed:
        m_savedGamesScreen.handleLeftPress(viewPos);
        break;
    case input::InputEventType::LeftReleased:
    {
        const SavedGamesAction action = m_savedGamesScreen.handleLeftRelease(viewPos);
        switch (action)
        {
        case SavedGamesAction::ContinueSelected:
        {
            const auto* selected = m_savedGamesScreen.getSelectedSave();
            if (selected == nullptr)
            {
                break;
            }
            storage::SavedGameData loaded;
            std::string error;
            if (!m_saveManager.loadGame(selected->gameId, loaded, error) ||
                !m_controller.restoreFromSnapshot(loaded.snapshot))
            {
                openSavedGamesScreen();
                openNotification(
                    "LOAD FAILED",
                    error.empty() ? "Saved game file could not be restored." : error,
                    AppState::SavedGames);
                break;
            }

            m_boardController.clearSelection();
            m_boardController.updateCheckIndicator(m_controller.getGame());
            m_boardController.setModalDialogOpen(false);
            m_hud.syncWithGame(m_controller.getGame());
            m_hasUnsavedProgress = false;
            m_lastRecordedGameId.clear();
            m_transitionAlpha = 0.45f;
            m_state = AppState::Playing;
            break;
        }
        case SavedGamesAction::DeleteSelected:
        {
            const auto* selected = m_savedGamesScreen.getSelectedSave();
            if (selected != nullptr &&
                m_dialog.openDeleteSaveConfirmation(selected->savedAt))
            {
                m_pendingTargetId = selected->gameId;
                m_confirmationReturnState = AppState::SavedGames;
                m_state = AppState::Confirmation;
            }
            break;
        }
        case SavedGamesAction::MainMenu:
            returnToMainMenu();
            break;
        case SavedGamesAction::None:
            break;
        }
        break;
    }
    case input::InputEventType::EscapePressed:
        if (m_savedGamesScreen.handleEscape())
        {
            returnToMainMenu();
        }
        break;
    case input::InputEventType::RightPressed:
    default:
        break;
    }
}

void AppSession::handleHistoryInput(const input::InputEvent& ev, sf::Vector2f viewPos)
{
    switch (ev.type)
    {
    case input::InputEventType::MouseMoved:
        m_historyScreen.handleMouseMove(viewPos);
        break;
    case input::InputEventType::LeftPressed:
        m_historyScreen.handleLeftPress(viewPos);
        break;
    case input::InputEventType::LeftReleased:
    {
        const HistoryScreenAction action = m_historyScreen.handleLeftRelease(viewPos);
        switch (action)
        {
        case HistoryScreenAction::ViewDetails:
        {
            const auto* selected = m_historyScreen.getSelectedRecord();
            if (selected != nullptr)
            {
                m_historyDetailsScreen.setRecord(*selected);
                m_historyDetailsScreen.updateLayout(m_windowSize);
                m_transitionAlpha = 0.35f;
                m_state = AppState::GameHistoryDetails;
            }
            break;
        }
        case HistoryScreenAction::DeleteSelected:
        {
            const auto* selected = m_historyScreen.getSelectedRecord();
            if (selected != nullptr &&
                m_dialog.openDeleteHistoryConfirmation(selected->completedAt))
            {
                m_pendingTargetId = selected->gameId;
                m_confirmationReturnState = AppState::GameHistory;
                m_state = AppState::Confirmation;
            }
            break;
        }
        case HistoryScreenAction::ClearAll:
            if (m_dialog.openClearHistoryConfirmation())
            {
                m_confirmationReturnState = AppState::GameHistory;
                m_state = AppState::Confirmation;
            }
            break;
        case HistoryScreenAction::MainMenu:
            returnToMainMenu();
            break;
        case HistoryScreenAction::None:
            break;
        }
        break;
    }
    case input::InputEventType::EscapePressed:
        if (m_historyScreen.handleEscape())
        {
            returnToMainMenu();
        }
        break;
    case input::InputEventType::RightPressed:
    default:
        break;
    }
}

void AppSession::handleHistoryDetailsInput(const input::InputEvent& ev, sf::Vector2f viewPos)
{
    switch (ev.type)
    {
    case input::InputEventType::MouseMoved:
        m_historyDetailsScreen.handleMouseMove(viewPos);
        break;
    case input::InputEventType::LeftPressed:
        m_historyDetailsScreen.handleLeftPress(viewPos);
        break;
    case input::InputEventType::LeftReleased:
    {
        const HistoryDetailsAction action = m_historyDetailsScreen.handleLeftRelease(viewPos);
        switch (action)
        {
        case HistoryDetailsAction::DeleteRecord:
            if (m_dialog.openDeleteHistoryConfirmation(
                    m_historyDetailsScreen.getRecord().completedAt))
            {
                m_pendingTargetId = m_historyDetailsScreen.getRecord().gameId;
                m_confirmationReturnState = AppState::GameHistoryDetails;
                m_state = AppState::Confirmation;
            }
            break;
        case HistoryDetailsAction::BackToHistory:
            openHistoryScreen();
            break;
        case HistoryDetailsAction::MainMenu:
            returnToMainMenu();
            break;
        case HistoryDetailsAction::None:
            break;
        }
        break;
    }
    case input::InputEventType::EscapePressed:
        if (m_historyDetailsScreen.handleEscape())
        {
            openHistoryScreen();
        }
        break;
    case input::InputEventType::RightPressed:
    default:
        break;
    }
}

void AppSession::handlePlayingInput(const input::InputEvent& ev, sf::Vector2f viewPos)
{
    const Game& game = m_controller.getGame();

    switch (ev.type)
    {
    case input::InputEventType::LeftPressed:
        if (m_renderer.getSidebarArea().contains(viewPos))
        {
            m_hud.handleLeftPress(viewPos);
        }
        else
        {
            const std::size_t movesBefore = game.getMoveHistory().size();
            const bool promoBefore = game.hasPendingPromotion();
            m_boardController.handleLeftPress(viewPos, m_controller, m_renderer);
            if (game.getMoveHistory().size() != movesBefore ||
                game.hasPendingPromotion() != promoBefore)
            {
                m_hasUnsavedProgress = true;
            }
            syncPostBoardAction();
        }
        break;
    case input::InputEventType::MouseMoved:
        m_hud.handleMouseMove(viewPos);
        m_boardController.handleMouseMove(viewPos, game);
        break;
    case input::InputEventType::LeftReleased:
    {
        const HudAction action = m_hud.handleLeftRelease(viewPos);
        if (action == HudAction::ClaimDraw)
        {
            requestClaimDrawConfirmation();
            return;
        }
        if (action == HudAction::SaveGame)
        {
            handleSaveAction();
            return;
        }
        if (action == HudAction::RestartGame)
        {
            requestRestartConfirmation();
            return;
        }
        if (action == HudAction::MainMenu)
        {
            requestMainMenuConfirmation();
            return;
        }

        const std::size_t movesBefore = game.getMoveHistory().size();
        const bool promoBefore = game.hasPendingPromotion();
        m_boardController.handleLeftRelease(viewPos, m_controller, m_renderer);
        if (game.getMoveHistory().size() != movesBefore ||
            game.hasPendingPromotion() != promoBefore)
        {
            m_hasUnsavedProgress = true;
        }
        syncPostBoardAction();
        break;
    }
    case input::InputEventType::RightPressed:
        m_boardController.handleRightClick();
        break;
    case input::InputEventType::EscapePressed:
        m_boardController.handleEscape();
        break;
    default:
        break;
    }
}

bool AppSession::handleDialogInput(const input::InputEvent& ev, sf::Vector2f viewPos)
{
    DialogResult result = DialogResult::None;

    switch (ev.type)
    {
    case input::InputEventType::MouseMoved:
        m_dialog.handleMouseMove(viewPos);
        return false;
    case input::InputEventType::LeftPressed:
        m_dialog.handleLeftPress(viewPos);
        return false;
    case input::InputEventType::LeftReleased:
        result = m_dialog.handleLeftRelease(viewPos);
        break;
    case input::InputEventType::EscapePressed:
        result = m_dialog.handleEscape();
        break;
    case input::InputEventType::RightPressed:
    default:
        return false;
    }

    if (result == DialogResult::None)
    {
        return false;
    }

    if (m_state == AppState::Promotion)
    {
        std::optional<PieceType> promoChoice;
        switch (result)
        {
        case DialogResult::PromoteQueen:
            promoChoice = PieceType::Queen;
            break;
        case DialogResult::PromoteRook:
            promoChoice = PieceType::Rook;
            break;
        case DialogResult::PromoteBishop:
            promoChoice = PieceType::Bishop;
            break;
        case DialogResult::PromoteKnight:
            promoChoice = PieceType::Knight;
            break;
        default:
            break;
        }

        if (promoChoice.has_value() && m_controller.completeHumanPromotion(*promoChoice))
        {
            m_hasUnsavedProgress = true;
            m_dialog.close();
            m_boardController.setModalDialogOpen(false);
            const Game& game = m_controller.getGame();
            m_boardController.updateCheckIndicator(game);
            m_hud.syncWithGame(game);
            if (game.isGameOver())
            {
                recordCompletedGameIfNeeded();
                m_dialog.openGameOver(game);
                m_boardController.setModalDialogOpen(true);
                m_state = AppState::GameOver;
            }
            else
            {
                m_state = AppState::Playing;
            }
        }
        return false;
    }

    switch (result)
    {
    case DialogResult::Cancelled:
    case DialogResult::Acknowledge:
        m_dialog.close();
        m_pendingTargetId.clear();
        m_boardController.setModalDialogOpen(false);
        m_state = m_confirmationReturnState;
        break;
    case DialogResult::ConfirmExit:
    case DialogResult::ConfirmExitWithoutSaving:
        m_controller.stopThinking();
        m_dialog.close();
        return true;
    case DialogResult::ConfirmSaveAndExit:
        m_dialog.close();
        if (saveCurrentMatchWithErrorDialog(m_confirmationReturnState))
        {
            m_hasUnsavedProgress = false;
            m_controller.stopThinking();
            return true;
        }
        break;
    case DialogResult::ConfirmSaveAndMainMenu:
        m_dialog.close();
        if (saveCurrentMatchWithErrorDialog(AppState::Playing))
        {
            returnToMainMenu();
        }
        break;
    case DialogResult::ConfirmMainMenuWithoutSaving:
    case DialogResult::ConfirmMainMenu:
    case DialogResult::GameOverMainMenu:
        returnToMainMenu();
        break;
    case DialogResult::ConfirmRestart:
    case DialogResult::GameOverRestart:
        restartCurrentGame();
        break;
    case DialogResult::ConfirmDeleteSave:
    {
        std::string error;
        const std::string targetId = m_pendingTargetId;
        m_pendingTargetId.clear();
        m_dialog.close();
        if (!m_saveManager.deleteSavedGame(targetId, error))
        {
            openSavedGamesScreen();
            openNotification("DELETE FAILED", error, AppState::SavedGames);
        }
        else
        {
            openSavedGamesScreen();
        }
        break;
    }
    case DialogResult::ConfirmDeleteHistory:
    {
        std::string error;
        const std::string targetId = m_pendingTargetId;
        m_pendingTargetId.clear();
        m_dialog.close();
        if (!m_historyManager.deleteRecord(targetId, error))
        {
            openHistoryScreen();
            openNotification("DELETE FAILED", error, AppState::GameHistory);
        }
        else
        {
            openHistoryScreen();
        }
        break;
    }
    case DialogResult::ConfirmClearHistory:
    {
        std::string error;
        m_dialog.close();
        if (!m_historyManager.clearAllHistory(error))
        {
            openHistoryScreen();
            openNotification("CLEAR FAILED", error, AppState::GameHistory);
        }
        else
        {
            openHistoryScreen();
        }
        break;
    }
    case DialogResult::ConfirmClaimDraw:
    {
        bool claimed = false;
        const Game& game = m_controller.getGame();
        if (game.canClaimThreefoldRepetition())
        {
            claimed = m_controller.claimThreefoldRepetition();
        }
        else if (game.canClaimFiftyMoveRule())
        {
            claimed = m_controller.claimFiftyMoveRule();
        }
        m_dialog.close();
        m_hud.syncWithGame(m_controller.getGame());
        if (claimed && m_controller.getGame().isGameOver())
        {
            m_hasUnsavedProgress = false;
            recordCompletedGameIfNeeded();
            m_dialog.openGameOver(m_controller.getGame());
            m_boardController.setModalDialogOpen(true);
            m_state = AppState::GameOver;
        }
        else
        {
            m_boardController.setModalDialogOpen(false);
            m_state = AppState::Playing;
        }
        break;
    }
    default:
        break;
    }

    return false;
}

void AppSession::openSavedGamesScreen()
{
    m_controller.stopThinking();
    std::vector<storage::SavedGameSummary> saves;
    std::vector<std::string> warnings;
    m_saveManager.listSavedGames(saves, warnings);
    m_savedGamesScreen.setSavedGames(std::move(saves), std::move(warnings));
    m_savedGamesScreen.updateLayout(m_windowSize);
    m_transitionAlpha = 0.35f;
    m_state = AppState::SavedGames;
}

void AppSession::openHistoryScreen()
{
    m_controller.stopThinking();
    std::vector<storage::GameHistoryRecord> records;
    std::vector<std::string> warnings;
    m_historyManager.listHistory(records, warnings);
    m_historyScreen.setRecords(std::move(records), std::move(warnings));
    m_historyScreen.updateLayout(m_windowSize);
    m_transitionAlpha = 0.35f;
    m_state = AppState::GameHistory;
}

void AppSession::openNotification(const std::string& title,
                                  const std::string& message,
                                  AppState returnState)
{
    m_confirmationReturnState = returnState;
    m_boardController.setModalDialogOpen(returnState == AppState::Playing);
    if (m_dialog.openNotification(title, message))
    {
        m_state = AppState::Confirmation;
    }
}

void AppSession::startNewGame(GameMode mode,
                              std::optional<Difficulty> difficulty,
                              const std::string& player1Name,
                              const std::string& player2Name)
{
    m_dialog.close();
    m_controller.startNewGame(mode, difficulty, player1Name, player2Name);
    m_boardController.clearSelection();
    m_boardController.updateCheckIndicator(m_controller.getGame());
    m_boardController.setModalDialogOpen(false);
    m_hud.syncWithGame(m_controller.getGame());
    m_hasUnsavedProgress = false;
    m_lastRecordedGameId.clear();
    m_transitionAlpha = 0.55f;
    m_state = AppState::Playing;
}

void AppSession::restartCurrentGame()
{
    m_dialog.close();
    m_controller.restart();
    m_boardController.clearSelection();
    m_boardController.updateCheckIndicator(m_controller.getGame());
    m_boardController.setModalDialogOpen(false);
    m_hud.syncWithGame(m_controller.getGame());
    m_hasUnsavedProgress = false;
    m_lastRecordedGameId.clear();
    m_transitionAlpha = 0.45f;
    m_state = AppState::Playing;
}

void AppSession::returnToMainMenu()
{
    m_controller.stopThinking();
    m_dialog.close();
    m_pendingTargetId.clear();
    m_boardController.clearSelection();
    m_boardController.updateCheckIndicator(m_controller.getGame());
    m_boardController.setModalDialogOpen(false);
    m_mainMenu.resetToRoot();
    m_hasUnsavedProgress = false;
    m_transitionAlpha = 0.55f;
    m_state = AppState::MainMenu;
}

void AppSession::handleSaveAction()
{
    if (m_state != AppState::Playing || m_dialog.isOpen())
    {
        return;
    }

    std::string error;
    if (m_saveManager.saveGame(m_controller.getGame(), error))
    {
        m_hasUnsavedProgress = false;
        openNotification("GAME SAVED", "Match saved successfully.", AppState::Playing);
    }
    else
    {
        openNotification("SAVE FAILED", error, AppState::Playing);
    }
}

bool AppSession::saveCurrentMatchWithErrorDialog(AppState returnState)
{
    std::string error;
    if (m_saveManager.saveGame(m_controller.getGame(), error))
    {
        return true;
    }
    openNotification("SAVE FAILED", error, returnState);
    return false;
}

void AppSession::syncPostBoardAction()
{
    const Game& game = m_controller.getGame();
    m_boardController.updateCheckIndicator(game);
    m_hud.syncWithGame(game);

    if (game.hasPendingPromotion())
    {
        m_dialog.openPromotion(game.getCurrentTurn());
        m_boardController.setModalDialogOpen(true);
        m_state = AppState::Promotion;
        return;
    }

    if (game.isGameOver())
    {
        m_hasUnsavedProgress = false;
        recordCompletedGameIfNeeded();
        m_dialog.openGameOver(game);
        m_boardController.setModalDialogOpen(true);
        m_state = AppState::GameOver;
    }
}

void AppSession::recordCompletedGameIfNeeded()
{
    const Game& game = m_controller.getGame();
    if (!game.isGameOver())
    {
        return;
    }

    const std::string& id = game.getGameId();
    if (id.empty() || id == m_lastRecordedGameId)
    {
        return;
    }

    std::string ignoreError;
    if (m_saveManager.hasSavedGame(id))
    {
        m_saveManager.deleteSavedGame(id, ignoreError);
    }

    std::string recordError;
    if (m_historyManager.recordCompletedGame(game, recordError) ||
        m_historyManager.hasRecord(id))
    {
        m_lastRecordedGameId = id;
    }
}

} // namespace chess::gui
