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

const sf::Color CARD_FILL(48, 48, 48);
const sf::Color CARD_BORDER(96, 96, 96);
const sf::Color TITLE_COLOR(240, 240, 240);
const sf::Color SUBTITLE_COLOR(176, 176, 176);
const sf::Color ROW_FILL(39, 39, 39);
const sf::Color ROW_SELECTED_FILL(58, 58, 58);
const sf::Color ROW_BORDER(86, 86, 86);
const sf::Color ROW_SELECTED_BORDER(226, 226, 226);

} // namespace

std::string gameModeDisplayName(GameMode mode)
{
    return (mode == GameMode::SinglePlayer) ? "Player vs Computer" : "Player 1 vs Player 2";
}

std::string difficultyDisplayName(Difficulty difficulty)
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

std::string drawReasonDisplayName(DrawReason reason)
{
    switch (reason)
    {
    case DrawReason::Stalemate:
        return "Stalemate";
    case DrawReason::DeadPosition:
        return "Dead Position";
    case DrawReason::ThreefoldRepetition:
        return "Threefold Repetition";
    case DrawReason::FivefoldRepetition:
        return "Fivefold Repetition";
    case DrawReason::FiftyMoveRule:
        return "Fifty-Move Rule";
    case DrawReason::SeventyFiveMoveRule:
        return "Seventy-Five-Move Rule";
    case DrawReason::None:
        return "None";
    }
    return "Draw";
}

std::string outcomeDisplayName(storage::MatchOutcome outcome,
                               GameStatus finalStatus,
                               GameMode mode,
                               const std::string& player1Name,
                               const std::string& player2Name)
{
    if (finalStatus == GameStatus::Checkmate)
    {
        if (mode == GameMode::SinglePlayer)
        {
            return (outcome == storage::MatchOutcome::WhiteWins) ? "Player Wins"
                                                                 : "Computer Wins";
        }
        const std::string& p1 = player1Name.empty() ? std::string("Player 1") : player1Name;
        const std::string& p2 = player2Name.empty() ? std::string("Player 2") : player2Name;
        return (outcome == storage::MatchOutcome::WhiteWins) ? (p1 + " Wins") : (p2 + " Wins");
    }
    return "Draw";
}

void fitTextToWidth(sf::Text& text, float maxWidth, unsigned int minSize)
{
    unsigned int size = text.getCharacterSize();
    while (size > minSize && text.getLocalBounds().size.x > maxWidth)
    {
        --size;
        text.setCharacterSize(size);
    }
}

sf::FloatRect computeScreenCardBounds(sf::Vector2u windowSize)
{
    const float w = static_cast<float>(windowSize.x);
    const float h = static_cast<float>(windowSize.y);
    const float cardW = std::clamp(w * 0.88f, 680.f, 960.f);
    const float cardH = std::clamp(h * 0.88f, 500.f, 660.f);
    const float cardX = std::floor((w - cardW) * 0.5f);
    const float cardY = std::floor((h - cardH) * 0.5f);
    return sf::FloatRect({cardX, cardY}, {cardW, cardH});
}

void drawScreenCardFrame(sf::RenderTarget& target,
                         const sf::FloatRect& cardBounds,
                         const sf::Font* font,
                         const std::string& title,
                         const std::string& subtitle)
{
    sf::RectangleShape card(cardBounds.size);
    card.setPosition(cardBounds.position);
    card.setFillColor(CARD_FILL);
    card.setOutlineColor(CARD_BORDER);
    card.setOutlineThickness(2.f);
    target.draw(card);

    if (font == nullptr)
    {
        return;
    }

    const unsigned int titleSize =
        static_cast<unsigned int>(std::clamp(cardBounds.size.y * 0.048f, 22.f, 30.f));
    const unsigned int subSize =
        static_cast<unsigned int>(std::clamp(cardBounds.size.y * 0.025f, 12.f, 15.f));

    sf::Text titleText(*font, title, titleSize);
    titleText.setFillColor(TITLE_COLOR);
    titleText.setPosition({cardBounds.position.x + 24.f, cardBounds.position.y + 18.f});
    target.draw(titleText);

    if (!subtitle.empty())
    {
        sf::Text subText(*font, subtitle, subSize);
        subText.setFillColor(SUBTITLE_COLOR);
        subText.setPosition({cardBounds.position.x + 24.f, cardBounds.position.y + 52.f});
        target.draw(subText);
    }
}

void drawSelectableRowBox(sf::RenderTarget& target,
                          const sf::FloatRect& rowBounds,
                          bool selected)
{
    sf::RectangleShape box(rowBounds.size);
    box.setPosition(rowBounds.position);
    box.setFillColor(selected ? ROW_SELECTED_FILL : ROW_FILL);
    box.setOutlineColor(selected ? ROW_SELECTED_BORDER : ROW_BORDER);
    box.setOutlineThickness(selected ? 2.f : 1.2f);
    target.draw(box);
}

} // namespace chess::gui
