#include "engine/Move.hpp"

namespace chess
{

bool Move::operator==(const Move& other) const
{
    return from == other.from &&
           to == other.to &&
           isCapture == other.isCapture &&
           isCastling == other.isCastling &&
           isEnPassant == other.isEnPassant &&
           isPromotion == other.isPromotion &&
           promotionType == other.promotionType;
}

bool Move::operator!=(const Move& other) const
{
    return !(*this == other);
}

} // namespace chess
