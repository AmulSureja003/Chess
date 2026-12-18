#include "gui/GameHistoryScreen.hpp"
#include "gui/UiHelpers.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Text.hpp>

#include <algorithm>
#include <cmath>

namespace chess::gui
{

namespace
{

const sf::Color PRIMARY_TEXT(236, 236, 236);
const sf::Color SECONDARY_TEXT(182, 182, 182);

std::string formatReasonBadge(const storage::GameHistoryRecord& rec)
{
    if (rec.finalStatus == GameStatus::Checkmate)
    {
        return "Checkmate";
    }
    if (rec.finalStatus == GameStatus::Stalemate)
    {
        return "Stalemate";
    }
    return drawReasonDisplayName(rec.drawReason);
}

} // namespace

GameHistoryScreen::GameHistoryScreen()
    : m_prevPageButton({}, "Prev")
    , m_nextPageButton({}, "Next")
    , m_detailsButton({}, "View Details")
    , m_deleteButton({}, "Delete Record")
    , m_clearAllButton({}, "Clear All")
    , m_mainMenuButton({}, "Main Menu")
{
    refreshButtonStates();
}

void GameHistoryScreen::setRecords(std::vector<storage::GameHistoryRecord> records,
                                   std::vector<std::string> warnings)
{
    m_records = std::move(records);
    m_warnings = std::move(warnings);
    m_page = 0;
    if (!m_records.empty())
    {
        m_selectedIndex = 0;
    }
    else
    {
        m_selectedIndex.reset();
    }
    refreshButtonStates();
}

void GameHistoryScreen::updateLayout(sf::Vector2u windowSize)
{
    if (windowSize.x == 0u || windowSize.y == 0u)
    {
        return;
    }

    m_cardBounds = computeScreenCardBounds(windowSize);
    const float pad = 24.f;
    const float innerW = m_cardBounds.size.x - (2.f * pad);
    const float listTop = m_cardBounds.position.y + 84.f;
    const float footerH = 44.f;
    const float pageBarH = 34.f;
    const float bottomPad = 20.f;
    const float footerY = m_cardBounds.position.y + m_cardBounds.size.y - bottomPad - footerH;
    const float pageY = footerY - 12.f - pageBarH;

    const float listAvailH = std::max(160.f, pageY - 14.f - listTop);
    const float rowGap = 10.f;
    const float rowH = std::floor(
        (listAvailH - (static_cast<float>(ROWS_PER_PAGE - 1) * rowGap)) /
        static_cast<float>(ROWS_PER_PAGE));

    for (std::size_t i = 0; i < ROWS_PER_PAGE; ++i)
    {
        const float y = listTop + static_cast<float>(i) * (rowH + rowGap);
        m_rowBounds[i] = sf::FloatRect({m_cardBounds.position.x + pad, y}, {innerW, rowH});
    }

    const float pageBtnW = 90.f;
    m_prevPageButton.setBounds(
        sf::FloatRect({m_cardBounds.position.x + pad, pageY}, {pageBtnW, pageBarH}));
    m_nextPageButton.setBounds(
        sf::FloatRect({m_cardBounds.position.x + pad + pageBtnW + 10.f, pageY},
                      {pageBtnW, pageBarH}));

    const float actionGap = 10.f;
    const float actionW = std::floor((innerW - (3.f * actionGap)) / 4.f);
    m_detailsButton.setBounds(
        sf::FloatRect({m_cardBounds.position.x + pad, footerY}, {actionW, footerH}));
    m_deleteButton.setBounds(
        sf::FloatRect({m_cardBounds.position.x + pad + (actionW + actionGap), footerY},
                      {actionW, footerH}));
    m_clearAllButton.setBounds(
        sf::FloatRect({m_cardBounds.position.x + pad + 2.f * (actionW + actionGap), footerY},
                      {actionW, footerH}));
    m_mainMenuButton.setBounds(
        sf::FloatRect({m_cardBounds.position.x + pad + 3.f * (actionW + actionGap), footerY},
                      {actionW, footerH}));
}

void GameHistoryScreen::handleMouseMove(sf::Vector2f viewPos)
{
    m_prevPageButton.handleMouseMove(viewPos);
    m_nextPageButton.handleMouseMove(viewPos);
    m_detailsButton.handleMouseMove(viewPos);
    m_deleteButton.handleMouseMove(viewPos);
    m_clearAllButton.handleMouseMove(viewPos);
    m_mainMenuButton.handleMouseMove(viewPos);
}

void GameHistoryScreen::handleLeftPress(sf::Vector2f viewPos)
{
    m_prevPageButton.handleLeftPress(viewPos);
    m_nextPageButton.handleLeftPress(viewPos);
    m_detailsButton.handleLeftPress(viewPos);
    m_deleteButton.handleLeftPress(viewPos);
    m_clearAllButton.handleLeftPress(viewPos);
    m_mainMenuButton.handleLeftPress(viewPos);
}

HistoryScreenAction GameHistoryScreen::handleLeftRelease(sf::Vector2f viewPos)
{
    if (m_prevPageButton.handleLeftRelease(viewPos))
    {
        if (m_page > 0)
        {
            --m_page;
            m_selectedIndex = m_page * ROWS_PER_PAGE;
            refreshButtonStates();
        }
        return HistoryScreenAction::None;
    }

    if (m_nextPageButton.handleLeftRelease(viewPos))
    {
        if (m_page + 1 < getTotalPages())
        {
            ++m_page;
            m_selectedIndex = m_page * ROWS_PER_PAGE;
            refreshButtonStates();
        }
        return HistoryScreenAction::None;
    }

    if (m_detailsButton.handleLeftRelease(viewPos))
    {
        return HistoryScreenAction::ViewDetails;
    }
    if (m_deleteButton.handleLeftRelease(viewPos))
    {
        return HistoryScreenAction::DeleteSelected;
    }
    if (m_clearAllButton.handleLeftRelease(viewPos))
    {
        return HistoryScreenAction::ClearAll;
    }
    if (m_mainMenuButton.handleLeftRelease(viewPos))
    {
        return HistoryScreenAction::MainMenu;
    }

    const std::size_t startIdx = m_page * ROWS_PER_PAGE;
    for (std::size_t i = 0; i < ROWS_PER_PAGE; ++i)
    {
        const std::size_t itemIdx = startIdx + i;
        if (itemIdx >= m_records.size())
        {
            break;
        }
        if (m_rowBounds[i].contains(viewPos))
        {
            m_selectedIndex = itemIdx;
            refreshButtonStates();
            break;
        }
    }

    return HistoryScreenAction::None;
}

bool GameHistoryScreen::handleEscape()
{
    return true;
}

void GameHistoryScreen::render(sf::RenderTarget& target, const sf::Font* font) const
{
    drawScreenCardFrame(
        target,
        m_cardBounds,
        font,
        "GAME HISTORY",
        "Completed matches recorded automatically on game end");

    if (m_records.empty())
    {
        if (font != nullptr)
        {
            sf::Text empty(*font, "No completed matches recorded yet.", 17);
            empty.setFillColor(SECONDARY_TEXT);
            empty.setOrigin(empty.getLocalBounds().getCenter());
            empty.setPosition({m_cardBounds.getCenter().x, m_cardBounds.getCenter().y - 20.f});
            target.draw(empty);
        }
    }
    else
    {
        const std::size_t startIdx = m_page * ROWS_PER_PAGE;
        for (std::size_t i = 0; i < ROWS_PER_PAGE; ++i)
        {
            const std::size_t itemIdx = startIdx + i;
            if (itemIdx >= m_records.size())
            {
                break;
            }

            const auto& rec = m_records[itemIdx];
            const bool selected = m_selectedIndex.has_value() && (*m_selectedIndex == itemIdx);
            drawSelectableRowBox(target, m_rowBounds[i], selected);

            if (font != nullptr)
            {
                const float x = m_rowBounds[i].position.x + 14.f;
                const float topY = m_rowBounds[i].position.y + 10.f;
                const float subY = m_rowBounds[i].position.y + m_rowBounds[i].size.y * 0.54f;

                std::string line1Text = rec.gameId + "  |  ";
                if (rec.gameMode == GameMode::SinglePlayer)
                {
                    line1Text += gameModeDisplayName(rec.gameMode);
                    if (rec.difficulty.has_value())
                    {
                        line1Text += "  |  " + difficultyDisplayName(*rec.difficulty);
                    }
                }
                else
                {
                    line1Text += rec.player1Name + " vs " + rec.player2Name;
                }
                line1Text += "  |  " + rec.completedAt;
                sf::Text line1(*font, line1Text, 12);
                line1.setFillColor(PRIMARY_TEXT);
                fitTextToWidth(line1, m_rowBounds[i].size.x - 28.f, 10u);
                line1.setPosition({x, topY});
                target.draw(line1);

                const std::string scoreText =
                    (rec.gameMode == GameMode::SinglePlayer)
                        ? ("Player: " + std::to_string(rec.whiteScore) +
                           "  Computer: " + std::to_string(rec.blackScore))
                        : (rec.player1Name + ": " + std::to_string(rec.whiteScore) +
                           "  " + rec.player2Name + ": " + std::to_string(rec.blackScore));
                const std::string line2Text =
                    outcomeDisplayName(rec.outcome,
                                       rec.finalStatus,
                                       rec.gameMode,
                                       rec.player1Name,
                                       rec.player2Name) +
                    " (" + formatReasonBadge(rec) + ")" +
                    "   |   " + scoreText +
                    "   |   Moves: " + std::to_string(rec.totalMoves);
                sf::Text line2(*font, line2Text, 13);
                line2.setFillColor(SECONDARY_TEXT);
                fitTextToWidth(line2, m_rowBounds[i].size.x - 28.f, 10u);
                line2.setPosition({x, subY});
                target.draw(line2);
            }
        }
    }

    if (m_records.size() > ROWS_PER_PAGE)
    {
        m_prevPageButton.render(target, font);
        m_nextPageButton.render(target, font);
        if (font != nullptr)
        {
            const std::string pageLabel =
                "Page " + std::to_string(m_page + 1) + " / " + std::to_string(getTotalPages());
            sf::Text pg(*font, pageLabel, 13);
            pg.setFillColor(SECONDARY_TEXT);
            pg.setPosition({m_nextPageButton.getBounds().position.x +
                                m_nextPageButton.getBounds().size.x + 14.f,
                            m_nextPageButton.getBounds().position.y + 8.f});
            target.draw(pg);
        }
    }

    m_detailsButton.render(target, font);
    m_deleteButton.render(target, font);
    m_clearAllButton.render(target, font);
    m_mainMenuButton.render(target, font);
}

const std::vector<storage::GameHistoryRecord>& GameHistoryScreen::getRecords() const
{
    return m_records;
}

const storage::GameHistoryRecord* GameHistoryScreen::getSelectedRecord() const
{
    if (!m_selectedIndex.has_value() || *m_selectedIndex >= m_records.size())
    {
        return nullptr;
    }
    return &m_records[*m_selectedIndex];
}

std::optional<std::size_t> GameHistoryScreen::getSelectedIndex() const
{
    return m_selectedIndex;
}

const Button& GameHistoryScreen::getDetailsButton() const
{
    return m_detailsButton;
}

const Button& GameHistoryScreen::getDeleteButton() const
{
    return m_deleteButton;
}

const Button& GameHistoryScreen::getClearAllButton() const
{
    return m_clearAllButton;
}

const Button& GameHistoryScreen::getMainMenuButton() const
{
    return m_mainMenuButton;
}

const sf::FloatRect& GameHistoryScreen::getRowBounds(std::size_t visibleIndex) const
{
    return m_rowBounds.at(visibleIndex);
}

void GameHistoryScreen::refreshButtonStates()
{
    const bool hasSelection = getSelectedRecord() != nullptr;
    m_detailsButton.setEnabled(hasSelection);
    m_deleteButton.setEnabled(hasSelection);
    m_clearAllButton.setEnabled(!m_records.empty());

    const std::size_t totalPages = getTotalPages();
    m_prevPageButton.setEnabled(m_page > 0);
    m_nextPageButton.setEnabled(m_page + 1 < totalPages);
}

std::size_t GameHistoryScreen::getTotalPages() const
{
    if (m_records.empty())
    {
        return 1;
    }
    return (m_records.size() + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE;
}

} // namespace chess::gui
