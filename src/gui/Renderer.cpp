#include "gui/Renderer.hpp"
#include "pieces/Piece.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>

#include <algorithm>
#include <cmath>

namespace chess::gui
{

namespace
{

const sf::Color BACKGROUND_COLOR(34, 34, 34);
const sf::Color BOARD_FRAME_COLOR(46, 46, 46);
const sf::Color PANEL_FILL_COLOR(48, 48, 48);
const sf::Color BORDER_COLOR(92, 92, 92);
const sf::Color GRID_BORDER_COLOR(30, 30, 30);

const sf::Color LIGHT_SQUARE_COLOR(216, 216, 216);
const sf::Color DARK_SQUARE_COLOR(112, 112, 112);
const sf::Color CHECK_SQUARE_TINT(26, 26, 26, 70);
const sf::Color CHECK_OUTER_BORDER(24, 24, 24);
const sf::Color CHECK_INNER_BORDER(242, 242, 242);
const sf::Color SELECTED_SQUARE_TINT(245, 245, 245, 85);
const sf::Color SELECTED_SQUARE_OUTLINE(40, 40, 40);
const sf::Color LEGAL_MOVE_DOT_FILL(46, 46, 46, 145);
const sf::Color LEGAL_MOVE_DOT_OUTLINE(235, 235, 235, 110);
const sf::Color LEGAL_CAPTURE_RING_COLOR(34, 34, 34, 195);
const sf::Color DRAG_SHADOW_TINT(0, 0, 0, 75);
const sf::Color COORDINATE_TEXT_COLOR(204, 204, 204);

void drawScaledPieceSprite(sf::RenderTarget& target,
                           const sf::Texture& texture,
                           sf::Vector2f centerPos,
                           float targetSize,
                           sf::Color tint = sf::Color::White)
{
    const sf::Vector2u texSize = texture.getSize();
    if (texSize.x == 0 || texSize.y == 0)
    {
        return;
    }

    sf::Sprite sprite(texture);
    const float maxDim = static_cast<float>(std::max(texSize.x, texSize.y));
    const float scale = targetSize / maxDim;

    sprite.setOrigin({static_cast<float>(texSize.x) * 0.5f,
                      static_cast<float>(texSize.y) * 0.5f});
    sprite.setScale({scale, scale});
    sprite.setPosition(centerPos);
    sprite.setColor(tint);
    target.draw(sprite);
}

} // namespace

void Renderer::updateLayout(sf::Vector2u windowSize)
{
    if (windowSize.x == 0u || windowSize.y == 0u)
    {
        return;
    }

    const float width = static_cast<float>(windowSize.x);
    const float height = static_cast<float>(windowSize.y);
    constexpr float padding = 20.f;

    if (width >= height * 1.15f)
    {
        const float sidebarWidth = std::clamp(width * 0.29f, 250.f, 340.f);
        const float availableW = std::max(120.f, width - sidebarWidth - (3.f * padding));
        const float availableH = std::max(120.f, height - (2.f * padding));
        const float boardSide = std::floor(std::min(availableW, availableH));

        const float totalW = boardSide + padding + sidebarWidth;
        const float startX = std::floor(std::max(padding, (width - totalW) * 0.5f));
        const float boardY = std::floor(std::max(padding, (height - boardSide) * 0.5f));

        m_boardArea = sf::FloatRect({startX, boardY}, {boardSide, boardSide});
        m_sidebarArea = sf::FloatRect(
            {startX + boardSide + padding, boardY},
            {sidebarWidth, boardSide}
        );
    }
    else
    {
        const float sidebarHeight = std::clamp(height * 0.34f, 210.f, 280.f);
        const float availableW = std::max(120.f, width - (2.f * padding));
        const float availableH = std::max(120.f, height - sidebarHeight - (3.f * padding));
        const float boardSide = std::floor(std::min(availableW, availableH));

        const float boardX = std::floor(std::max(padding, (width - boardSide) * 0.5f));
        const float startY = std::floor(
            std::max(padding, (height - (boardSide + padding + sidebarHeight)) * 0.5f));

        m_boardArea = sf::FloatRect({boardX, startY}, {boardSide, boardSide});
        m_sidebarArea = sf::FloatRect(
            {boardX, startY + boardSide + padding},
            {boardSide, sidebarHeight}
        );
    }

    m_coordMargin = std::max(22.f, std::floor(m_boardArea.size.x * 0.06f));
    const float topRightMargin = std::floor(m_coordMargin * 0.45f);
    const float maxGridSide = std::max(64.f, m_boardArea.size.x - m_coordMargin - topRightMargin);

    m_squareSize = std::floor(maxGridSide / static_cast<float>(BOARD_SIZE));
    const float gridSide = m_squareSize * static_cast<float>(BOARD_SIZE);

    const float extraX = (m_boardArea.size.x - (m_coordMargin + gridSide + topRightMargin)) * 0.5f;
    const float extraY = (m_boardArea.size.y - (topRightMargin + gridSide + m_coordMargin)) * 0.5f;

    const float gridLeft = std::floor(m_boardArea.position.x + m_coordMargin + std::max(0.f, extraX));
    const float gridTop = std::floor(m_boardArea.position.y + topRightMargin + std::max(0.f, extraY));

    m_gridBounds = sf::FloatRect({gridLeft, gridTop}, {gridSide, gridSide});
}

void Renderer::clear(sf::RenderTarget& target) const
{
    target.clear(BACKGROUND_COLOR);
}

void Renderer::render(sf::RenderTarget& target,
                      const resources::ResourceManager& resources,
                      const Game& game,
                      const BoardVisualState& visualState) const
{
    sf::RectangleShape boardFrame(m_boardArea.size);
    boardFrame.setPosition(m_boardArea.position);
    boardFrame.setFillColor(BOARD_FRAME_COLOR);
    boardFrame.setOutlineColor(BORDER_COLOR);
    boardFrame.setOutlineThickness(2.f);
    target.draw(boardFrame);

    sf::RectangleShape sidebarContainer(m_sidebarArea.size);
    sidebarContainer.setPosition(m_sidebarArea.position);
    sidebarContainer.setFillColor(PANEL_FILL_COLOR);
    sidebarContainer.setOutlineColor(BORDER_COLOR);
    sidebarContainer.setOutlineThickness(2.f);
    target.draw(sidebarContainer);

    drawBoardSquares(target, visualState);
    drawCoordinates(target, resources.getFont("ui_bold"));
    drawPieces(target, resources, game.getBoard(), visualState);
    drawDraggedPiece(target, resources, game.getBoard(), visualState);
}

void Renderer::display(sf::RenderWindow& window) const
{
    window.display();
}

std::string Renderer::getTextureKey(PieceType type, PieceColor color)
{
    std::string key = (color == PieceColor::White) ? "w_" : "b_";
    switch (type)
    {
    case PieceType::Pawn:
        key += "pawn";
        break;
    case PieceType::Knight:
        key += "knight";
        break;
    case PieceType::Bishop:
        key += "bishop";
        break;
    case PieceType::Rook:
        key += "rook";
        break;
    case PieceType::Queen:
        key += "queen";
        break;
    case PieceType::King:
        key += "king";
        break;
    }
    return key;
}

std::optional<Position> Renderer::pixelToBoard(sf::Vector2f viewPos) const
{
    if (m_squareSize <= 0.f || !m_gridBounds.contains(viewPos))
    {
        return std::nullopt;
    }

    const int col = static_cast<int>(std::floor((viewPos.x - m_gridBounds.position.x) / m_squareSize));
    const int row = static_cast<int>(std::floor((viewPos.y - m_gridBounds.position.y) / m_squareSize));
    const Position pos{row, col};

    return pos.isValid() ? std::optional<Position>(pos) : std::nullopt;
}

sf::Vector2f Renderer::boardToPixelCenter(const Position& pos) const
{
    return getSquareRect(pos.row, pos.col).getCenter();
}

sf::FloatRect Renderer::getSquareRect(int row, int col) const
{
    return sf::FloatRect(
        {m_gridBounds.position.x + (static_cast<float>(col) * m_squareSize),
         m_gridBounds.position.y + (static_cast<float>(row) * m_squareSize)},
        {m_squareSize, m_squareSize}
    );
}

sf::FloatRect Renderer::getGridBounds() const
{
    return m_gridBounds;
}

float Renderer::getSquareSize() const
{
    return m_squareSize;
}

const sf::FloatRect& Renderer::getBoardArea() const
{
    return m_boardArea;
}

const sf::FloatRect& Renderer::getSidebarArea() const
{
    return m_sidebarArea;
}

void Renderer::drawBoardSquares(sf::RenderTarget& target,
                                const BoardVisualState& visualState) const
{
    sf::RectangleShape gridBorder(m_gridBounds.size);
    gridBorder.setPosition(m_gridBounds.position);
    gridBorder.setFillColor(sf::Color::Transparent);
    gridBorder.setOutlineColor(GRID_BORDER_COLOR);
    gridBorder.setOutlineThickness(2.f);

    sf::RectangleShape squareShape({m_squareSize, m_squareSize});
    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const bool isLightSquare = ((row + col) % 2 == 0);
            squareShape.setFillColor(isLightSquare ? LIGHT_SQUARE_COLOR : DARK_SQUARE_COLOR);
            squareShape.setPosition(getSquareRect(row, col).position);
            target.draw(squareShape);
        }
    }

    if (visualState.checkedKingSquare.has_value() && visualState.checkedKingSquare->isValid())
    {
        const sf::FloatRect chkRect =
            getSquareRect(visualState.checkedKingSquare->row, visualState.checkedKingSquare->col);

        sf::RectangleShape checkFill({chkRect.size.x, chkRect.size.y});
        checkFill.setPosition(chkRect.position);
        checkFill.setFillColor(CHECK_SQUARE_TINT);
        target.draw(checkFill);

        sf::RectangleShape outerCheck({chkRect.size.x - 4.f, chkRect.size.y - 4.f});
        outerCheck.setPosition({chkRect.position.x + 2.f, chkRect.position.y + 2.f});
        outerCheck.setFillColor(sf::Color::Transparent);
        outerCheck.setOutlineColor(CHECK_OUTER_BORDER);
        outerCheck.setOutlineThickness(2.f);
        target.draw(outerCheck);

        sf::RectangleShape innerCheck({chkRect.size.x - 10.f, chkRect.size.y - 10.f});
        innerCheck.setPosition({chkRect.position.x + 5.f, chkRect.position.y + 5.f});
        innerCheck.setFillColor(sf::Color::Transparent);
        innerCheck.setOutlineColor(CHECK_INNER_BORDER);
        innerCheck.setOutlineThickness(2.f);
        target.draw(innerCheck);
    }

    if (visualState.selectedSquare.has_value() && visualState.selectedSquare->isValid())
    {
        const sf::FloatRect selRect =
            getSquareRect(visualState.selectedSquare->row, visualState.selectedSquare->col);
        sf::RectangleShape selectionOverlay({selRect.size.x - 4.f, selRect.size.y - 4.f});
        selectionOverlay.setPosition({selRect.position.x + 2.f, selRect.position.y + 2.f});
        selectionOverlay.setFillColor(SELECTED_SQUARE_TINT);
        selectionOverlay.setOutlineColor(SELECTED_SQUARE_OUTLINE);
        selectionOverlay.setOutlineThickness(2.f);
        target.draw(selectionOverlay);
    }

    // Legal destination dots (Easy & Medium only)
    const float dotRadius = std::max(4.f, m_squareSize * 0.15f);
    sf::CircleShape moveDot(dotRadius);
    moveDot.setOrigin({dotRadius, dotRadius});
    moveDot.setFillColor(LEGAL_MOVE_DOT_FILL);
    moveDot.setOutlineColor(LEGAL_MOVE_DOT_OUTLINE);
    moveDot.setOutlineThickness(1.5f);

    for (const Position& pos : visualState.legalMoveHighlights)
    {
        if (pos.isValid())
        {
            moveDot.setPosition(boardToPixelCenter(pos));
            target.draw(moveDot);
        }
    }

    // Legal capture rings (Easy & Medium only)
    const float ringThickness = std::max(3.f, m_squareSize * 0.08f);
    const float ringRadius = std::max(8.f, (m_squareSize * 0.44f) - (ringThickness * 0.5f));
    sf::CircleShape captureRing(ringRadius);
    captureRing.setOrigin({ringRadius, ringRadius});
    captureRing.setFillColor(sf::Color::Transparent);
    captureRing.setOutlineColor(LEGAL_CAPTURE_RING_COLOR);
    captureRing.setOutlineThickness(ringThickness);

    for (const Position& pos : visualState.legalCaptureHighlights)
    {
        if (pos.isValid())
        {
            captureRing.setPosition(boardToPixelCenter(pos));
            target.draw(captureRing);
        }
    }

    target.draw(gridBorder);
}

