#pragma once

#include "gui/Button.hpp"
#include "storage/GameHistoryRecord.hpp"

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

enum class HistoryScreenAction
{
    None,
    ViewDetails,
    DeleteSelected,
    ClearAll,
    MainMenu
};

// Neutral grayscale browser for completed match history records
class GameHistoryScreen
{
public:
    static constexpr std::size_t ROWS_PER_PAGE = 4;

    GameHistoryScreen();

    void setRecords(std::vector<storage::GameHistoryRecord> records,
                    std::vector<std::string> warnings = {});
    void updateLayout(sf::Vector2u windowSize);

    void handleMouseMove(sf::Vector2f viewPos);
    void handleLeftPress(sf::Vector2f viewPos);
    HistoryScreenAction handleLeftRelease(sf::Vector2f viewPos);
    bool handleEscape();

    void render(sf::RenderTarget& target, const sf::Font* font) const;

    const std::vector<storage::GameHistoryRecord>& getRecords() const;
    const storage::GameHistoryRecord* getSelectedRecord() const;
    std::optional<std::size_t> getSelectedIndex() const;

    const Button& getDetailsButton() const;
    const Button& getDeleteButton() const;
    const Button& getClearAllButton() const;
    const Button& getMainMenuButton() const;
    const sf::FloatRect& getRowBounds(std::size_t visibleIndex) const;

private:
    void refreshButtonStates();
    std::size_t getTotalPages() const;

    sf::FloatRect m_cardBounds{{0.f, 0.f}, {0.f, 0.f}};
    std::array<sf::FloatRect, ROWS_PER_PAGE> m_rowBounds{};

    std::vector<storage::GameHistoryRecord> m_records;
    std::vector<std::string> m_warnings;
    std::optional<std::size_t> m_selectedIndex;
    std::size_t m_page = 0;

    Button m_prevPageButton;
    Button m_nextPageButton;
    Button m_detailsButton;
    Button m_deleteButton;
    Button m_clearAllButton;
    Button m_mainMenuButton;
};

} // namespace chess::gui
