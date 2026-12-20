#include "Chess/Book.hpp"

#include <algorithm>
#include <random>

using namespace Chess;

struct Entry {
    uint64_t Hash;
    uint8_t StartSquare;
    uint8_t TargetSquare;
    uint16_t Flag;
};

// sorted by hash
static constexpr inline const Entry Table[] = {
#include "Chess/BookData.inc"
};

static constexpr inline const std::size_t TableSize = sizeof(Table) / sizeof(Table[0]);

static constexpr inline const unsigned int MaxBookPly = Table[0].Flag;

unsigned int Book::MaxLinePly() noexcept {
    return MaxBookPly;
}

bool Book::Probe(const Board& board, Move& move) {
    const uint64_t hash = board.GetHash();

    if (hash == 0ull) return false; // entry 0 is metadata

    // first entry with this hash
    const Entry* first = std::lower_bound(Table, Table + TableSize, hash, [](const Entry& entry, uint64_t key) {
        return entry.Hash < key;
    });

    if (first == Table + TableSize || first->Hash != hash) return false;

    std::size_t count = 1;
    while (first + count < Table + TableSize && first[count].Hash == hash) ++count;

    // random pick
    static thread_local std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<std::size_t> dist(0, count - 1);

    const Entry& selected = first[dist(rng)];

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