void Renderer::drawCoordinates(sf::RenderTarget& target, const sf::Font* font) const
{
    if (font == nullptr)
    {
        return;
    }

    const unsigned int charSize =
        static_cast<unsigned int>(std::clamp(m_coordMargin * 0.48f, 11.f, 20.f));

    for (int i = 0; i < BOARD_SIZE; ++i)
    {
        const char fileChar = static_cast<char>('A' + i);
        sf::Text fileText(*font, std::string(1, fileChar), charSize);
        fileText.setFillColor(COORDINATE_TEXT_COLOR);
        fileText.setOrigin(fileText.getLocalBounds().getCenter());
        fileText.setPosition({
            std::floor(m_gridBounds.position.x + ((static_cast<float>(i) + 0.5f) * m_squareSize)),
            std::floor(m_gridBounds.position.y + m_gridBounds.size.y + (m_coordMargin * 0.5f))
        });
        target.draw(fileText);

        const char rankChar = static_cast<char>('8' - i);
        sf::Text rankText(*font, std::string(1, rankChar), charSize);
        rankText.setFillColor(COORDINATE_TEXT_COLOR);
        rankText.setOrigin(rankText.getLocalBounds().getCenter());
        rankText.setPosition({
            std::floor(m_gridBounds.position.x - (m_coordMargin * 0.5f)),
            std::floor(m_gridBounds.position.y + ((static_cast<float>(i) + 0.5f) * m_squareSize))
        });
        target.draw(rankText);
    }
}

