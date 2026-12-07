#pragma once

#include "Chess/Board.hpp"

namespace Chess::Book {
    // random book move, false if not in book
    [[nodiscard]]
    bool Probe(const Board& board, Move& move);
}
