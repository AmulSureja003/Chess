#pragma once

#include "engine/ChessTypes.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace chess
{

// Tracks one player's identity (Player 1 = White, Player 2 = Black), score, and captures
class Player
{
public:
    static constexpr std::size_t MAX_NAME_LENGTH = 24;

    static std::string defaultNameForColor(PieceColor color);
    static std::string normalizeName(const std::string& rawName);
    static bool areNamesEqualIgnoreCase(const std::string& firstRaw, const std::string& secondRaw);
    static bool validateMultiplayerNames(const std::string& player1Raw,
                                         const std::string& player2Raw,
                                         std::string& outError);

    explicit Player(PieceColor color, std::string name = {});

    PieceColor getColor() const;
    int getPlayerNumber() const;
    const std::string& getName() const;
    void setName(const std::string& rawName);
    std::string getDisplayName() const;
    std::string getDisplayName(GameMode mode) const;

    int getScore() const;
    const std::vector<PieceType>& getCapturedPieces() const;

    void addCapturedPiece(PieceType type, int pointValue);
    void restoreState(int score, std::vector<PieceType> capturedPieces);
    void reset();

private:
    PieceColor m_color;
    std::string m_name;
    int m_score = 0;
    std::vector<PieceType> m_capturedPieces;
};

} // namespace chess
