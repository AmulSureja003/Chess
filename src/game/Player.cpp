#include "game/Player.hpp"

namespace chess
{

Player::Player(PieceColor color)
    : m_color(color)
{
}

PieceColor Player::getColor() const
{
    return m_color;
}

int Player::getPlayerNumber() const
{
    return (m_color == PieceColor::White) ? 1 : 2;
}

std::string Player::getDisplayName() const
{
    return getDisplayName(GameMode::Multiplayer);
}

std::string Player::getDisplayName(GameMode mode) const
{
    if (mode == GameMode::SinglePlayer)
    {
        return (m_color == PieceColor::White) ? "Player" : "Computer";
    }
    return (m_color == PieceColor::White) ? "Player 1" : "Player 2";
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
