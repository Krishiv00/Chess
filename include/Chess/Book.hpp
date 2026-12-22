#pragma once

#include <cstddef>

#include "Chess/Board.hpp"

namespace Chess::Book {
    // random book move, false if not in book
    [[nodiscard]]
    bool Probe(const Board& board, Move& move);

    // plies in the longest book line, no position past this can be in the book
    [[nodiscard]]
    unsigned int MaxLinePly() noexcept;
}
