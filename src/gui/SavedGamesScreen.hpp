#pragma once

#include "gui/Button.hpp"
#include "storage/SavedGameData.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace chess::gui
{

enum class SavedGamesAction
{
    None,
    ContinueSelected,
    DeleteSelected,
    MainMenu
};

// Neutral grayscale browser for loading or deleting saved unfinished games
class SavedGamesScreen
{
public:
    static constexpr std::size_t ROWS_PER_PAGE = 4;

    SavedGamesScreen();

    void setSavedGames(std::vector<storage::SavedGameSummary> saves,
                       std::vector<std::string> warnings = {});
    void updateLayout(sf::Vector2u windowSize);

    void handleMouseMove(sf::Vector2f viewPos);
    void handleLeftPress(sf::Vector2f viewPos);
    SavedGamesAction handleLeftRelease(sf::Vector2f viewPos);
    bool handleEscape();

    void render(sf::RenderTarget& target, const sf::Font* font) const;

    const std::vector<storage::SavedGameSummary>& getSavedGames() const;
    const storage::SavedGameSummary* getSelectedSave() const;
    std::optional<std::size_t> getSelectedIndex() const;

    const Button& getContinueButton() const;
    const Button& getDeleteButton() const;
    const Button& getMainMenuButton() const;
    const sf::FloatRect& getRowBounds(std::size_t visibleIndex) const;

private:
    void refreshButtonStates();
    std::size_t getTotalPages() const;

    sf::FloatRect m_cardBounds{{0.f, 0.f}, {0.f, 0.f}};
    std::array<sf::FloatRect, ROWS_PER_PAGE> m_rowBounds{};

    std::vector<storage::SavedGameSummary> m_saves;
    std::vector<std::string> m_warnings;
    std::optional<std::size_t> m_selectedIndex;
    std::size_t m_page = 0;

    Button m_prevPageButton;
    Button m_nextPageButton;
    Button m_continueButton;
    Button m_deleteButton;
    Button m_mainMenuButton;
};

} // namespace chess::gui