void Renderer::drawPieces(sf::RenderTarget& target,
                          const resources::ResourceManager& resources,
                          const Board& board,
                          const BoardVisualState& visualState) const
{
    const float targetPieceSize = m_squareSize * 0.84f;

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            // Hide the origin piece while it is actively being dragged under the cursor
            if (visualState.isDragging &&
                visualState.draggingFrom.has_value() &&
                visualState.draggingFrom->row == row &&
                visualState.draggingFrom->col == col)
            {
                continue;
            }

            const Piece* piece = board.getPiece({row, col});
            if (piece == nullptr)
            {
                continue;
            }

            const std::string key = getTextureKey(piece->getType(), piece->getColor());
            const sf::Texture* texture = resources.getTexture(key);
            if (texture == nullptr)
            {
                continue;
            }

            drawScaledPieceSprite(target, *texture, boardToPixelCenter({row, col}), targetPieceSize);
        }
    }
}

void Renderer::drawDraggedPiece(sf::RenderTarget& target,
                                const resources::ResourceManager& resources,
                                const Board& board,
                                const BoardVisualState& visualState) const
{
    if (!visualState.isDragging || !visualState.draggingFrom.has_value())
    {
        return;
    }

    const Piece* piece = board.getPiece(*visualState.draggingFrom);
    if (piece == nullptr)
    {
        return;
    }

    const std::string key = getTextureKey(piece->getType(), piece->getColor());
    const sf::Texture* texture = resources.getTexture(key);
    if (texture == nullptr)
    {
        return;
    }

    // Soft drop shadow beneath lifted piece for smooth tactile drag feedback
    const float liftedSize = m_squareSize * 0.92f;
    const sf::Vector2f shadowOffset(m_squareSize * 0.05f, m_squareSize * 0.07f);
    drawScaledPieceSprite(
        target, *texture, visualState.dragCursorPos + shadowOffset, liftedSize, DRAG_SHADOW_TINT);
    drawScaledPieceSprite(target, *texture, visualState.dragCursorPos, liftedSize);
}

} // namespace chess::gui
