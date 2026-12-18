#include "gui/PlayerNameDialog.hpp"
#include "game/Player.hpp"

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
const sf::Color LABEL_COLOR(222, 222, 222);
const sf::Color FIELD_BG(34, 34, 34);
const sf::Color FIELD_FOCUSED_BORDER(226, 226, 226);
const sf::Color FIELD_UNFOCUSED_BORDER(92, 92, 92);
const sf::Color INPUT_TEXT_COLOR(240, 240, 240);
const sf::Color PLACEHOLDER_COLOR(128, 128, 128);
const sf::Color COUNTER_COLOR(158, 158, 158);
const sf::Color ERROR_TEXT_COLOR(224, 224, 224);
const sf::Color CARET_COLOR(238, 238, 238);

} // namespace

PlayerNameDialog::PlayerNameDialog()
    : m_startButton({}, "Start Game")
    , m_backButton({}, "Back")
{
    reset();
}

void PlayerNameDialog::reset()
{
    m_focusedField = 0;
    m_player1Text.clear();
    m_player2Text.clear();
    m_player1Cursor = 0;
    m_player2Cursor = 0;
    m_startButton.resetInteraction();
    m_backButton.resetInteraction();
    refreshValidation();
}

void PlayerNameDialog::updateLayout(sf::Vector2u windowSize)
{
    if (windowSize.x == 0u || windowSize.y == 0u)
    {
        return;
    }

    const float w = static_cast<float>(windowSize.x);
    const float h = static_cast<float>(windowSize.y);

    const float cardW = std::clamp(w * 0.56f, 440.f, 580.f);
    const float cardH = std::clamp(h * 0.72f, 400.f, 500.f);
    const float cardX = std::floor((w - cardW) * 0.5f);
    const float cardY = std::floor((h - cardH) * 0.5f);
    m_cardBounds = sf::FloatRect({cardX, cardY}, {cardW, cardH});

    const float pad = 32.f;
    const float fieldW = cardW - (2.f * pad);
    const float fieldH = std::clamp(cardH * 0.10f, 38.f, 46.f);
    const float fieldX = cardX + pad;

    const float field1Y = std::floor(cardY + cardH * 0.31f);
    const float field2Y = std::floor(field1Y + fieldH + cardH * 0.135f);

    m_player1FieldBounds = sf::FloatRect({fieldX, field1Y}, {fieldW, fieldH});
    m_player2FieldBounds = sf::FloatRect({fieldX, field2Y}, {fieldW, fieldH});

    const float btnGap = 14.f;
    const float btnW = std::floor((fieldW - btnGap) * 0.5f);
    const float btnH = std::clamp(cardH * 0.10f, 38.f, 46.f);
    const float btnY = std::floor(cardY + cardH - 28.f - btnH);

    m_startButton.setBounds(sf::FloatRect({fieldX, btnY}, {btnW, btnH}));
    m_backButton.setBounds(sf::FloatRect({fieldX + btnW + btnGap, btnY}, {btnW, btnH}));
}

PlayerNameAction PlayerNameDialog::handleInputEvent(const input::InputEvent& ev,
                                                    sf::Vector2f viewPos)
{
    switch (ev.type)
    {
    case input::InputEventType::MouseMoved:
        m_startButton.handleMouseMove(viewPos);
        m_backButton.handleMouseMove(viewPos);
        break;
    case input::InputEventType::LeftPressed:
        if (m_player1FieldBounds.contains(viewPos))
        {
            focusField(0);
        }
        else if (m_player2FieldBounds.contains(viewPos))
        {
            focusField(1);
        }
        m_startButton.handleLeftPress(viewPos);
        m_backButton.handleLeftPress(viewPos);
        break;
    case input::InputEventType::LeftReleased:
        if (m_startButton.handleLeftRelease(viewPos) && m_namesValid)
        {
            return PlayerNameAction::StartGame;
        }
        if (m_backButton.handleLeftRelease(viewPos))
        {
            return PlayerNameAction::Back;
        }
        break;
    case input::InputEventType::RightPressed:
        break;
    case input::InputEventType::EscapePressed:
        return PlayerNameAction::Back;
    case input::InputEventType::TextEntered:
        insertCharacter(ev.textChar);
        break;
    case input::InputEventType::BackspacePressed:
        eraseBeforeCursor();
        break;
    case input::InputEventType::DeletePressed:
        eraseAtCursor();
        break;
    case input::InputEventType::TabPressed:
        focusField((m_focusedField == 0) ? 1 : 0);
        break;
    case input::InputEventType::UpArrowPressed:
        focusField(0);
        break;
    case input::InputEventType::DownArrowPressed:
        focusField(1);
        break;
    case input::InputEventType::LeftArrowPressed:
        if (activeCursor() > 0)
        {
            --activeCursor();
        }
        break;
    case input::InputEventType::RightArrowPressed:
        if (activeCursor() < activeText().size())
        {
            ++activeCursor();
        }
        break;
    case input::InputEventType::HomePressed:
        activeCursor() = 0;
        break;
    case input::InputEventType::EndPressed:
        activeCursor() = activeText().size();
        break;
    case input::InputEventType::EnterPressed:
        if (m_focusedField == 0 && Player::normalizeName(m_player2Text).empty())
        {
            focusField(1);
        }
        else if (m_namesValid)
        {
            return PlayerNameAction::StartGame;
        }
        break;
    }

    return PlayerNameAction::None;
}

