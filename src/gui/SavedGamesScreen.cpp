#include "gui/SavedGamesScreen.hpp"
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
const sf::Color WARNING_TEXT(215, 215, 215);

} // namespace

SavedGamesScreen::SavedGamesScreen()
    : m_prevPageButton({}, "Prev")
    , m_nextPageButton({}, "Next")
    , m_continueButton({}, "Continue Game")
    , m_deleteButton({}, "Delete Save")
    , m_mainMenuButton({}, "Main Menu")
{
    refreshButtonStates();
}

void SavedGamesScreen::setSavedGames(std::vector<storage::SavedGameSummary> saves,
                                     std::vector<std::string> warnings)
{
    m_saves = std::move(saves);
    m_warnings = std::move(warnings);
    m_page = 0;
    if (!m_saves.empty())
    {
        m_selectedIndex = 0;
    }
    else
    {
        m_selectedIndex.reset();
    }
    refreshButtonStates();
}

void SavedGamesScreen::updateLayout(sf::Vector2u windowSize)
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
    m_prevPageButton.setBounds(sf::FloatRect({m_cardBounds.position.x + pad, pageY}, {pageBtnW, pageBarH}));
    m_nextPageButton.setBounds(
        sf::FloatRect({m_cardBounds.position.x + pad + pageBtnW + 10.f, pageY}, {pageBtnW, pageBarH}));

    const float actionGap = 14.f;
    const float actionW = std::floor((innerW - (2.f * actionGap)) / 3.f);
    m_continueButton.setBounds(
        sf::FloatRect({m_cardBounds.position.x + pad, footerY}, {actionW, footerH}));
    m_deleteButton.setBounds(
        sf::FloatRect({m_cardBounds.position.x + pad + (actionW + actionGap), footerY},
                      {actionW, footerH}));
    m_mainMenuButton.setBounds(
        sf::FloatRect({m_cardBounds.position.x + pad + 2.f * (actionW + actionGap), footerY},
                      {actionW, footerH}));
}

void SavedGamesScreen::handleMouseMove(sf::Vector2f viewPos)
{
    m_prevPageButton.handleMouseMove(viewPos);
    m_nextPageButton.handleMouseMove(viewPos);
    m_continueButton.handleMouseMove(viewPos);
    m_deleteButton.handleMouseMove(viewPos);
    m_mainMenuButton.handleMouseMove(viewPos);
}

void SavedGamesScreen::handleLeftPress(sf::Vector2f viewPos)
{
    m_prevPageButton.handleLeftPress(viewPos);
    m_nextPageButton.handleLeftPress(viewPos);
    m_continueButton.handleLeftPress(viewPos);
    m_deleteButton.handleLeftPress(viewPos);
    m_mainMenuButton.handleLeftPress(viewPos);
}

