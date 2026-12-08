#pragma once
#include "ChessCommons.h"
namespace FEN {
    COLOUR LoadFEN(Board& board, const std::string& fen);
}
