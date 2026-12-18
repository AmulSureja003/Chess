#include "gui/ModalDialog.hpp"
#include "gui/Renderer.hpp"
#include "gui/UiHelpers.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>

#include <algorithm>
#include <cmath>

namespace chess::gui
{

namespace
{

const sf::Color BACKDROP_COLOR(0, 0, 0, 145);
const sf::Color DIALOG_FILL(46, 46, 46);
const sf::Color DIALOG_BORDER(160, 160, 160);
const sf::Color TITLE_COLOR(242, 242, 242);
const sf::Color MESSAGE_COLOR(200, 200, 200);
const sf::Color SCORE_BOX_FILL(38, 38, 38);

const std::array<PieceType, 4> PROMOTION_CHOICES = {
    PieceType::Queen,
    PieceType::Rook,
    PieceType::Bishop,
    PieceType::Knight
};

const std::array<const char*, 4> PROMOTION_LABELS = {
    "Queen",
    "Rook",
    "Bishop",
    "Knight"
};

std::string formatDrawReason(DrawReason reason)
{
    switch (reason)
    {
    case DrawReason::Stalemate:
        return "Reason: Stalemate";
    case DrawReason::DeadPosition:
        return "Reason: Dead Position (Insufficient Material)";
    case DrawReason::ThreefoldRepetition:
        return "Reason: Threefold Repetition";
    case DrawReason::FivefoldRepetition:
        return "Reason: Fivefold Repetition";
    case DrawReason::FiftyMoveRule:
        return "Reason: Fifty-Move Rule";
    case DrawReason::SeventyFiveMoveRule:
        return "Reason: Seventy-Five-Move Rule";
    case DrawReason::None:
        return "Reason: Draw";
    }
    return "Reason: Draw";
}

} // namespace

ModalDialog::ModalDialog()
    : m_primaryButton({}, "Confirm")
    , m_secondaryButton({}, "Cancel")
    , m_tertiaryButton({}, "Cancel")
    , m_promotionButtons{{
          Button({}, "Queen"),
          Button({}, "Rook"),
          Button({}, "Bishop"),
          Button({}, "Knight")
      }}
{
}

bool ModalDialog::isOpen() const
{
    return m_type != DialogType::None;
}

DialogType ModalDialog::getType() const
{
    return m_type;
}

bool ModalDialog::hasThreeButtons() const
{
    return m_type == DialogType::UnfinishedExitConfirmation ||
           m_type == DialogType::UnfinishedMainMenuConfirmation;
}

bool ModalDialog::openPromotion(PieceColor playerColor)
{
    if (isOpen())
    {
        return false;
    }

    m_type = DialogType::Promotion;
    m_promotionColor = playerColor;
    m_title = "PAWN PROMOTION";
    m_message = (playerColor == PieceColor::White)
                    ? "Player 1 (White): Choose promotion piece"
                    : "Player 2 (Black): Choose promotion piece";
    m_scoresLine.clear();

    for (auto& btn : m_promotionButtons)
    {
        btn.setLabel("");
        btn.resetInteraction();
        btn.setEnabled(true);
    }

    updateLayout(m_windowSize);
    return true;
}

bool ModalDialog::openRestartConfirmation()
{
    if (isOpen())
    {
        return false;
    }

    m_type = DialogType::RestartConfirmation;
    m_title = "RESTART GAME";
    m_message = "Restart the match? Current progress will be lost.";
    m_scoresLine.clear();
    m_primaryButton.setLabel("Restart");
    m_secondaryButton.setLabel("Cancel");
    m_primaryButton.setEnabled(true);
    m_secondaryButton.setEnabled(true);
    m_primaryButton.resetInteraction();
    m_secondaryButton.resetInteraction();
    updateLayout(m_windowSize);
    return true;
}

bool ModalDialog::openExitConfirmation()
{
    if (isOpen())
    {
        return false;
    }

    m_type = DialogType::ExitConfirmation;
    m_title = "EXIT CHESS";
    m_message = "Are you sure you want to exit the game?";
    m_scoresLine.clear();
    m_primaryButton.setLabel("Exit");
    m_secondaryButton.setLabel("Cancel");
    m_primaryButton.setEnabled(true);
    m_secondaryButton.setEnabled(true);
    m_primaryButton.resetInteraction();
    m_secondaryButton.resetInteraction();
    updateLayout(m_windowSize);
    return true;
}

bool ModalDialog::openMainMenuConfirmation()
{
    if (isOpen())
    {
        return false;
    }

    m_type = DialogType::MainMenuConfirmation;
    m_title = "RETURN TO MAIN MENU";
    m_message = "Return to Main Menu? Current match will end.";
    m_scoresLine.clear();
    m_primaryButton.setLabel("Main Menu");
    m_secondaryButton.setLabel("Cancel");
    m_primaryButton.setEnabled(true);
    m_secondaryButton.setEnabled(true);
    m_primaryButton.resetInteraction();
    m_secondaryButton.resetInteraction();
    updateLayout(m_windowSize);
    return true;
}

bool ModalDialog::openUnfinishedExitConfirmation(bool canSave)
{
    if (isOpen())
    {
        return false;
    }

    m_type = DialogType::UnfinishedExitConfirmation;
    m_title = "LEAVE UNFINISHED GAME";
    m_message = canSave ? "Save the current match before exiting?"
                        : "Finish promotion before saving, or exit without saving.";
    m_scoresLine.clear();
    m_primaryButton.setLabel("Save and Exit");
    m_secondaryButton.setLabel("Exit Without Saving");
    m_tertiaryButton.setLabel("Cancel");
    m_primaryButton.setEnabled(canSave);
    m_secondaryButton.setEnabled(true);
    m_tertiaryButton.setEnabled(true);
    m_primaryButton.resetInteraction();
    m_secondaryButton.resetInteraction();
    m_tertiaryButton.resetInteraction();
    updateLayout(m_windowSize);
    return true;
}

bool ModalDialog::openUnfinishedMainMenuConfirmation(bool canSave)
{
    if (isOpen())
    {
        return false;
    }

    m_type = DialogType::UnfinishedMainMenuConfirmation;
    m_title = "RETURN TO MAIN MENU";
    m_message = canSave ? "Save the current match before returning to Main Menu?"
                        : "Finish promotion before saving, or exit without saving.";
    m_scoresLine.clear();
    m_primaryButton.setLabel("Save and Exit");
    m_secondaryButton.setLabel("Exit Without Saving");
    m_tertiaryButton.setLabel("Cancel");
    m_primaryButton.setEnabled(canSave);
    m_secondaryButton.setEnabled(true);
    m_tertiaryButton.setEnabled(true);
    m_primaryButton.resetInteraction();
    m_secondaryButton.resetInteraction();
    m_tertiaryButton.resetInteraction();
    updateLayout(m_windowSize);
    return true;
}

bool ModalDialog::openDeleteSaveConfirmation(const std::string& saveLabel)
{
    if (isOpen())
    {
        return false;
    }

    m_type = DialogType::DeleteSaveConfirmation;
    m_title = "DELETE SAVED GAME";
    m_message = "Delete saved match (" + saveLabel + ")?";
    m_scoresLine.clear();
    m_primaryButton.setLabel("Delete");
    m_secondaryButton.setLabel("Cancel");
    m_primaryButton.setEnabled(true);
    m_secondaryButton.setEnabled(true);
    m_primaryButton.resetInteraction();
    m_secondaryButton.resetInteraction();
    updateLayout(m_windowSize);
    return true;
}

bool ModalDialog::openDeleteHistoryConfirmation(const std::string& recordLabel)
{
    if (isOpen())
    {
        return false;
    }

    m_type = DialogType::DeleteHistoryConfirmation;
    m_title = "DELETE HISTORY RECORD";
    m_message = "Delete history record (" + recordLabel + ")?";
    m_scoresLine.clear();
    m_primaryButton.setLabel("Delete");
    m_secondaryButton.setLabel("Cancel");
    m_primaryButton.setEnabled(true);
    m_secondaryButton.setEnabled(true);
    m_primaryButton.resetInteraction();
    m_secondaryButton.resetInteraction();
    updateLayout(m_windowSize);
    return true;
}

bool ModalDialog::openClearHistoryConfirmation()
{
    if (isOpen())
    {
        return false;
    }

    m_type = DialogType::ClearHistoryConfirmation;
    m_title = "CLEAR ALL HISTORY";
    m_message = "Delete every completed game record permanently?";
    m_scoresLine.clear();
    m_primaryButton.setLabel("Clear All");
    m_secondaryButton.setLabel("Cancel");
    m_primaryButton.setEnabled(true);
    m_secondaryButton.setEnabled(true);
    m_primaryButton.resetInteraction();
    m_secondaryButton.resetInteraction();
    updateLayout(m_windowSize);
    return true;
}

bool ModalDialog::openClaimDrawConfirmation(const std::string& reasonText)
{
    if (isOpen())
    {
        return false;
    }

    m_type = DialogType::ClaimDrawConfirmation;
    m_title = "CLAIM DRAW";
    m_message = reasonText;
    m_scoresLine.clear();
    m_primaryButton.setLabel("Claim Draw");
    m_secondaryButton.setLabel("Cancel");
    m_primaryButton.setEnabled(true);
    m_secondaryButton.setEnabled(true);
    m_primaryButton.resetInteraction();
    m_secondaryButton.resetInteraction();
    updateLayout(m_windowSize);
    return true;
}

bool ModalDialog::openNotification(const std::string& title, const std::string& message)
{
    if (isOpen())
    {
        return false;
    }

    m_type = DialogType::Notification;
    m_title = title;
    m_message = message;
    m_scoresLine.clear();
    m_primaryButton.setLabel("OK");
    m_primaryButton.setEnabled(true);
    m_primaryButton.resetInteraction();
    updateLayout(m_windowSize);
    return true;
}

bool ModalDialog::openGameOver(const Game& game)
{
    if (isOpen())
    {
        return false;
    }

    m_type = DialogType::GameOver;
    if (game.getStatus() == GameStatus::Checkmate)
    {
        const PieceColor winColor = game.getWinner().value_or(PieceColor::White);
        const PieceColor loseColor = oppositeColor(winColor);
        const std::string winnerName = game.getPlayerDisplayName(winColor);
        const std::string loserName = game.getPlayerDisplayName(loseColor);
        m_title = winnerName + " Wins!";
        m_message = "Checkmate - " + loserName + " checkmated";
    }
    else
    {
        m_title = "MATCH DRAW";
        m_message = formatDrawReason(game.getDrawReason());
    }

    const std::string p1Name = game.getPlayer1().getDisplayName(game.getGameMode());
    const std::string p2Name = game.getPlayer2().getDisplayName(game.getGameMode());
    m_scoresLine = "Final Scores  |  " + p1Name + ": " +
                   std::to_string(game.getPlayer1().getScore()) +
                   "    " + p2Name + ": " +
                   std::to_string(game.getPlayer2().getScore());

    m_primaryButton.setLabel("Restart Game");
    m_secondaryButton.setLabel("Main Menu");
    m_primaryButton.setEnabled(true);
    m_secondaryButton.setEnabled(true);
    m_primaryButton.resetInteraction();
    m_secondaryButton.resetInteraction();
    updateLayout(m_windowSize);
    return true;
}

void ModalDialog::close()
{
    m_type = DialogType::None;
    m_primaryButton.setEnabled(true);
    m_secondaryButton.setEnabled(true);
    m_tertiaryButton.setEnabled(true);
    m_primaryButton.resetInteraction();
    m_secondaryButton.resetInteraction();
    m_tertiaryButton.resetInteraction();
    for (auto& btn : m_promotionButtons)
    {
        btn.resetInteraction();
    }
}

void ModalDialog::updateLayout(sf::Vector2u windowSize)
{
    if (windowSize.x == 0u || windowSize.y == 0u)
    {
        return;
    }

    m_windowSize = windowSize;
    if (!isOpen())
    {
        return;
    }

    if (m_type == DialogType::Promotion)
    {
        layoutPromotionCard();
    }
    else if (m_type == DialogType::Notification)
    {
        layoutOneButtonCard();
    }
    else if (hasThreeButtons())
    {
        layoutThreeButtonCard();
    }
    else
    {
        layoutTwoButtonCard();
    }
}

void ModalDialog::handleMouseMove(sf::Vector2f viewPos)
{
    if (!isOpen())
    {
        return;
    }

    if (m_type == DialogType::Promotion)
    {
        for (auto& btn : m_promotionButtons)
        {
            btn.handleMouseMove(viewPos);
        }
    }
    else if (m_type == DialogType::Notification)
    {
        m_primaryButton.handleMouseMove(viewPos);
    }
    else
    {
        m_primaryButton.handleMouseMove(viewPos);
        m_secondaryButton.handleMouseMove(viewPos);
        if (hasThreeButtons())
        {
            m_tertiaryButton.handleMouseMove(viewPos);
        }
    }
}

void ModalDialog::handleLeftPress(sf::Vector2f viewPos)
{
    if (!isOpen())
    {
        return;
    }

    if (m_type == DialogType::Promotion)
    {
        for (auto& btn : m_promotionButtons)
        {
            btn.handleLeftPress(viewPos);
        }
    }
    else if (m_type == DialogType::Notification)
    {
        m_primaryButton.handleLeftPress(viewPos);
    }
    else
    {
        m_primaryButton.handleLeftPress(viewPos);
        m_secondaryButton.handleLeftPress(viewPos);
        if (hasThreeButtons())
        {
            m_tertiaryButton.handleLeftPress(viewPos);
        }
    }
}

DialogResult ModalDialog::handleLeftRelease(sf::Vector2f viewPos)
{
    if (!isOpen())
    {
        return DialogResult::None;
    }

    if (m_type == DialogType::Promotion)
    {
        if (m_promotionButtons[0].handleLeftRelease(viewPos))
        {
            return DialogResult::PromoteQueen;
        }
        if (m_promotionButtons[1].handleLeftRelease(viewPos))
        {
            return DialogResult::PromoteRook;
        }
        if (m_promotionButtons[2].handleLeftRelease(viewPos))
        {
            return DialogResult::PromoteBishop;
        }
        if (m_promotionButtons[3].handleLeftRelease(viewPos))
        {
            return DialogResult::PromoteKnight;
        }
        return DialogResult::None;
    }

    const bool primaryClicked = m_primaryButton.handleLeftRelease(viewPos);
    if (m_type == DialogType::Notification)
    {
        return primaryClicked ? DialogResult::Acknowledge : DialogResult::None;
    }

    const bool secondaryClicked = m_secondaryButton.handleLeftRelease(viewPos);
    const bool tertiaryClicked = hasThreeButtons() && m_tertiaryButton.handleLeftRelease(viewPos);

    if (primaryClicked)
    {
        switch (m_type)
        {
        case DialogType::RestartConfirmation:
            return DialogResult::ConfirmRestart;
        case DialogType::ExitConfirmation:
            return DialogResult::ConfirmExit;
        case DialogType::MainMenuConfirmation:
            return DialogResult::ConfirmMainMenu;
        case DialogType::UnfinishedExitConfirmation:
            return DialogResult::ConfirmSaveAndExit;
        case DialogType::UnfinishedMainMenuConfirmation:
            return DialogResult::ConfirmSaveAndMainMenu;
        case DialogType::DeleteSaveConfirmation:
            return DialogResult::ConfirmDeleteSave;
        case DialogType::DeleteHistoryConfirmation:
            return DialogResult::ConfirmDeleteHistory;
        case DialogType::ClearHistoryConfirmation:
            return DialogResult::ConfirmClearHistory;
        case DialogType::ClaimDrawConfirmation:
            return DialogResult::ConfirmClaimDraw;
        case DialogType::GameOver:
            return DialogResult::GameOverRestart;
        case DialogType::None:
        case DialogType::Promotion:
        case DialogType::Notification:
            break;
        }
    }

    if (secondaryClicked)
    {
        switch (m_type)
        {
        case DialogType::UnfinishedExitConfirmation:
            return DialogResult::ConfirmExitWithoutSaving;
        case DialogType::UnfinishedMainMenuConfirmation:
            return DialogResult::ConfirmMainMenuWithoutSaving;
        case DialogType::GameOver:
            return DialogResult::GameOverMainMenu;
        default:
            return DialogResult::Cancelled;
        }
    }

    if (tertiaryClicked)
    {
        return DialogResult::Cancelled;
    }

    return DialogResult::None;
}

DialogResult ModalDialog::handleEscape()
{
    if (m_type == DialogType::Notification)
    {
        return DialogResult::Acknowledge;
    }

    // Mandatory pawn promotion and game-over dialogs cannot be dismissed with Escape
    if (m_type == DialogType::RestartConfirmation ||
        m_type == DialogType::ExitConfirmation ||
        m_type == DialogType::MainMenuConfirmation ||
        m_type == DialogType::UnfinishedExitConfirmation ||
        m_type == DialogType::UnfinishedMainMenuConfirmation ||
        m_type == DialogType::DeleteSaveConfirmation ||
        m_type == DialogType::DeleteHistoryConfirmation ||
        m_type == DialogType::ClearHistoryConfirmation ||
        m_type == DialogType::ClaimDrawConfirmation)
    {
        return DialogResult::Cancelled;
    }

    return DialogResult::None;
}

void ModalDialog::render(sf::RenderTarget& target,
                         const resources::ResourceManager& resources) const
{
    if (!isOpen())
    {
        return;
    }

    sf::RectangleShape backdrop(
        {static_cast<float>(m_windowSize.x), static_cast<float>(m_windowSize.y)});
    backdrop.setPosition({0.f, 0.f});
    backdrop.setFillColor(BACKDROP_COLOR);
    target.draw(backdrop);

    sf::RectangleShape card(m_cardBounds.size);
    card.setPosition(m_cardBounds.position);
    card.setFillColor(DIALOG_FILL);
    card.setOutlineColor(DIALOG_BORDER);
    card.setOutlineThickness(2.f);
    target.draw(card);

    const sf::Font* font = resources.getFont("ui_bold");
    if (font != nullptr)
    {
        const unsigned int titleSize =
            static_cast<unsigned int>(std::clamp(m_cardBounds.size.y * 0.095f, 18.f, 25.f));
        const unsigned int msgSize =
            static_cast<unsigned int>(std::clamp(m_cardBounds.size.y * 0.062f, 12.f, 16.f));

        const float titleYRatio = hasThreeButtons() ? 0.14f : 0.17f;
        const float msgYRatio = hasThreeButtons() ? 0.28f : 0.35f;

        sf::Text titleText(*font, m_title, titleSize);
        titleText.setFillColor(TITLE_COLOR);
        fitTextToWidth(titleText, m_cardBounds.size.x - 36.f, 13u);
        titleText.setOrigin(titleText.getLocalBounds().getCenter());
        titleText.setPosition({m_cardBounds.getCenter().x,
                               m_cardBounds.position.y + m_cardBounds.size.y * titleYRatio});
        target.draw(titleText);

        sf::Text msgText(*font, m_message, msgSize);
        msgText.setFillColor(MESSAGE_COLOR);
        fitTextToWidth(msgText, m_cardBounds.size.x - 36.f, 10u);
        msgText.setOrigin(msgText.getLocalBounds().getCenter());
        msgText.setPosition({m_cardBounds.getCenter().x,
                             m_cardBounds.position.y + m_cardBounds.size.y * msgYRatio});
        target.draw(msgText);

        if (!m_scoresLine.empty())
        {
            const float boxW = m_cardBounds.size.x - 40.f;
            const float boxH = 38.f;
            const float boxX = m_cardBounds.position.x + 20.f;
            const float boxY = m_cardBounds.position.y + m_cardBounds.size.y * 0.46f;

            sf::RectangleShape scoreBox({boxW, boxH});
            scoreBox.setPosition({boxX, boxY});
            scoreBox.setFillColor(SCORE_BOX_FILL);
            scoreBox.setOutlineColor(sf::Color(86, 86, 86));
            scoreBox.setOutlineThickness(1.f);
            target.draw(scoreBox);

            sf::Text scoreText(*font, m_scoresLine, msgSize);
            scoreText.setFillColor(TITLE_COLOR);
            fitTextToWidth(scoreText, boxW - 16.f, 9u);
            scoreText.setOrigin(scoreText.getLocalBounds().getCenter());
            scoreText.setPosition(scoreBox.getGlobalBounds().getCenter());
            target.draw(scoreText);
        }
    }

    if (m_type == DialogType::Promotion)
    {
        for (std::size_t i = 0; i < m_promotionButtons.size(); ++i)
        {
            m_promotionButtons[i].render(target, font);

            const sf::FloatRect btnBounds = m_promotionButtons[i].getBounds();
            const std::string texKey =
                Renderer::getTextureKey(PROMOTION_CHOICES[i], m_promotionColor);
            if (const sf::Texture* tex = resources.getTexture(texKey))
            {
                const float targetIcon = std::min(btnBounds.size.x, btnBounds.size.y) * 0.58f;
                Renderer::drawScaledTexture(
                    target,
                    *tex,
                    {btnBounds.getCenter().x, btnBounds.position.y + btnBounds.size.y * 0.40f},
                    targetIcon);
            }

            if (font != nullptr)
            {
                const unsigned int lblSize =
                    static_cast<unsigned int>(std::clamp(btnBounds.size.y * 0.16f, 11.f, 14.f));
                sf::Text lbl(*font, PROMOTION_LABELS[i], lblSize);
                lbl.setFillColor(TITLE_COLOR);
                lbl.setOrigin(lbl.getLocalBounds().getCenter());
                lbl.setPosition({btnBounds.getCenter().x,
                                 btnBounds.position.y + btnBounds.size.y * 0.82f});
                target.draw(lbl);
            }
        }
    }
    else if (m_type == DialogType::Notification)
    {
        m_primaryButton.render(target, font);
    }
    else
    {
        m_primaryButton.render(target, font);
        m_secondaryButton.render(target, font);
        if (hasThreeButtons())
        {
            m_tertiaryButton.render(target, font);
        }
    }
}

const sf::FloatRect& ModalDialog::getCardBounds() const
{
    return m_cardBounds;
}

const Button& ModalDialog::getPrimaryButton() const
{
    return m_primaryButton;
}

const Button& ModalDialog::getSecondaryButton() const
{
    return m_secondaryButton;
}

const Button& ModalDialog::getTertiaryButton() const
{
    return m_tertiaryButton;
}

const Button& ModalDialog::getPromotionButton(std::size_t index) const
{
    return m_promotionButtons.at(index);
}

void ModalDialog::layoutPromotionCard()
{
    const float w = static_cast<float>(m_windowSize.x);
    const float h = static_cast<float>(m_windowSize.y);

    const float cardW = std::clamp(w * 0.52f, 380.f, 520.f);
    const float cardH = std::clamp(h * 0.34f, 210.f, 260.f);
    const float cardX = std::floor((w - cardW) * 0.5f);
    const float cardY = std::floor((h - cardH) * 0.5f);
    m_cardBounds = sf::FloatRect({cardX, cardY}, {cardW, cardH});

    const float pad = 20.f;
    const float gap = 12.f;
    const float btnW = std::floor((cardW - (2.f * pad) - (3.f * gap)) / 4.f);
    const float btnH = std::floor(cardH * 0.44f);
    const float btnY = std::floor(cardY + cardH - pad - btnH);

    for (std::size_t i = 0; i < m_promotionButtons.size(); ++i)
    {
        const float bx = cardX + pad + static_cast<float>(i) * (btnW + gap);
        m_promotionButtons[i].setBounds(sf::FloatRect({bx, btnY}, {btnW, btnH}));
    }
}

void ModalDialog::layoutOneButtonCard()
{
    const float w = static_cast<float>(m_windowSize.x);
    const float h = static_cast<float>(m_windowSize.y);

    const float cardW = std::clamp(w * 0.48f, 360.f, 500.f);
    const float cardH = std::clamp(h * 0.32f, 185.f, 225.f);
    const float cardX = std::floor((w - cardW) * 0.5f);
    const float cardY = std::floor((h - cardH) * 0.5f);
    m_cardBounds = sf::FloatRect({cardX, cardY}, {cardW, cardH});

    const float pad = 24.f;
    const float btnW = std::clamp(cardW * 0.42f, 130.f, 180.f);
    const float btnH = 42.f;
    const float btnX = std::floor(cardX + (cardW - btnW) * 0.5f);
    const float btnY = std::floor(cardY + cardH - pad - btnH);

    m_primaryButton.setBounds(sf::FloatRect({btnX, btnY}, {btnW, btnH}));
}

void ModalDialog::layoutTwoButtonCard()
{
    const float w = static_cast<float>(m_windowSize.x);
    const float h = static_cast<float>(m_windowSize.y);

    const float cardW = std::clamp(w * 0.48f, 360.f, 480.f);
    const float baseH = (m_type == DialogType::GameOver) ? 265.f : 205.f;
    const float cardH = std::clamp(h * 0.36f, baseH, baseH + 45.f);
    const float cardX = std::floor((w - cardW) * 0.5f);
    const float cardY = std::floor((h - cardH) * 0.5f);
    m_cardBounds = sf::FloatRect({cardX, cardY}, {cardW, cardH});

    const float pad = 24.f;
    const float gap = 16.f;
    const float btnW = std::floor((cardW - (2.f * pad) - gap) * 0.5f);
    const float btnH = 44.f;
    const float btnY = std::floor(cardY + cardH - pad - btnH);

    m_primaryButton.setBounds(sf::FloatRect({cardX + pad, btnY}, {btnW, btnH}));
    m_secondaryButton.setBounds(sf::FloatRect({cardX + pad + btnW + gap, btnY}, {btnW, btnH}));
}

void ModalDialog::layoutThreeButtonCard()
{
    const float w = static_cast<float>(m_windowSize.x);
    const float h = static_cast<float>(m_windowSize.y);

    const float cardW = std::clamp(w * 0.52f, 380.f, 520.f);
    const float cardH = std::clamp(h * 0.48f, 290.f, 340.f);
    const float cardX = std::floor((w - cardW) * 0.5f);
    const float cardY = std::floor((h - cardH) * 0.5f);
    m_cardBounds = sf::FloatRect({cardX, cardY}, {cardW, cardH});

    const float btnW = std::floor(cardW * 0.68f);
    const float btnH = 42.f;
    const float gap = 10.f;
    const float btnX = std::floor(cardX + (cardW - btnW) * 0.5f);
    const float startY = std::floor(cardY + cardH - 22.f - (3.f * btnH) - (2.f * gap));

    m_primaryButton.setBounds(sf::FloatRect({btnX, startY}, {btnW, btnH}));
    m_secondaryButton.setBounds(sf::FloatRect({btnX, startY + (btnH + gap)}, {btnW, btnH}));
    m_tertiaryButton.setBounds(sf::FloatRect({btnX, startY + 2.f * (btnH + gap)}, {btnW, btnH}));
}

} // namespace chess::gui
