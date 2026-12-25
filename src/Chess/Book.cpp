#include "Chess/Book.hpp"

#include <algorithm>
#include <bit>
#include <random>

using namespace Chess;

// BookMoves.inc is made by scripts/opening_book_generator.cpp
struct MoveEntry {
    uint64_t Hash;
    uint8_t StartSquare;
    uint8_t TargetSquare;
    uint16_t Flag;
};

// sorted by hash
static constexpr inline const MoveEntry MoveTable[] = {
#include "Chess/Data/BookMoves.inc"
};

static constexpr inline const std::size_t MoveTableSize = sizeof(MoveTable) / sizeof(MoveTable[0]);

// entry 0 is metadata, its flag holds the longest line
static constexpr inline const unsigned int MaxBookPly = MoveTable[0].Flag;

unsigned int Book::MaxLinePly() noexcept {
    return MaxBookPly;
}

bool Book::Probe(const Board& board, Move& move) {
    if (board.GetHash() == 0ull) return false; // would match entry 0

    // first entry with this hash
    const MoveEntry* first = std::lower_bound(MoveTable, MoveTable + MoveTableSize, board.GetHash(),
        [](const MoveEntry& entry, uint64_t key) -> bool {
            return entry.Hash < key;
        }
    );

    if (first == MoveTable + MoveTableSize || first->Hash != board.GetHash()) return false;

    std::size_t count = 1;
    while (first + count < MoveTable + MoveTableSize && first[count].Hash == board.GetHash()) ++count;

    // random pick
    static thread_local std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<std::size_t> dist(0, count - 1);

    const MoveEntry& selected = first[dist(rng)];

    const MoveFlag stored = static_cast<MoveFlag>(selected.Flag);

    // collision / stale book must never give an illegal move
    for (const Move legal : board.GetLegalMoves(selected.StartSquare)) {
        if (legal.TargetSquare != selected.TargetSquare) continue;

        if (IsPromotion(legal.Flag) && (!IsPromotion(stored) || PromotionPiece(legal.Flag) != PromotionPiece(stored))) continue;

        move = legal;
        return true;
    }

    return false;
}
