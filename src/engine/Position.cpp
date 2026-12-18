#include "engine/Position.hpp"
#include "engine/ChessTypes.hpp"

#include <cctype>

namespace chess
{

bool Position::isValid() const
{
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE;
}

std::string Position::toAlgebraic() const
{
    if (!isValid())
    {
        return "invalid";
    }
    const char file = static_cast<char>('a' + col);
    const char rank = static_cast<char>('8' - row);
    return std::string{file, rank};
}

std::optional<Position> Position::fromAlgebraic(const std::string& algebraic)
{
    if (algebraic.size() != 2)
    {
        return std::nullopt;
    }

    const char fileChar = static_cast<char>(std::tolower(static_cast<unsigned char>(algebraic[0])));
    const char rankChar = algebraic[1];

    if (fileChar < 'a' || fileChar > 'h' || rankChar < '1' || rankChar > '8')
    {
        return std::nullopt;
    }

    const int col = fileChar - 'a';
    const int row = '8' - rankChar;
    return Position{row, col};
}

bool Position::operator==(const Position& other) const
{
    return row == other.row && col == other.col;
}

bool Position::operator!=(const Position& other) const
{
    return !(*this == other);
}

} // namespace chess
