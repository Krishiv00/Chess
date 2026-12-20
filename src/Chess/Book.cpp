#include "Chess/Book.hpp"

#include <algorithm>
#include <random>

using namespace Chess;

struct MoveEntry {
    uint64_t Hash;
    uint8_t StartSquare;
    uint8_t TargetSquare;
    uint16_t Flag;
};

// sorted by hash
static constexpr inline const MoveEntry MoveTable[] = {
#include "Chess/BookMoves.inc"
};

static constexpr inline const std::size_t MoveTableSize = sizeof(MoveTable) / sizeof(MoveTable[0]);

static constexpr inline const unsigned int MaxBookPly = MoveTable[0].Flag;

struct NameEntry {
    uint64_t Hash;
    const char* Name;
};

// sorted by hash
static constexpr inline const NameEntry NameTable[] = {
#include "Chess/Openings.inc"
};

static constexpr inline const std::size_t NameTableSize = sizeof(NameTable) / sizeof(NameTable[0]);

unsigned int Book::MaxLinePly() noexcept {
    return MaxBookPly;
}

std::string_view Book::Name(const Board& board) noexcept {
    const uint64_t hash = board.GetHash();

    const NameEntry* entry = std::lower_bound(NameTable, NameTable + NameTableSize, hash, [](const NameEntry& e, uint64_t key) {
        return e.Hash < key;
    });

    if (entry == NameTable + NameTableSize || entry->Hash != hash) return {};

    return entry->Name;
}

bool Book::Probe(const Board& board, Move& move) {
    const uint64_t hash = board.GetHash();

    if (hash == 0ull) return false; // entry 0 is metadata

    // first entry with this hash
    const MoveEntry* first = std::lower_bound(MoveTable, MoveTable + MoveTableSize, hash, [](const MoveEntry& entry, uint64_t key) {
        return entry.Hash < key;
    });

    if (first == MoveTable + MoveTableSize || first->Hash != hash) return false;

    std::size_t count = 1;
    while (first + count < MoveTable + MoveTableSize && first[count].Hash == hash) ++count;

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