void PlayerNameDialog::render(sf::RenderTarget& target, const sf::Font* font) const
{
    sf::RectangleShape card(m_cardBounds.size);
    card.setPosition(m_cardBounds.position);
    card.setFillColor(CARD_FILL);
    card.setOutlineColor(CARD_BORDER);
    card.setOutlineThickness(2.f);
    target.draw(card);

    auto drawInputField = [&](const sf::FloatRect& bounds,
                              const std::string& label,
                              const std::string& textValue,
                              std::size_t cursorPos,
                              bool focused,
                              const std::string& placeholder)
    {
        sf::RectangleShape box(bounds.size);
        box.setPosition(bounds.position);
        box.setFillColor(FIELD_BG);
        box.setOutlineColor(focused ? FIELD_FOCUSED_BORDER : FIELD_UNFOCUSED_BORDER);
        box.setOutlineThickness(focused ? 2.f : 1.2f);
        target.draw(box);

        if (font == nullptr)
        {
            return;
        }

        const unsigned int labelSize = 14u;
        sf::Text labelText(*font, label, labelSize);
        labelText.setFillColor(LABEL_COLOR);
        labelText.setPosition({bounds.position.x, bounds.position.y - 24.f});
        target.draw(labelText);

        const std::string countLabel =
            std::to_string(textValue.size()) + "/" + std::to_string(Player::MAX_NAME_LENGTH);
        sf::Text countText(*font, countLabel, 12u);
        countText.setFillColor(COUNTER_COLOR);
        const sf::FloatRect countBounds = countText.getLocalBounds();
        countText.setPosition({bounds.position.x + bounds.size.x - countBounds.size.x -
                                   countBounds.position.x - 2.f,
                               bounds.position.y - 22.f});
        target.draw(countText);

        const unsigned int inputSize =
            static_cast<unsigned int>(std::clamp(bounds.size.y * 0.40f, 14.f, 18.f));
        const float textX = bounds.position.x + 12.f;
        const float textY =
            bounds.position.y + std::floor((bounds.size.y - static_cast<float>(inputSize)) * 0.42f);

        if (textValue.empty() && !focused)
        {
            sf::Text hint(*font, placeholder, inputSize);
            hint.setFillColor(PLACEHOLDER_COLOR);
            hint.setPosition({textX, textY});
            target.draw(hint);
            return;
        }

        sf::Text renderedText(*font, textValue, inputSize);
        renderedText.setFillColor(INPUT_TEXT_COLOR);
        renderedText.setPosition({textX, textY});
        target.draw(renderedText);

        if (focused)
        {
            const std::size_t clampedCursor = std::min(cursorPos, textValue.size());
            const sf::Vector2f caretPos = renderedText.findCharacterPos(clampedCursor);
            const float caretH = static_cast<float>(inputSize) + 4.f;
            const float maxCaretX = bounds.position.x + bounds.size.x - 8.f;

            sf::RectangleShape caret({1.8f, caretH});
            caret.setFillColor(CARET_COLOR);
            caret.setPosition({std::min(caretPos.x, maxCaretX),
                               bounds.position.y + (bounds.size.y - caretH) * 0.5f});
            target.draw(caret);
        }
    };

    if (font != nullptr)
    {
        const unsigned int titleSize =
            static_cast<unsigned int>(std::clamp(m_cardBounds.size.y * 0.068f, 22.f, 30.f));
        sf::Text title(*font, "PLAYER NAMES", titleSize);
        title.setFillColor(TITLE_COLOR);
        title.setOrigin(title.getLocalBounds().getCenter());
        title.setPosition({m_cardBounds.getCenter().x,
                           m_cardBounds.position.y + m_cardBounds.size.y * 0.105f});
        target.draw(title);

        sf::Text subtitle(*font,
                          "Player 1 uses White pieces (moves first)  |  Player 2 uses Black",
                          13u);
        subtitle.setFillColor(SUBTITLE_COLOR);
        subtitle.setOrigin(subtitle.getLocalBounds().getCenter());
        subtitle.setPosition({m_cardBounds.getCenter().x,
                              m_cardBounds.position.y + m_cardBounds.size.y * 0.185f});
        target.draw(subtitle);
    }

    drawInputField(m_player1FieldBounds,
                   "Player 1 Name (White)",
                   m_player1Text,
                   m_player1Cursor,
                   m_focusedField == 0,
                   "Enter Player 1 name...");
    drawInputField(m_player2FieldBounds,
                   "Player 2 Name (Black)",
                   m_player2Text,
                   m_player2Cursor,
                   m_focusedField == 1,
                   "Enter Player 2 name...");

    if (font != nullptr && !m_validationError.empty())
    {
        sf::Text errorText(*font, m_validationError, 13u);
        errorText.setFillColor(ERROR_TEXT_COLOR);
        errorText.setPosition({m_player2FieldBounds.position.x,
                               m_player2FieldBounds.position.y + m_player2FieldBounds.size.y + 16.f});
        target.draw(errorText);
    }

    m_startButton.render(target, font);
    m_backButton.render(target, font);
}

