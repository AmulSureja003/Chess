#pragma once

#include "engine/ChessTypes.hpp"
#include "storage/GameHistoryRecord.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include <string>

namespace chess::gui
{

std::string gameModeDisplayName(GameMode mode);
std::string difficultyDisplayName(Difficulty difficulty);
std::string drawReasonDisplayName(DrawReason reason);
std::string outcomeDisplayName(storage::MatchOutcome outcome,
                               GameStatus finalStatus,
                               GameMode mode = GameMode::Multiplayer);

sf::FloatRect computeScreenCardBounds(sf::Vector2u windowSize);
void drawScreenCardFrame(sf::RenderTarget& target,
                         const sf::FloatRect& cardBounds,
                         const sf::Font* font,
                         const std::string& title,
                         const std::string& subtitle);
void drawSelectableRowBox(sf::RenderTarget& target,
                          const sf::FloatRect& rowBounds,
                          bool selected);

} // namespace chess::gui