SavedGamesAction SavedGamesScreen::handleLeftRelease(sf::Vector2f viewPos)
{
    if (m_prevPageButton.handleLeftRelease(viewPos))
    {
        if (m_page > 0)
        {
            --m_page;
            m_selectedIndex = m_page * ROWS_PER_PAGE;
            refreshButtonStates();
        }
        return SavedGamesAction::None;
    }

    if (m_nextPageButton.handleLeftRelease(viewPos))
    {
        if (m_page + 1 < getTotalPages())
        {
            ++m_page;
            m_selectedIndex = m_page * ROWS_PER_PAGE;
            refreshButtonStates();
        }
        return SavedGamesAction::None;
    }

    if (m_continueButton.handleLeftRelease(viewPos))
    {
        return SavedGamesAction::ContinueSelected;
    }
    if (m_deleteButton.handleLeftRelease(viewPos))
    {
        return SavedGamesAction::DeleteSelected;
    }
    if (m_mainMenuButton.handleLeftRelease(viewPos))
    {
        return SavedGamesAction::MainMenu;
    }

    const std::size_t startIdx = m_page * ROWS_PER_PAGE;
    for (std::size_t i = 0; i < ROWS_PER_PAGE; ++i)
    {
        const std::size_t itemIdx = startIdx + i;
        if (itemIdx >= m_saves.size())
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

    return SavedGamesAction::None;
}

bool SavedGamesScreen::handleEscape()
{
    return true;
}

void SavedGamesScreen::render(sf::RenderTarget& target, const sf::Font* font) const
{
    drawScreenCardFrame(
        target,
        m_cardBounds,
        font,
        "SAVED GAMES",
        "Select an unfinished match to resume or delete");

    if (font != nullptr && !m_warnings.empty())
    {
        const std::string warnText =
            "Note: " + std::to_string(m_warnings.size()) +
            " invalid or corrupted save file(s) skipped.";
        sf::Text warn(*font, warnText, 13);
        warn.setFillColor(WARNING_TEXT);
        warn.setPosition({m_cardBounds.position.x + 24.f,
                          m_prevPageButton.getBounds().position.y + 8.f});
        // Placed on right side of page bar so it never overlaps Prev/Next
        const float rightX =
            m_cardBounds.position.x + m_cardBounds.size.x - 24.f - warn.getLocalBounds().size.x;
        warn.setPosition({rightX, m_prevPageButton.getBounds().position.y + 8.f});
        target.draw(warn);
    }

    if (m_saves.empty())
    {
        if (font != nullptr)
        {
            sf::Text empty(*font, "No saved games available.", 17);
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
            if (itemIdx >= m_saves.size())
            {
                break;
            }

            const auto& save = m_saves[itemIdx];
            const bool selected = m_selectedIndex.has_value() && (*m_selectedIndex == itemIdx);
            drawSelectableRowBox(target, m_rowBounds[i], selected);

            if (font != nullptr)
            {
                const float x = m_rowBounds[i].position.x + 14.f;
                const float topY = m_rowBounds[i].position.y + 10.f;
                const float subY = m_rowBounds[i].position.y + m_rowBounds[i].size.y * 0.54f;

                std::string topLine =
                    "Saved: " + save.savedAt +
                    "  |  " + gameModeDisplayName(save.gameMode);
                if (save.gameMode == GameMode::SinglePlayer && save.difficulty.has_value())
                {
                    topLine += "  |  " + difficultyDisplayName(*save.difficulty);
                }
                if (save.status == GameStatus::Check)
                {
                    topLine += "  |  CHECK";
                }

                sf::Text line1(*font, topLine, 13);
                line1.setFillColor(PRIMARY_TEXT);
                line1.setPosition({x, topY});
                target.draw(line1);

                std::string turnText;
                std::string scoreLabel;
                if (save.gameMode == GameMode::SinglePlayer)
                {
                    turnText = (save.currentTurn == PieceColor::White) ? "Player (White)"
                                                                       : "Computer (Black)";
                    scoreLabel = "Scores: You " + std::to_string(save.whiteScore) +
                                 " - CPU " + std::to_string(save.blackScore);
                }
                else
                {
                    turnText = (save.currentTurn == PieceColor::White)
                                   ? (save.player1Name + " (White)")
                                   : (save.player2Name + " (Black)");
                    scoreLabel = "Scores: " + save.player1Name + " " + std::to_string(save.whiteScore) +
                                 " - " + save.player2Name + " " + std::to_string(save.blackScore);
                }
                const std::string subLine =
                    "Turn: " + turnText +
                    "  |  " + scoreLabel +
                    "  |  Moves: " + std::to_string(save.completedMoves);

                sf::Text line2(*font, subLine, 13);
                line2.setFillColor(SECONDARY_TEXT);
                fitTextToWidth(line2, m_rowBounds[i].size.x - 28.f, 10u);
                line2.setPosition({x, subY});
                target.draw(line2);
            }
        }
    }

    if (m_saves.size() > ROWS_PER_PAGE)
    {
        m_prevPageButton.render(target, font);
        m_nextPageButton.render(target, font);
        if (font != nullptr && m_warnings.empty())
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

    m_continueButton.render(target, font);
    m_deleteButton.render(target, font);
    m_mainMenuButton.render(target, font);
}

const std::vector<storage::SavedGameSummary>& SavedGamesScreen::getSavedGames() const
{
    return m_saves;
}

const storage::SavedGameSummary* SavedGamesScreen::getSelectedSave() const
{
    if (!m_selectedIndex.has_value() || *m_selectedIndex >= m_saves.size())
    {
        return nullptr;
    }
    return &m_saves[*m_selectedIndex];
}

std::optional<std::size_t> SavedGamesScreen::getSelectedIndex() const
{
    return m_selectedIndex;
}

const Button& SavedGamesScreen::getContinueButton() const
{
    return m_continueButton;
}

const Button& SavedGamesScreen::getDeleteButton() const
{
    return m_deleteButton;
}

const Button& SavedGamesScreen::getMainMenuButton() const
{
    return m_mainMenuButton;
}

const sf::FloatRect& SavedGamesScreen::getRowBounds(std::size_t visibleIndex) const
{
    return m_rowBounds.at(visibleIndex);
}

void SavedGamesScreen::refreshButtonStates()
{
    const bool hasSelection = getSelectedSave() != nullptr;
    m_continueButton.setEnabled(hasSelection);
    m_deleteButton.setEnabled(hasSelection);

    const std::size_t totalPages = getTotalPages();
    m_prevPageButton.setEnabled(m_page > 0);
    m_nextPageButton.setEnabled(m_page + 1 < totalPages);
}

std::size_t SavedGamesScreen::getTotalPages() const
{
    if (m_saves.empty())
    {
        return 1;
    }
    return (m_saves.size() + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE;
}

} // namespace chess::gui
