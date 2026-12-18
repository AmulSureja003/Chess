#pragma once

#include "gui/Button.hpp"
#include "input/InputHandler.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <string>

namespace chess::gui
{

enum class PlayerNameAction
{
    None,
    StartGame,
    Back
};

// Neutral-grayscale graphical dialog for entering and validating Multiplayer player names
class PlayerNameDialog
{
public:
    PlayerNameDialog();

    void reset();
    void updateLayout(sf::Vector2u windowSize);

    PlayerNameAction handleInputEvent(const input::InputEvent& ev, sf::Vector2f viewPos);
    void render(sf::RenderTarget& target, const sf::Font* font) const;

    std::string getPlayer1Name() const;
    std::string getPlayer2Name() const;
    const std::string& getRawPlayer1Text() const;
    const std::string& getRawPlayer2Text() const;
    const std::string& getValidationError() const;
    bool areNamesValid() const;

    int getFocusedFieldIndex() const;
    std::size_t getActiveCursorIndex() const;

    const sf::FloatRect& getCardBounds() const;
    const sf::FloatRect& getPlayer1FieldBounds() const;
    const sf::FloatRect& getPlayer2FieldBounds() const;
    const Button& getStartButton() const;
    const Button& getBackButton() const;

private:
    std::string& activeText();
    const std::string& activeText() const;
    std::size_t& activeCursor();
    std::size_t activeCursor() const;

    void focusField(int index);
    void refreshValidation();
    void insertCharacter(char ch);
    void eraseBeforeCursor();
    void eraseAtCursor();

    int m_focusedField = 0; // 0 = Player 1, 1 = Player 2
    std::string m_player1Text;
    std::string m_player2Text;
    std::size_t m_player1Cursor = 0;
    std::size_t m_player2Cursor = 0;
    std::string m_validationError;
    bool m_namesValid = false;

    sf::FloatRect m_cardBounds{{0.f, 0.f}, {0.f, 0.f}};
    sf::FloatRect m_player1FieldBounds{{0.f, 0.f}, {0.f, 0.f}};
    sf::FloatRect m_player2FieldBounds{{0.f, 0.f}, {0.f, 0.f}};

    Button m_startButton;
    Button m_backButton;
};

} // namespace chess::gui
