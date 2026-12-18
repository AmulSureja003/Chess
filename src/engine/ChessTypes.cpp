#include "engine/ChessTypes.hpp"

namespace chess
{

PieceColor oppositeColor(PieceColor color)
{
    return (color == PieceColor::White) ? PieceColor::Black : PieceColor::White;
}

} // namespace chess
