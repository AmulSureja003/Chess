#pragma once

#include "engine/ChessTypes.hpp"
#include "game/Game.hpp"
#include "gui/Button.hpp"
#include "resources/ResourceManager.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include <array>
#include <optional>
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
    ClaimDrawConfirmation,
    GameOver
};

enum class DialogResult
{
    None,
    Cancelled,
    PromoteQueen,
    PromoteRook,
    PromoteBishop,
    PromoteKnight,
    ConfirmRestart,
    ConfirmExit,
    ConfirmMainMenu,
    ConfirmClaimDraw,
    GameOverRestart,
    GameOverMainMenu
};

// Unified neutral-grayscale modal dialog supporting promotion, confirmations, and game over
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
    bool openClaimDrawConfirmation(const std::string& reasonText);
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
    const Button& getPromotionButton(std::size_t index) const;

private:
    void layoutPromotionCard();
    void layoutTwoButtonCard();

    DialogType m_type = DialogType::None;
    PieceColor m_promotionColor = PieceColor::White;

    std::string m_title;
    std::string m_message;
    std::string m_scoresLine;

    sf::Vector2u m_windowSize{1024u, 720u};
    sf::FloatRect m_cardBounds{{0.f, 0.f}, {0.f, 0.f}};

    // Used for confirmations and Game Over
    Button m_primaryButton;
    Button m_secondaryButton;

    // Used for Pawn Promotion (Queen, Rook, Bishop, Knight)
    std::array<Button, 4> m_promotionButtons;
};

} // namespace chess::gui
