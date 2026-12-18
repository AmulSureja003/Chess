#pragma once

#include "engine/ChessTypes.hpp"
#include "engine/Position.hpp"
#include "game/Game.hpp"
#include "resources/ResourceManager.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>

#include <optional>
#include <string>
#include <vector>

namespace chess::gui
{

struct BoardVisualState
{
    std::optional<Position> selectedSquare;
    std::optional<Position> checkedKingSquare;
    std::vector<Position> legalMoveHighlights;
    std::vector<Position> legalCaptureHighlights;
    std::optional<Position> draggingFrom;
    sf::Vector2f dragCursorPos{0.f, 0.f};
    bool isDragging = false;
};

// Renders the 8x8 chessboard, coordinates, selection/drag visuals, and pieces
class Renderer
{
public:
    void updateLayout(sf::Vector2u windowSize);

    void clear(sf::RenderTarget& target) const;
    void render(sf::RenderTarget& target,
                const resources::ResourceManager& resources,
                const Game& game,
                const BoardVisualState& visualState = {}) const;
    void display(sf::RenderWindow& window) const;

    static std::string getTextureKey(PieceType type, PieceColor color);
    static void drawScaledTexture(sf::RenderTarget& target,
                                  const sf::Texture& texture,
                                  sf::Vector2f centerPos,
                                  float targetSize,
                                  sf::Color tint = sf::Color::White);

    std::optional<Position> pixelToBoard(sf::Vector2f viewPos) const;
    sf::Vector2f boardToPixelCenter(const Position& pos) const;

    sf::FloatRect getSquareRect(int row, int col) const;
    sf::FloatRect getGridBounds() const;
    float getSquareSize() const;

    const sf::FloatRect& getBoardArea() const;
    const sf::FloatRect& getSidebarArea() const;

private:
    void drawBoardSquares(sf::RenderTarget& target,
                          const BoardVisualState& visualState) const;
    void drawCoordinates(sf::RenderTarget& target, const sf::Font* font) const;
    void drawPieces(sf::RenderTarget& target,
                    const resources::ResourceManager& resources,
                    const Board& board,
                    const BoardVisualState& visualState) const;
    void drawDraggedPiece(sf::RenderTarget& target,
                          const resources::ResourceManager& resources,
                          const Board& board,
                          const BoardVisualState& visualState) const;

    sf::FloatRect m_boardArea{{0.f, 0.f}, {0.f, 0.f}};
    sf::FloatRect m_sidebarArea{{0.f, 0.f}, {0.f, 0.f}};
    sf::FloatRect m_gridBounds{{0.f, 0.f}, {0.f, 0.f}};
    float m_squareSize = 0.f;
    float m_coordMargin = 0.f;
};

} // namespace chess::gui
