#pragma once

#include <string_view>

#include "Chess/Board.hpp"

namespace Chess::Book {
    // random book move, false if not in book
    [[nodiscard]]
    bool Probe(const Board& board, Move& move);

    // name of the line that ends in this position, empty if none does
    [[nodiscard]]
    std::string_view Name(const Board& board) noexcept;

    // plies in the longest book line, no position past this can be in the book
    [[nodiscard]]
    unsigned int MaxLinePly() noexcept;
}
