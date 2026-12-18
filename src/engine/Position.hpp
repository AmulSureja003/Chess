#pragma once

#include <optional>
#include <string>

namespace chess
{

// Zero-based board coordinate: row 0 = rank 8 (top), col 0 = file 'a' (left)
struct Position
{
    int row = 0;
    int col = 0;

    bool isValid() const;
    std::string toAlgebraic() const;
    static std::optional<Position> fromAlgebraic(const std::string& algebraic);

    bool operator==(const Position& other) const;
    bool operator!=(const Position& other) const;
};

} // namespace chess
