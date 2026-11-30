#pragma once

#include "Chess/Board.hpp"

namespace Chess::Book {
    // a random book move for the position, false when the position isn't in the book
    [[nodiscard]]
    bool Probe(const Board& board, Move& move);
}
