#pragma once

#include "engine/ChessTypes.hpp"
#include "game/Game.hpp"
#include "gui/Button.hpp"
#include "resources/ResourceManager.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include <array>
#include <string>

namespace chess::gui
{

enum class DialogType
{
    None,
    Promotion,
    RestartConfirmation,
    ExitConfirmation,
    MainMenuConfirmation,
    UnfinishedExitConfirmation,
    UnfinishedMainMenuConfirmation,
    DeleteSaveConfirmation,
    DeleteHistoryConfirmation,
    ClearHistoryConfirmation,
    ClaimDrawConfirmation,
    Notification,
    GameOver
};

enum class DialogResult
{
    None,
    Cancelled,
    Acknowledge,
    PromoteQueen,
    PromoteRook,
    PromoteBishop,
    PromoteKnight,
    ConfirmRestart,
    ConfirmExit,
    ConfirmMainMenu,
    ConfirmSaveAndExit,
    ConfirmExitWithoutSaving,
    ConfirmSaveAndMainMenu,
    ConfirmMainMenuWithoutSaving,
    ConfirmDeleteSave,
    ConfirmDeleteHistory,
    ConfirmClearHistory,
    ConfirmClaimDraw,
    GameOverRestart,
    GameOverMainMenu
};

// Unified neutral-grayscale modal dialog supporting promotions, 1/2/3-button prompts, and game over
class ModalDialog
{
public:
    ModalDialog();

    bool isOpen() const;
    DialogType getType() const;

    // Opening fails if a dialog is already active (prevents duplicate dialogs)
    bool openPromotion(PieceColor playerColor);
    bool openRestartConfirmation();
    bool openExitConfirmation();
    bool openMainMenuConfirmation();
    bool openUnfinishedExitConfirmation(bool canSave);
    bool openUnfinishedMainMenuConfirmation(bool canSave);
    bool openDeleteSaveConfirmation(const std::string& saveLabel);
    bool openDeleteHistoryConfirmation(const std::string& recordLabel);
    bool openClearHistoryConfirmation();
    bool openClaimDrawConfirmation(const std::string& reasonText);
    bool openNotification(const std::string& title, const std::string& message);
    bool openGameOver(const Game& game);
    void close();

    void updateLayout(sf::Vector2u windowSize);

    void handleMouseMove(sf::Vector2f viewPos);
    void handleLeftPress(sf::Vector2f viewPos);
    DialogResult handleLeftRelease(sf::Vector2f viewPos);
    DialogResult handleEscape();

    void render(sf::RenderTarget& target, const resources::ResourceManager& resources) const;

    const sf::FloatRect& getCardBounds() const;
    const Button& getPrimaryButton() const;
    const Button& getSecondaryButton() const;
    const Button& getTertiaryButton() const;
    const Button& getPromotionButton(std::size_t index) const;

private:
    bool hasThreeButtons() const;
    void layoutPromotionCard();
    void layoutOneButtonCard();
    void layoutTwoButtonCard();
    void layoutThreeButtonCard();

    DialogType m_type = DialogType::None;
    PieceColor m_promotionColor = PieceColor::White;

    std::string m_title;
    std::string m_message;
    std::string m_scoresLine;

    sf::Vector2u m_windowSize{1024u, 720u};
    sf::FloatRect m_cardBounds{{0.f, 0.f}, {0.f, 0.f}};

    // Used for confirmations, notifications, and Game Over
    Button m_primaryButton;
    Button m_secondaryButton;
    Button m_tertiaryButton;

    // Used for Pawn Promotion (Queen, Rook, Bishop, Knight)
    std::array<Button, 4> m_promotionButtons;
};

} // namespace chess::gui
