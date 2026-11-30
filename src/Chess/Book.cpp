#include "Chess/Book.hpp"

#include <algorithm>
#include <random>

using namespace Chess;

namespace {
    struct Entry {
        uint64_t Hash;
        uint8_t StartSquare;
        uint8_t TargetSquare;
        uint16_t Flag;
    };

    // sorted by hash
    constexpr Entry Table[] = {
    #include "Chess/BookData.inc"
    };

    constexpr std::size_t TableSize = sizeof(Table) / sizeof(Table[0]);
}

bool Book::Probe(const Board& board, Move& move) {
    const uint64_t hash = board.GetHash();

    // first entry with this hash
    const Entry* first = std::lower_bound(Table, Table + TableSize, hash, [](const Entry& entry, uint64_t key) {
        return entry.Hash < key;
    });

    if (first == Table + TableSize || first->Hash != hash) return false;

    std::size_t count = 1;
    while (first + count < Table + TableSize && first[count].Hash == hash) ++count;

    // randomly select one of the moves for this position
    static thread_local std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<std::size_t> dist(0, count - 1);

    const Entry& selected = first[dist(rng)];

    const MoveFlag stored = static_cast<MoveFlag>(selected.Flag);

    // a hash collision or an outdated book must never give us an illegal move, the flags come from the generator
    for (const Move legal : board.GetLegalMoves(selected.StartSquare)) {
        if (legal.TargetSquare != selected.TargetSquare) continue;

        if (isPromotion(legal.Flag) && (!isPromotion(stored) || PromotionPiece(legal.Flag) != PromotionPiece(stored))) continue;

        move = legal;
        return true;
    }

    return false;
}
