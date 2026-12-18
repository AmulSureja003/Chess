#pragma once

#include "engine/ChessTypes.hpp"

#include <string>
#include <vector>

namespace chess
{

// Tracks one player's identity (Player 1 = White, Player 2 = Black), score, and captures
class Player
{
public:
    explicit Player(PieceColor color);

    PieceColor getColor() const;
    int getPlayerNumber() const;
    std::string getDisplayName() const;
    std::string getDisplayName(GameMode mode) const;

    int getScore() const;
    const std::vector<PieceType>& getCapturedPieces() const;

    void addCapturedPiece(PieceType type, int pointValue);
    void restoreState(int score, std::vector<PieceType> capturedPieces);
    void reset();

private:
    PieceColor m_color;
    int m_score = 0;
    std::vector<PieceType> m_capturedPieces;
};

} // namespace chess
