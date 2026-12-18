#include "gui/GameHistoryDetailsScreen.hpp"
#include "gui/UiHelpers.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace chess::gui
{

namespace
{

const sf::Color PANEL_BG(38, 38, 38);
const sf::Color PANEL_BORDER(88, 88, 88);
const sf::Color PRIMARY_TEXT(236, 236, 236);
const sf::Color SECONDARY_TEXT(182, 182, 182);

} // namespace

GameHistoryDetailsScreen::GameHistoryDetailsScreen()
    : m_prevMovesButton({}, "Prev Moves")
    , m_nextMovesButton({}, "Next Moves")
    , m_deleteButton({}, "Delete Record")
    , m_backButton({}, "Back to History")
    , m_mainMenuButton({}, "Main Menu")
{
    refreshPageButtons();
}

void GameHistoryDetailsScreen::setRecord(storage::GameHistoryRecord record)
{
    m_record = std::move(record);
    m_movePage = 0;
    refreshPageButtons();
}

void GameHistoryDetailsScreen::updateLayout(sf::Vector2u windowSize)
{
    if (windowSize.x == 0u || windowSize.y == 0u)
    {
        return;
    }

    m_cardBounds = computeScreenCardBounds(windowSize);
    const float pad = 24.f;
    const float innerW = m_cardBounds.size.x - (2.f * pad);
    const float contentTop = m_cardBounds.position.y + 82.f;

    const float footerH = 44.f;
    const float pageH = 32.f;
    const float bottomPad = 20.f;
    const float footerY = m_cardBounds.position.y + m_cardBounds.size.y - bottomPad - footerH;
    const float pageY = footerY - 10.f - pageH;

    const float summaryH = 112.f;
    m_summaryBox = sf::FloatRect({m_cardBounds.position.x + pad, contentTop}, {innerW, summaryH});

    const float movesTop = contentTop + summaryH + 12.f;
    const float movesH = std::max(130.f, pageY - 10.f - movesTop);
    m_movesBox = sf::FloatRect({m_cardBounds.position.x + pad, movesTop}, {innerW, movesH});

    const float pageBtnW = 120.f;
    m_prevMovesButton.setBounds(
        sf::FloatRect({m_cardBounds.position.x + pad, pageY}, {pageBtnW, pageH}));
    m_nextMovesButton.setBounds(
        sf::FloatRect({m_cardBounds.position.x + pad + pageBtnW + 10.f, pageY},
                      {pageBtnW, pageH}));

    const float actionGap = 14.f;
    const float actionW = std::floor((innerW - (2.f * actionGap)) / 3.f);
    m_deleteButton.setBounds(
        sf::FloatRect({m_cardBounds.position.x + pad, footerY}, {actionW, footerH}));
    m_backButton.setBounds(
        sf::FloatRect({m_cardBounds.position.x + pad + (actionW + actionGap), footerY},
                      {actionW, footerH}));
    m_mainMenuButton.setBounds(
        sf::FloatRect({m_cardBounds.position.x + pad + 2.f * (actionW + actionGap), footerY},
                      {actionW, footerH}));
}

void GameHistoryDetailsScreen::handleMouseMove(sf::Vector2f viewPos)
{
    m_prevMovesButton.handleMouseMove(viewPos);
    m_nextMovesButton.handleMouseMove(viewPos);
    m_deleteButton.handleMouseMove(viewPos);
    m_backButton.handleMouseMove(viewPos);
    m_mainMenuButton.handleMouseMove(viewPos);
}

void GameHistoryDetailsScreen::handleLeftPress(sf::Vector2f viewPos)
{
    m_prevMovesButton.handleLeftPress(viewPos);
    m_nextMovesButton.handleLeftPress(viewPos);
    m_deleteButton.handleLeftPress(viewPos);
    m_backButton.handleLeftPress(viewPos);
    m_mainMenuButton.handleLeftPress(viewPos);
}

HistoryDetailsAction GameHistoryDetailsScreen::handleLeftRelease(sf::Vector2f viewPos)
{
    if (m_prevMovesButton.handleLeftRelease(viewPos))
    {
        if (m_movePage > 0)
        {
            --m_movePage;
            refreshPageButtons();
        }
        return HistoryDetailsAction::None;
    }

    if (m_nextMovesButton.handleLeftRelease(viewPos))
    {
        if (m_movePage + 1 < getTotalMovePages())
        {
            ++m_movePage;
            refreshPageButtons();
        }
        return HistoryDetailsAction::None;
    }

    if (m_deleteButton.handleLeftRelease(viewPos))
    {
        return HistoryDetailsAction::DeleteRecord;
    }
    if (m_backButton.handleLeftRelease(viewPos))
    {
        return HistoryDetailsAction::BackToHistory;
    }
    if (m_mainMenuButton.handleLeftRelease(viewPos))
    {
        return HistoryDetailsAction::MainMenu;
    }

    return HistoryDetailsAction::None;
}

bool GameHistoryDetailsScreen::handleEscape()
{
    return true;
}

void GameHistoryDetailsScreen::render(sf::RenderTarget& target, const sf::Font* font) const
{
    drawScreenCardFrame(
        target,
        m_cardBounds,
        font,
        "MATCH DETAILS",
        "Game ID: " + m_record.gameId);

    sf::RectangleShape sumBox(m_summaryBox.size);
    sumBox.setPosition(m_summaryBox.position);
    sumBox.setFillColor(PANEL_BG);
    sumBox.setOutlineColor(PANEL_BORDER);
    sumBox.setOutlineThickness(1.2f);
    target.draw(sumBox);

    sf::RectangleShape movBox(m_movesBox.size);
    movBox.setPosition(m_movesBox.position);
    movBox.setFillColor(PANEL_BG);
    movBox.setOutlineColor(PANEL_BORDER);
    movBox.setOutlineThickness(1.2f);
    target.draw(movBox);

    if (font != nullptr)
    {
        const float sx = m_summaryBox.position.x + 14.f;
        const float sy = m_summaryBox.position.y + 10.f;

        const std::string reason =
            (m_record.finalStatus == GameStatus::Checkmate)
                ? "Checkmate"
                : (m_record.finalStatus == GameStatus::Stalemate
                       ? "Stalemate"
                       : drawReasonDisplayName(m_record.drawReason));

        std::string row1Text;
        if (m_record.gameMode == GameMode::SinglePlayer)
        {
            row1Text = "Mode: " + gameModeDisplayName(m_record.gameMode);
            if (m_record.difficulty.has_value())
            {
                row1Text += "   |   Difficulty: " + difficultyDisplayName(*m_record.difficulty);
            }
        }
        else
        {
            row1Text = "Multiplayer: " + m_record.player1Name + " (White) vs " +
                       m_record.player2Name + " (Black)";
        }
        row1Text += "   |   " + m_record.completedAt;

        sf::Text row1(*font, row1Text, 13);
        row1.setFillColor(PRIMARY_TEXT);
        fitTextToWidth(row1, m_summaryBox.size.x - 28.f, 10u);
        row1.setPosition({sx, sy});
        target.draw(row1);

        const std::string resultToken =
            (m_record.finalStatus == GameStatus::Checkmate)
                ? ((m_record.outcome == storage::MatchOutcome::WhiteWins) ? "1-0" : "0-1")
                : "1/2-1/2";
        sf::Text row2(*font,
                      "Result: " + outcomeDisplayName(m_record.outcome,
                                                        m_record.finalStatus,
                                                        m_record.gameMode,
                                                        m_record.player1Name,
                                                        m_record.player2Name) +
                          " (" + resultToken + ")   |   Reason: " + reason +
                          "   |   Moves: " + std::to_string(m_record.totalMoves),
                      13);
        row2.setFillColor(SECONDARY_TEXT);
        fitTextToWidth(row2, m_summaryBox.size.x - 28.f, 10u);
        row2.setPosition({sx, sy + 32.f});
        target.draw(row2);

        const std::string scoresStr =
            (m_record.gameMode == GameMode::SinglePlayer)
                ? ("Scores:  Player (White): " + std::to_string(m_record.whiteScore) +
                   "   |   Computer (Black): " + std::to_string(m_record.blackScore))
                : ("Scores:  " + m_record.player1Name + " (White): " +
                   std::to_string(m_record.whiteScore) +
                   "   |   " + m_record.player2Name + " (Black): " +
                   std::to_string(m_record.blackScore));
        sf::Text row3(*font, scoresStr, 13);
        row3.setFillColor(PRIMARY_TEXT);
        fitTextToWidth(row3, m_summaryBox.size.x - 28.f, 10u);
        row3.setPosition({sx, sy + 64.f});
        target.draw(row3);

        // Move history grid inside m_movesBox (two columns of numbered move pairs)
        sf::Text movTitle(*font, "Move History", 14);
        movTitle.setFillColor(PRIMARY_TEXT);
        movTitle.setPosition({m_movesBox.position.x + 14.f, m_movesBox.position.y + 10.f});
        target.draw(movTitle);

        if (m_record.moveHistory.empty())
        {
            sf::Text none(*font, "No moves played.", 14);
            none.setFillColor(SECONDARY_TEXT);
            none.setPosition({m_movesBox.position.x + 14.f, m_movesBox.position.y + 42.f});
            target.draw(none);
        }
        else
        {
            const std::size_t totalPairs = (m_record.moveHistory.size() + 1) / 2;
            const std::size_t startPair = m_movePage * MOVE_PAIRS_PER_PAGE;
            const std::size_t endPair = std::min(totalPairs, startPair + MOVE_PAIRS_PER_PAGE);

            const std::size_t rowsPerCol = MOVE_PAIRS_PER_PAGE / 2; // 7 rows per column
            const float colWidth = std::floor((m_movesBox.size.x - 28.f) * 0.5f);
            const float listStartY = m_movesBox.position.y + 38.f;
            const float lineStep =
                std::min(24.f, std::max(17.f, (m_movesBox.size.y - 46.f) / static_cast<float>(rowsPerCol)));

            for (std::size_t pairIdx = startPair; pairIdx < endPair; ++pairIdx)
            {
                const std::size_t rel = pairIdx - startPair;
                const std::size_t col = rel / rowsPerCol;
                const std::size_t row = rel % rowsPerCol;

                const std::size_t wIdx = pairIdx * 2;
                const std::size_t bIdx = wIdx + 1;
                std::string entry = std::to_string(pairIdx + 1) + ". " +
                                    m_record.moveHistory[wIdx].notation;
                if (bIdx < m_record.moveHistory.size())
                {
                    entry += "   " + m_record.moveHistory[bIdx].notation;
                }

                sf::Text line(*font, entry, 13);
                line.setFillColor(SECONDARY_TEXT);
                line.setPosition({m_movesBox.position.x + 14.f + static_cast<float>(col) * colWidth,
                                  listStartY + static_cast<float>(row) * lineStep});
                target.draw(line);
            }
        }
    }

    const std::size_t totalPages = getTotalMovePages();
    if (totalPages > 1)
    {
        m_prevMovesButton.render(target, font);
        m_nextMovesButton.render(target, font);
        if (font != nullptr)
        {
            const std::string pgLabel =
                "Moves Page " + std::to_string(m_movePage + 1) + " / " + std::to_string(totalPages);
            sf::Text pg(*font, pgLabel, 13);
            pg.setFillColor(SECONDARY_TEXT);
            pg.setPosition({m_nextMovesButton.getBounds().position.x +
                                m_nextMovesButton.getBounds().size.x + 14.f,
                            m_nextMovesButton.getBounds().position.y + 7.f});
            target.draw(pg);
        }
    }

    m_deleteButton.render(target, font);
    m_backButton.render(target, font);
    m_mainMenuButton.render(target, font);
}

const storage::GameHistoryRecord& GameHistoryDetailsScreen::getRecord() const
{
    return m_record;
}

const Button& GameHistoryDetailsScreen::getDeleteButton() const
{
    return m_deleteButton;
}

const Button& GameHistoryDetailsScreen::getBackButton() const
{
    return m_backButton;
}

const Button& GameHistoryDetailsScreen::getMainMenuButton() const
{
    return m_mainMenuButton;
}

void GameHistoryDetailsScreen::refreshPageButtons()
{
    const std::size_t totalPages = getTotalMovePages();
    m_prevMovesButton.setEnabled(m_movePage > 0);
    m_nextMovesButton.setEnabled(m_movePage + 1 < totalPages);
}

std::size_t GameHistoryDetailsScreen::getTotalMovePages() const
{
    const std::size_t totalPairs = (m_record.moveHistory.size() + 1) / 2;
    if (totalPairs == 0)
    {
        return 1;
    }
    return (totalPairs + MOVE_PAIRS_PER_PAGE - 1) / MOVE_PAIRS_PER_PAGE;
}

} // namespace chess::gui
