#include <algorithm>

#include "GUI/Shared/App/OpeningTracker.hpp"

using namespace Chess;

struct Line {
    uint64_t Hash; // final position
    const char* Name;
    uint64_t Pawns[2];
    uint8_t Pieces[2]; // material of each side, king included
};

// sorted by hash
static constexpr inline const Line Lines[] = {
#include "Chess/Data/Openings.inc"
};

static constexpr inline const std::size_t NumLines = sizeof(Lines) / sizeof(Lines[0]);

static uint64_t PawnReach(uint64_t pawns, bool white) noexcept {
    constexpr uint64_t notFileA = ~0x0101010101010101ull;
    constexpr uint64_t notFileH = ~0x8080808080808080ull;

    // every square the pawns could still get to, ignoring blockers
    for (int i = 0; i < 6; ++i) {
        pawns |= white
            ? (pawns >> 8) | ((pawns & notFileA) >> 9) | ((pawns & notFileH) >> 7)
            : (pawns << 8) | ((pawns & notFileA) << 7) | ((pawns & notFileH) << 9);
    }

    return pawns;
}

static bool CanReachAny(const Board& board) noexcept {
    uint64_t reach[2];
    int pawns[2], pieces[2];

    for (int color = 0; color < 2; ++color) {
        const uint64_t mask = board.GetPieceMask(color * 6);

        reach[color] = PawnReach(mask, color == 0);
        pawns[color] = NumBitsOn(mask);
        pieces[color] = NumBitsOn(board.GetOccupancyMap(static_cast<PieceColor>(color)));
    }

    // any line still possible
    return std::any_of(Lines, Lines + NumLines, [&](const Line& line) -> bool {
        for (int color = 0; color < 2; ++color) {
            if (line.Pawns[color] & ~reach[color]) return false;
            if (NumBitsOn(line.Pawns[color]) > pawns[color] || line.Pieces[color] > pieces[color]) return false;
        }

        return true;
    });
}

bool OpeningTracker::Listed(uint64_t hash) noexcept {
    const Line* line = std::lower_bound(Lines, Lines + NumLines, hash, [](const Line& l, uint64_t key) { return l.Hash < key; });
    return line != Lines + NumLines && line->Hash == hash;
}

void OpeningTracker::Update(const Board& board) noexcept {
    if (!m_Open) return;

    const Line* line = std::lower_bound(Lines, Lines + NumLines, board.GetHash(),
        [](const Line& l, uint64_t key) -> bool {
            return l.Hash < key;
        }
    );

    if (line != Lines + NumLines && line->Hash == board.GetHash()) m_Name = line->Name;
    // only a capture or pawn move can rule lines out
    if (board.GetHalfMoveClock() == 0) m_Open = CanReachAny(board);
}