std::string PlayerNameDialog::getPlayer1Name() const
{
    return Player::normalizeName(m_player1Text);
}

std::string PlayerNameDialog::getPlayer2Name() const
{
    return Player::normalizeName(m_player2Text);
}

const std::string& PlayerNameDialog::getRawPlayer1Text() const
{
    return m_player1Text;
}

const std::string& PlayerNameDialog::getRawPlayer2Text() const
{
    return m_player2Text;
}

const std::string& PlayerNameDialog::getValidationError() const
{
    return m_validationError;
}

bool PlayerNameDialog::areNamesValid() const
{
    return m_namesValid;
}

int PlayerNameDialog::getFocusedFieldIndex() const
{
    return m_focusedField;
}

std::size_t PlayerNameDialog::getActiveCursorIndex() const
{
    return activeCursor();
}

const sf::FloatRect& PlayerNameDialog::getCardBounds() const
{
    return m_cardBounds;
}

const sf::FloatRect& PlayerNameDialog::getPlayer1FieldBounds() const
{
    return m_player1FieldBounds;
}

const sf::FloatRect& PlayerNameDialog::getPlayer2FieldBounds() const
{
    return m_player2FieldBounds;
}

const Button& PlayerNameDialog::getStartButton() const
{
    return m_startButton;
}

const Button& PlayerNameDialog::getBackButton() const
{
    return m_backButton;
}

std::string& PlayerNameDialog::activeText()
{
    return (m_focusedField == 0) ? m_player1Text : m_player2Text;
}

const std::string& PlayerNameDialog::activeText() const
{
    return (m_focusedField == 0) ? m_player1Text : m_player2Text;
}

std::size_t& PlayerNameDialog::activeCursor()
{
    return (m_focusedField == 0) ? m_player1Cursor : m_player2Cursor;
}

std::size_t PlayerNameDialog::activeCursor() const
{
    return (m_focusedField == 0) ? m_player1Cursor : m_player2Cursor;
}

void PlayerNameDialog::focusField(int index)
{
    m_focusedField = (index == 1) ? 1 : 0;
    activeCursor() = std::min(activeCursor(), activeText().size());
}

void PlayerNameDialog::refreshValidation()
{
    m_namesValid = Player::validateMultiplayerNames(m_player1Text, m_player2Text, m_validationError);
    m_startButton.setEnabled(m_namesValid);
}

void PlayerNameDialog::insertCharacter(char ch)
{
    if (ch < 32 || ch > 126)
    {
        return;
    }

    std::string& text = activeText();
    if (text.size() >= Player::MAX_NAME_LENGTH)
    {
        return;
    }

    std::size_t& cursor = activeCursor();
    cursor = std::min(cursor, text.size());
    text.insert(cursor, 1, ch);
    ++cursor;
    refreshValidation();
}

void PlayerNameDialog::eraseBeforeCursor()
{
    std::string& text = activeText();
    std::size_t& cursor = activeCursor();
    if (cursor == 0 || text.empty())
    {
        return;
    }

    cursor = std::min(cursor, text.size());
    text.erase(cursor - 1, 1);
    --cursor;
    refreshValidation();
}

void PlayerNameDialog::eraseAtCursor()
{
    std::string& text = activeText();
    std::size_t& cursor = activeCursor();
    if (cursor >= text.size())
    {
        return;
    }

    text.erase(cursor, 1);
    refreshValidation();
}

} // namespace chess::gui
