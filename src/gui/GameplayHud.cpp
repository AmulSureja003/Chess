#include "gui/GameplayHud.hpp"
#include "gui/Renderer.hpp"
#include "gui/UiHelpers.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>

#include <algorithm>
#include <cmath>

namespace chess::gui
{

namespace
{

const sf::Color CARD_FILL(42, 42, 42);
const sf::Color INACTIVE_CARD_BORDER(86, 86, 86);
const sf::Color ACTIVE_CARD_BORDER(226, 226, 226);
const sf::Color PRIMARY_TEXT_COLOR(238, 238, 238);
const sf::Color SECONDARY_TEXT_COLOR(186, 186, 186);
const sf::Color ACTIVE_DOT_COLOR(232, 232, 232);
const sf::Color CAPTURE_TRAY_BG(35, 35, 35);

std::string drawReasonText(DrawReason reason)
{
    switch (reason)
    {
    case DrawReason::Stalemate:
        return "Stalemate";
    case DrawReason::DeadPosition:
        return "Dead Position";
    case DrawReason::ThreefoldRepetition:
        return "3-Fold Repetition";
    case DrawReason::FivefoldRepetition:
        return "5-Fold Repetition";
    case DrawReason::FiftyMoveRule:
        return "50-Move Rule";
    case DrawReason::SeventyFiveMoveRule:
        return "75-Move Rule";
    case DrawReason::None:
        return "Draw";
    }
    return "Draw";
}

} // namespace

GameplayHud::GameplayHud()
    : m_claimDrawButton({}, "Claim Draw")
    , m_saveButton({}, "Save Game")
    , m_restartButton({}, "Restart Game")
    , m_mainMenuButton({}, "Main Menu")
{
    m_claimDrawButton.setEnabled(false);
}

void GameplayHud::updateLayout(const sf::FloatRect& sidebarBounds)
{
    m_bounds = sidebarBounds;
    const float pad = 12.f;
    const float innerX = sidebarBounds.position.x + pad;
    const float innerY = sidebarBounds.position.y + pad;
    const float innerW = std::max(80.f, sidebarBounds.size.x - (2.f * pad));
    const float innerH = std::max(80.f, sidebarBounds.size.y - (2.f * pad));

    if (sidebarBounds.size.y >= sidebarBounds.size.x * 1.05f)
    {
        // Standard vertical sidebar (landscape window): Status + P2 + P1 + 4 buttons
        const float gap = 10.f;
        const float statusH = std::clamp(innerH * 0.17f, 78.f, 110.f);
        const float btnH = std::clamp(innerH * 0.058f, 30.f, 40.f);
        const float btnGap = 7.f;
        const float buttonsTotalH = (4.f * btnH) + (3.f * btnGap);

        const float remainingForPlayers =
            std::max(110.f, innerH - statusH - buttonsTotalH - (3.f * gap));
        const float playerCardH = std::floor((remainingForPlayers - gap) * 0.5f);

        m_statusCard = sf::FloatRect({innerX, innerY}, {innerW, statusH});

        const float p2Y = innerY + statusH + gap;
        m_player2Card = sf::FloatRect({innerX, p2Y}, {innerW, playerCardH});

        const float p1Y = p2Y + playerCardH + gap;
        m_player1Card = sf::FloatRect({innerX, p1Y}, {innerW, playerCardH});

        const float btnStartY = innerY + innerH - buttonsTotalH;
        m_claimDrawButton.setBounds(sf::FloatRect({innerX, btnStartY}, {innerW, btnH}));
        m_saveButton.setBounds(
            sf::FloatRect({innerX, btnStartY + (btnH + btnGap)}, {innerW, btnH}));
        m_restartButton.setBounds(
            sf::FloatRect({innerX, btnStartY + 2.f * (btnH + btnGap)}, {innerW, btnH}));
        m_mainMenuButton.setBounds(
            sf::FloatRect({innerX, btnStartY + 3.f * (btnH + btnGap)}, {innerW, btnH}));
    }
    else
    {
        // Compact horizontal bottom strip (portrait/narrow window)
        const float gap = 10.f;
        const float statusH = std::clamp(innerH * 0.28f, 52.f, 70.f);
        const float btnW = std::clamp(innerW * 0.24f, 110.f, 165.f);
        const float leftW = std::max(140.f, innerW - btnW - gap);

        m_statusCard = sf::FloatRect({innerX, innerY}, {leftW, statusH});

        const float cardsY = innerY + statusH + gap;
        const float cardsH = std::max(60.f, innerH - statusH - gap);
        const float halfW = std::floor((leftW - gap) * 0.5f);

        m_player1Card = sf::FloatRect({innerX, cardsY}, {halfW, cardsH});
        m_player2Card = sf::FloatRect({innerX + halfW + gap, cardsY}, {halfW, cardsH});

        const float btnX = innerX + leftW + gap;
        const float btnGap = 6.f;
        const float btnH = std::floor(std::max(24.f, (innerH - (3.f * btnGap)) / 4.f));

        m_claimDrawButton.setBounds(sf::FloatRect({btnX, innerY}, {btnW, btnH}));
        m_saveButton.setBounds(
            sf::FloatRect({btnX, innerY + (btnH + btnGap)}, {btnW, btnH}));
        m_restartButton.setBounds(
            sf::FloatRect({btnX, innerY + 2.f * (btnH + btnGap)}, {btnW, btnH}));
        m_mainMenuButton.setBounds(
            sf::FloatRect({btnX, innerY + 3.f * (btnH + btnGap)}, {btnW, btnH}));
    }
}

void GameplayHud::syncWithGame(const Game& game)
{
    m_computerThinking = game.isComputerTurn();
    const bool claimAvailable =
        !m_computerThinking &&
        (game.canClaimThreefoldRepetition() || game.canClaimFiftyMoveRule());
    m_claimDrawVisible = claimAvailable;
    m_claimDrawButton.setEnabled(claimAvailable);
    m_saveButton.setEnabled(game.canSaveGame());
}

void GameplayHud::setComputerThinking(bool thinking)
{
    m_computerThinking = thinking;
}

void GameplayHud::handleMouseMove(sf::Vector2f viewPos)
{
    if (m_claimDrawVisible)
    {
        m_claimDrawButton.handleMouseMove(viewPos);
    }
    m_saveButton.handleMouseMove(viewPos);
    m_restartButton.handleMouseMove(viewPos);
    m_mainMenuButton.handleMouseMove(viewPos);
}

void GameplayHud::handleLeftPress(sf::Vector2f viewPos)
{
    if (m_claimDrawVisible)
    {
        m_claimDrawButton.handleLeftPress(viewPos);
    }
    m_saveButton.handleLeftPress(viewPos);
    m_restartButton.handleLeftPress(viewPos);
    m_mainMenuButton.handleLeftPress(viewPos);
}

HudAction GameplayHud::handleLeftRelease(sf::Vector2f viewPos)
{
    if (m_claimDrawVisible && m_claimDrawButton.handleLeftRelease(viewPos))
    {
        return HudAction::ClaimDraw;
    }
    if (m_saveButton.handleLeftRelease(viewPos))
    {
        return HudAction::SaveGame;
    }
    if (m_restartButton.handleLeftRelease(viewPos))
    {
        return HudAction::RestartGame;
    }
    if (m_mainMenuButton.handleLeftRelease(viewPos))
    {
        return HudAction::MainMenu;
    }
    return HudAction::None;
}

void GameplayHud::render(sf::RenderTarget& target,
                         const resources::ResourceManager& resources,
                         const Game& game) const
{
    const sf::Font* font = resources.getFont("ui_bold");

    // Status & match metadata card
    sf::RectangleShape statusBox(m_statusCard.size);
    statusBox.setPosition(m_statusCard.position);
    statusBox.setFillColor(CARD_FILL);
    statusBox.setOutlineColor(INACTIVE_CARD_BORDER);
    statusBox.setOutlineThickness(1.5f);
    target.draw(statusBox);

    if (font != nullptr)
    {
        const unsigned int lineSize =
            static_cast<unsigned int>(std::clamp(m_statusCard.size.y * 0.165f, 11.f, 15.f));
        const float leftX = m_statusCard.position.x + 12.f;

        const std::string headerLine =
            (game.isSinglePlayer() && game.getDifficulty().has_value())
                ? ("Single Player  |  " + difficultyLabel(*game.getDifficulty()))
                : "Multiplayer";
        sf::Text modeText(*font, headerLine, lineSize);
        modeText.setFillColor(SECONDARY_TEXT_COLOR);
        modeText.setPosition({leftX, m_statusCard.position.y + m_statusCard.size.y * 0.12f});
        target.draw(modeText);

        std::string turnLine;
        if (game.isGameOver())
        {
            turnLine = "Match Finished";
        }
        else if (m_computerThinking || game.isComputerTurn())
        {
            turnLine = "Turn: Computer (Black)";
        }
        else
        {
            turnLine = "Turn: " + game.getActivePlayer().getDisplayName(game.getGameMode()) +
                       (game.getCurrentTurn() == PieceColor::White ? " (White)" : " (Black)");
        }
        sf::Text turnText(*font, turnLine, lineSize);
        turnText.setFillColor(PRIMARY_TEXT_COLOR);
        fitTextToWidth(turnText, m_statusCard.size.x - 24.f, 10u);
        turnText.setPosition({leftX, m_statusCard.position.y + m_statusCard.size.y * 0.40f});
        target.draw(turnText);

        sf::Text statusText(*font, statusLabel(game, m_computerThinking), lineSize);
        statusText.setFillColor(PRIMARY_TEXT_COLOR);
        fitTextToWidth(statusText, m_statusCard.size.x - 24.f, 10u);
        statusText.setPosition({leftX, m_statusCard.position.y + m_statusCard.size.y * 0.68f});
        target.draw(statusText);
    }

    const bool whiteActive = !game.isGameOver() && game.getCurrentTurn() == PieceColor::White;
    const bool blackActive = !game.isGameOver() && game.getCurrentTurn() == PieceColor::Black;

    drawPlayerCard(target,
                   resources,
                   m_player2Card,
                   game.getPlayer2(),
                   game.getGameMode(),
                   blackActive,
                   font);
    drawPlayerCard(target,
                   resources,
                   m_player1Card,
                   game.getPlayer1(),
                   game.getGameMode(),
                   whiteActive,
                   font);

    if (m_claimDrawVisible)
    {
        m_claimDrawButton.render(target, font);
    }
    m_saveButton.render(target, font);
    m_restartButton.render(target, font);
    m_mainMenuButton.render(target, font);
}

std::string GameplayHud::difficultyLabel(Difficulty difficulty)
{
    switch (difficulty)
    {
    case Difficulty::Easy:
        return "Easy";
    case Difficulty::Medium:
        return "Medium";
    case Difficulty::Expert:
        return "Expert";
    }
    return "Medium";
}

std::string GameplayHud::statusLabel(const Game& game, bool computerThinking)
{
    if (!game.isGameOver() && (computerThinking || game.isComputerTurn()))
    {
        return "Computer is thinking...";
    }

    switch (game.getStatus())
    {
    case GameStatus::InProgress:
        return "Status: In Progress";
    case GameStatus::Check:
        return "Check - " + game.getPlayerDisplayName(game.getCurrentTurn()) + "!";
    case GameStatus::Checkmate:
    {
        const PieceColor winColor = game.getWinner().value_or(PieceColor::White);
        return "Checkmate - " + game.getPlayerDisplayName(winColor) + " Wins";
    }
    case GameStatus::Stalemate:
        return "Draw - Stalemate";
    case GameStatus::Draw:
        return "Draw - " + drawReasonText(game.getDrawReason());
    }
    return "Status: In Progress";
}

const sf::FloatRect& GameplayHud::getStatusCardBounds() const
{
    return m_statusCard;
}

const sf::FloatRect& GameplayHud::getPlayer1CardBounds() const
{
    return m_player1Card;
}

const sf::FloatRect& GameplayHud::getPlayer2CardBounds() const
{
    return m_player2Card;
}

const Button& GameplayHud::getSaveButton() const
{
    return m_saveButton;
}

const Button& GameplayHud::getRestartButton() const
{
    return m_restartButton;
}

const Button& GameplayHud::getMainMenuButton() const
{
    return m_mainMenuButton;
}

const Button& GameplayHud::getClaimDrawButton() const
{
    return m_claimDrawButton;
}

bool GameplayHud::isClaimDrawVisible() const
{
    return m_claimDrawVisible;
}

void GameplayHud::drawPlayerCard(sf::RenderTarget& target,
                                 const resources::ResourceManager& resources,
                                 const sf::FloatRect& cardBounds,
                                 const Player& player,
                                 GameMode mode,
                                 bool isActiveTurn,
                                 const sf::Font* font) const
{
    sf::RectangleShape card(cardBounds.size);
    card.setPosition(cardBounds.position);
    card.setFillColor(CARD_FILL);
    card.setOutlineColor(isActiveTurn ? ACTIVE_CARD_BORDER : INACTIVE_CARD_BORDER);
    card.setOutlineThickness(isActiveTurn ? 2.5f : 1.5f);
    target.draw(card);

    const float pad = 10.f;
    const float headerH = std::clamp(cardBounds.size.y * 0.24f, 22.f, 30.f);

    if (isActiveTurn)
    {
        sf::CircleShape activeDot(4.5f);
        activeDot.setOrigin({4.5f, 4.5f});
        activeDot.setFillColor(ACTIVE_DOT_COLOR);
        activeDot.setPosition({cardBounds.position.x + pad + 5.f,
                               cardBounds.position.y + pad + headerH * 0.5f});
        target.draw(activeDot);
    }

    if (font != nullptr)
    {
        const unsigned int textSize =
            static_cast<unsigned int>(std::clamp(headerH * 0.56f, 12.f, 16.f));
        const std::string colorTag =
            (player.getColor() == PieceColor::White) ? " (White)" : " (Black)";

        sf::Text scoreText(*font, "Score: " + std::to_string(player.getScore()), textSize);
        scoreText.setFillColor(PRIMARY_TEXT_COLOR);
        const sf::FloatRect scoreBounds = scoreText.getLocalBounds();
        scoreText.setPosition({cardBounds.position.x + cardBounds.size.x - pad -
                                   scoreBounds.size.x - scoreBounds.position.x,
                               cardBounds.position.y + pad});

        const float activeOffset = isActiveTurn ? 16.f : 0.f;
        const float maxNameW =
            std::max(40.f, cardBounds.size.x - (2.f * pad) - activeOffset - scoreBounds.size.x - 10.f);
        sf::Text nameText(*font, player.getDisplayName(mode) + colorTag, textSize);
        nameText.setFillColor(isActiveTurn ? PRIMARY_TEXT_COLOR : SECONDARY_TEXT_COLOR);
        fitTextToWidth(nameText, maxNameW, 9u);
        nameText.setPosition({cardBounds.position.x + pad + activeOffset,
                              cardBounds.position.y + pad});
        target.draw(nameText);
        target.draw(scoreText);
    }

    // Captured pieces tray inside remaining card area
    const float trayTop = cardBounds.position.y + pad + headerH + 6.f;
    const float trayH = std::max(24.f, (cardBounds.position.y + cardBounds.size.y - pad) - trayTop);
    const float trayW = std::max(24.f, cardBounds.size.x - (2.f * pad));

    sf::RectangleShape tray({trayW, trayH});
    tray.setPosition({cardBounds.position.x + pad, trayTop});
    tray.setFillColor(CAPTURE_TRAY_BG);
    target.draw(tray);

    const auto& captured = player.getCapturedPieces();
    if (captured.empty())
    {
        return;
    }

    const PieceColor capturedColor = oppositeColor(player.getColor());
    const float iconSize = std::clamp(std::min(trayW / 8.5f, trayH * 0.44f), 16.f, 26.f);
    const float iconSpacing = 3.f;
    const float step = iconSize + iconSpacing;
    const int cols = std::max(1, static_cast<int>(std::floor((trayW - 8.f) / step)));

    for (std::size_t i = 0; i < captured.size(); ++i)
    {
        const int col = static_cast<int>(i) % cols;
        const int row = static_cast<int>(i) / cols;
        const float cx = cardBounds.position.x + pad + 6.f + (static_cast<float>(col) * step) + (iconSize * 0.5f);
        const float cy = trayTop + 6.f + (static_cast<float>(row) * step) + (iconSize * 0.5f);

        if (cy + iconSize * 0.5f > trayTop + trayH)
        {
            break;
        }

        const std::string key = Renderer::getTextureKey(captured[i], capturedColor);
        if (const sf::Texture* tex = resources.getTexture(key))
        {
            Renderer::drawScaledTexture(target, *tex, {cx, cy}, iconSize);
        }
    }
}

} // namespace chess::gui
