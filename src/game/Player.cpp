#include "game/Player.hpp"

#include <cctype>
#include <utility>

namespace chess
{

std::string Player::defaultNameForColor(PieceColor color)
{
    return (color == PieceColor::White) ? "Player 1" : "Player 2";
}

std::string Player::normalizeName(const std::string& rawName)
{
    std::size_t start = 0;
    while (start < rawName.size() &&
           std::isspace(static_cast<unsigned char>(rawName[start])) != 0)
    {
        ++start;
    }

    std::size_t end = rawName.size();
    while (end > start &&
           std::isspace(static_cast<unsigned char>(rawName[end - 1])) != 0)
    {
        --end;
    }

    std::string trimmed = rawName.substr(start, end - start);
    if (trimmed.size() > MAX_NAME_LENGTH)
    {
        trimmed.resize(MAX_NAME_LENGTH);
    }
    return trimmed;
}

bool Player::areNamesEqualIgnoreCase(const std::string& firstRaw, const std::string& secondRaw)
{
    const std::string first = normalizeName(firstRaw);
    const std::string second = normalizeName(secondRaw);
    if (first.size() != second.size())
    {
        return false;
    }

    for (std::size_t i = 0; i < first.size(); ++i)
    {
        const auto ca = static_cast<unsigned char>(first[i]);
        const auto cb = static_cast<unsigned char>(second[i]);
        if (std::tolower(ca) != std::tolower(cb))
        {
            return false;
        }
    }
    return true;
}

bool Player::validateMultiplayerNames(const std::string& player1Raw,
                                      const std::string& player2Raw,
                                      std::string& outError)
{
    const std::string p1 = normalizeName(player1Raw);
    const std::string p2 = normalizeName(player2Raw);
    if (p1.empty() || p2.empty())
    {
        outError = "Both player names are required.";
        return false;
    }

    if (areNamesEqualIgnoreCase(p1, p2))
    {
        outError = "Player 1 and Player 2 names cannot be the same.";
        return false;
    }

    outError.clear();
    return true;
}

Player::Player(PieceColor color, std::string name)
    : m_color(color)
{
    setName(name);
}

PieceColor Player::getColor() const
{
    return m_color;
}

int Player::getPlayerNumber() const
{
    return (m_color == PieceColor::White) ? 1 : 2;
}

const std::string& Player::getName() const
{
    return m_name;
}

void Player::setName(const std::string& rawName)
{
    const std::string cleaned = normalizeName(rawName);
    m_name = cleaned.empty() ? defaultNameForColor(m_color) : cleaned;
}

std::string Player::getDisplayName() const
{
    return m_name;
}

std::string Player::getDisplayName(GameMode mode) const
{
    if (mode == GameMode::SinglePlayer)
    {
        return (m_color == PieceColor::White) ? "Player" : "Computer";
    }
    return m_name;
}

int Player::getScore() const
{
    return m_score;
}

const std::vector<PieceType>& Player::getCapturedPieces() const
{
    return m_capturedPieces;
}

void Player::addCapturedPiece(PieceType type, int pointValue)
{
    // King is priceless and can never be scored as a capture
    if (type == PieceType::King || pointValue <= 0)
    {
        return;
    }

    m_capturedPieces.push_back(type);
    m_score += pointValue;
}

void Player::restoreState(int score, std::vector<PieceType> capturedPieces)
{
    m_score = (score >= 0) ? score : 0;
    m_capturedPieces = std::move(capturedPieces);
}

void Player::reset()
{
    m_score = 0;
    m_capturedPieces.clear();
}

} // namespace chess
