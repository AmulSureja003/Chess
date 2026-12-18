#pragma once

#include "gui/Button.hpp"
#include "storage/GameHistoryRecord.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

namespace chess::gui
{

enum class HistoryDetailsAction
{
    None,
    DeleteRecord,
    BackToHistory,
    MainMenu
};

// Displays full metadata, scores, and paginated move history for a completed game
class GameHistoryDetailsScreen
{
public:
    static constexpr std::size_t MOVE_PAIRS_PER_PAGE = 14;

    GameHistoryDetailsScreen();

    void setRecord(storage::GameHistoryRecord record);
    void updateLayout(sf::Vector2u windowSize);

    void handleMouseMove(sf::Vector2f viewPos);
    void handleLeftPress(sf::Vector2f viewPos);
    HistoryDetailsAction handleLeftRelease(sf::Vector2f viewPos);
    bool handleEscape();

    void render(sf::RenderTarget& target, const sf::Font* font) const;

    const storage::GameHistoryRecord& getRecord() const;
    const Button& getDeleteButton() const;
    const Button& getBackButton() const;
    const Button& getMainMenuButton() const;

private:
    void refreshPageButtons();
    std::size_t getTotalMovePages() const;

    storage::GameHistoryRecord m_record;
    std::size_t m_movePage = 0;

    sf::FloatRect m_cardBounds{{0.f, 0.f}, {0.f, 0.f}};
    sf::FloatRect m_summaryBox{{0.f, 0.f}, {0.f, 0.f}};
    sf::FloatRect m_movesBox{{0.f, 0.f}, {0.f, 0.f}};

    Button m_prevMovesButton;
    Button m_nextMovesButton;
    Button m_deleteButton;
    Button m_backButton;
    Button m_mainMenuButton;
};

} // namespace chess::gui
