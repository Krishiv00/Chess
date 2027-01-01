#include <bit>
#include <array>
#include <cstdlib>
#include <vector>

#include "Chess/Eval.hpp"
#include "Chess/MoveGen.hpp"

using namespace Chess;
using namespace Chess::Tables::Eval;

#pragma region Lookup Tables

namespace EvalLUTs {
    // squares ahead of a pawn on its and the adjacent files, no enemy pawn there = passed
    static uint64_t PassedPawn[2][64];
    // adjacent files of a file
    static uint64_t AdjacentFiles[8];
    // adjacent file squares on same rank or behind, for backward pawns
    static uint64_t BackSupport[2][64];
    // king zone: king + ring + 1 rank towards the enemy
    static uint64_t KingZone[2][64];
}

static void InitPassedPawnTable() {
    for (int sq = 0; sq < Ranks * Files; ++sq) {
        const int r = ToRank(sq);
        const int f = ToFile(sq);

        for (const int col : {0, 1}) {
            uint64_t mask = 0ull;

            const int step = col ? 1 : -1;

            for (int nr = r + step; nr >= 0 && nr < Ranks; nr += step) {
                for (int df = -1; df <= 1; ++df) {
                    const int nf = f + df;
                    if (nf >= 0 && nf < Files) mask |= IndexToMask(To2DIndex(nr, nf));
                }
            }

            EvalLUTs::PassedPawn[col][sq] = mask;
        }
    }
}

static void InitPawnHelperTables() {
    for (int f = 0; f < Files; ++f) {
        uint64_t m = 0ull;
        if (f > 0) m |= FileMask(f - 1);
        if (f < Files - 1) m |= FileMask(f + 1);
        EvalLUTs::AdjacentFiles[f] = m;
    }

    for (int sq = 0; sq < Ranks * Files; ++sq) {
        const int r = ToRank(sq);
        const int f = ToFile(sq);

        for (const int col : {0, 1}) {
            // behind: white = higher rank index, black = lower
            const int back = col ? -1 : 1;
            uint64_t support = 0ull;

            for (int nr = r; nr >= 0 && nr < Ranks; nr += back) {
                for (const int df : {-1, 1}) {
                    const int nf = f + df;
                    if (nf >= 0 && nf < Files) support |= IndexToMask(To2DIndex(nr, nf));
                }
            }

            EvalLUTs::BackSupport[col][sq] = support;

            // king zone: 3x3 + 1 rank towards the enemy
            const int fwd = col ? 1 : -1;
            uint64_t zone = MoveGen::LUTs::KingAttacks[sq] | IndexToMask(sq);

            const int zr = r + 2 * fwd;
            if (zr >= 0 && zr < Ranks) {
                for (int df = -1; df <= 1; ++df) {
                    const int nf = f + df;
                    if (nf >= 0 && nf < Files) zone |= IndexToMask(To2DIndex(zr, nf));
                }
            }

            EvalLUTs::KingZone[col][sq] = zone;
        }
    }
}

// what the mix of pieces is worth beyond their sum, for one side
[[nodiscard]]
static Score SideImbalance(const int* own, const int* theirs) noexcept {
    Score s;

    for (int i = 0, o = 0, x = 0; i < 5; ++i) {
        for (int j = 0; j <= i; ++j, ++o) {
            s += ImbalanceOwn[o] * (own[i] * own[j]);
            if (j < i) s += ImbalanceTheirs[x++] * (own[i] * theirs[j]);
        }
    }

    return s;
}

// piece counts a game can have without extra promotions, in piece type order
static constexpr inline const int MaterialRange[5] = {9, 3, 3, 3, 2};
static constexpr inline const int MaterialKeys = 9 * 3 * 3 * 3 * 2;

// white minus black for every such pair of armies, so it is worked out only once
static Score MaterialTable[MaterialKeys][MaterialKeys];

static void InitMaterialTable() noexcept {
    const auto decode = [](int key, int* counts) {
        for (int t = 4; t >= 0; --t) {
            counts[t] = key % MaterialRange[t];
            key /= MaterialRange[t];
        }
        };

    for (int w = 0; w < MaterialKeys; ++w) {
        for (int b = 0; b < MaterialKeys; ++b) {
            int white[5], black[5];
            decode(w, white);
            decode(b, black);

            MaterialTable[w][b] = SideImbalance(white, black) - SideImbalance(black, white);
        }
    }
}

[[nodiscard]]
static Score MaterialImbalance(const uint64_t* pm) noexcept {
    int counts[2][5];
    int key[2]{};
    bool tabled = true;

    for (int c = 0; c < 2; ++c) {
        for (int t = 0; t < 5; ++t) {
            counts[c][t] = NumBitsOn(pm[c * Idx::Black + t]);
            tabled &= counts[c][t] < MaterialRange[t];
            key[c] = key[c] * MaterialRange[t] + counts[c][t];
        }
    }

    if (tabled) return MaterialTable[key[0]][key[1]];

    return SideImbalance(counts[0], counts[1]) - SideImbalance(counts[1], counts[0]);
}

// king and pawn against king, solved once at startup. squares are seen with white owning the pawn
namespace KPK {
    // side, pawn on files a-d and ranks 2-7, two kings
    constexpr int Size = 2 * 24 * 64 * 64;

    uint64_t Wins[Size / 64];

    enum : uint8_t { Unknown, Invalid, Draw, Win };

    // white pawn on files a-d only, the other half mirrors onto it
    constexpr int Index(int wk, int pawn, int bk, bool whiteToMove) noexcept {
        const int p = (ToRank(pawn) - 1) * 4 + ToFile(pawn);
        return ((((whiteToMove ? 0 : 1) * 24 + p) * 64 + wk) * 64) + bk;
    }

    // what can be said without looking at any move
    uint8_t Classify(int wk, int pawn, int bk, bool whiteToMove) noexcept {
        const uint64_t wkAtt = MoveGen::LUTs::KingAttacks[wk];
        const uint64_t bkAtt = MoveGen::LUTs::KingAttacks[bk];
        const uint64_t pawnAtt = MoveGen::LUTs::PawnAttacks[0][pawn];

        if (wk == bk || wk == pawn || bk == pawn || (wkAtt & IndexToMask(bk))) return Invalid;
        if (whiteToMove && (pawnAtt & IndexToMask(bk))) return Invalid;

        if (whiteToMove) {
            // promotes safely
            const int promo = pawn - Files;
            if (
                ToRank(pawn) == 1 && wk != promo && bk != promo &&
                (!(bkAtt & IndexToMask(promo)) || (wkAtt & IndexToMask(promo)))
            ) {
                return Win;
            }
        } else {
            // stalemate, or the pawn just falls
            if (!(bkAtt & ~(wkAtt | pawnAtt))) return Draw;
            if ((bkAtt & IndexToMask(pawn)) && !(wkAtt & IndexToMask(pawn))) return Draw;
        }

        return Unknown;
    }

    // white needs one winning move, black needs one drawing move
    uint8_t Resolve(const std::vector<uint8_t>& table, int wk, int pawn, int bk, bool whiteToMove) noexcept {
        bool unknown = false;
        bool win = false;
        bool draw = false;

        const auto visit = [&](uint8_t result) {
            unknown |= result == Unknown;
            win |= result == Win;
            draw |= result == Draw;
            };

        for (uint64_t m = MoveGen::LUTs::KingAttacks[whiteToMove ? wk : bk]; m; m &= m - 1) {
            const int to = MaskToIndex(m);

            // illegal king moves land on Invalid entries, which count for nothing
            visit(table[whiteToMove ? Index(to, pawn, bk, false) : Index(wk, pawn, to, true)]);
        }

        if (whiteToMove && ToRank(pawn) > 1) {
            const int push = pawn - Files;

            if (push != wk && push != bk) {
                visit(table[Index(wk, push, bk, false)]);

                const int twice = push - Files;
                if (ToRank(pawn) == 6 && twice != wk && twice != bk) visit(table[Index(wk, twice, bk, false)]);
            }
        }

        if (whiteToMove) return win ? Win : (unknown ? Unknown : Draw);
        return draw ? Draw : (unknown ? Unknown : Win);
    }
}

static void InitKPK() noexcept {
    using namespace KPK;

    std::vector<uint8_t> table(Size, Invalid);

    const auto forAll = [](auto&& visit) {
        for (int rank = 1; rank <= 6; ++rank) {
            for (int file = 0; file < 4; ++file) {
                for (int wk = 0; wk < 64; ++wk) {
                    for (int bk = 0; bk < 64; ++bk) {
                        for (const bool stm : {true, false}) visit(wk, To2DIndex(rank, file), bk, stm);
                    }
                }
            }
        }
        };

    forAll([&](int wk, int pawn, int bk, bool stm) { table[Index(wk, pawn, bk, stm)] = Classify(wk, pawn, bk, stm); });

    for (bool changed = true; changed;) {
        changed = false;

        forAll([&](int wk, int pawn, int bk, bool stm) {
            uint8_t& entry = table[Index(wk, pawn, bk, stm)];
            if (entry != Unknown) return;

            entry = Resolve(table, wk, pawn, bk, stm);
            changed |= entry != Unknown;
            });
    }

    // whatever never resolved can't be forced, so it is a draw
    for (int i = 0; i < Size; ++i) {
        if (table[i] == Win) Wins[i / 64] |= 1ull << (i % 64);
    }
}

[[nodiscard]]
static bool KpkIsWin(int whiteKing, int pawn, int blackKing, bool whiteToMove) noexcept {
    using namespace KPK;

    if (ToFile(pawn) >= 4) {
        whiteKing ^= 7;
        pawn ^= 7;
        blackKing ^= 7;
    }

    const int i = Index(whiteKing, pawn, blackKing, whiteToMove);

    return (Wins[i / 64] >> (i % 64)) & 1u;
}

void Eval::Init() {
    InitPassedPawnTable();
    InitPawnHelperTables();
    InitKPK();
    InitMaterialTable();
}

#pragma region Eval Helpers

// king steps between two squares
static constexpr auto Distances = [] {
    std::array<std::array<uint8_t, 64>, 64> table{};

    for (int a = 0; a < 64; ++a) {
        for (int b = 0; b < 64; ++b) {
            const int ranks = a / 8 > b / 8 ? a / 8 - b / 8 : b / 8 - a / 8;
            const int files = a % 8 > b % 8 ? a % 8 - b % 8 : b % 8 - a % 8;
            table[a][b] = static_cast<uint8_t>(ranks > files ? ranks : files);
        }
    }

    return table;
}();

[[nodiscard]]
static constexpr inline int ChebDist(int a, int b) noexcept {
    return Distances[a][b];
}

[[nodiscard]]
static constexpr inline int ManhattanDist(int a, int b) noexcept {
    return std::abs(ToRank(a) - ToRank(b)) + std::abs(ToFile(a) - ToFile(b));
}

static constexpr inline const uint64_t FileA = 0x0101010101010101ull;
static constexpr inline const uint64_t FileH = 0x8080808080808080ull;

static constexpr inline const uint64_t LightSquaresMask = 0xAA55AA55AA55AA55ull;
static constexpr inline const uint64_t QueenWing = 0x0F0F0F0F0F0F0F0Full;
static constexpr inline const uint64_t CenterFilesMask = 0x3C3C3C3C3C3C3C3Cull;
static constexpr inline const uint64_t CenterSquares = (1ull << 27) | (1ull << 28) | (1ull << 35) | (1ull << 36); // d5 e5 d4 e4

static constexpr inline const uint64_t OutpostRanks[2] = {0x000000FFFFFF0000ull, 0x0000FFFFFF000000ull};
static constexpr inline const uint64_t KingCamp[2] = {~0x0000000000FFFFFFull, 0x000000FFFFFFFFFFull};
static constexpr inline const uint64_t KingFlank[8] = {
    0x0707070707070707ull, 0x0F0F0F0F0F0F0F0Full, 0x0F0F0F0F0F0F0F0Full, 0x3C3C3C3C3C3C3C3Cull,
    0x3C3C3C3C3C3C3C3Cull, 0xF0F0F0F0F0F0F0F0ull, 0xF0F0F0F0F0F0F0F0ull, 0xE0E0E0E0E0E0E0E0ull
};

[[nodiscard]]
static inline Score MobilityScore(int pt, int n) noexcept {
    switch (pt) {
    case 0: return KnightMobility[n];
    case 1: return BishopMobility[n];
    case 2: return RookMobility[n];
    default: return QueenMobility[n];
    }
}

[[nodiscard]]
static inline int NonPawnMaterial(const uint64_t* pm, int c) noexcept {
    return (
        300 * (NumBitsOn(pm[c * Idx::Black + Idx::Bishop]) + NumBitsOn(pm[c * Idx::Black + Idx::Knight])) +
        500 * NumBitsOn(pm[c * Idx::Black + Idx::Rook]) + 900 * NumBitsOn(pm[c * Idx::Black + Idx::Queen])
    );
}

[[nodiscard]]
static constexpr inline bool IsLightSquare(int sq) noexcept {
    return ((ToRank(sq) + ToFile(sq)) & 1) == 0;
}

[[nodiscard]]
static constexpr inline int Advance(int c, int sq) noexcept {
    return c ? ToRank(sq) : (Ranks - 1 - ToRank(sq));
}

[[nodiscard]]
static constexpr inline uint64_t Forward(int c, uint64_t bb) noexcept {
    return c ? (bb << 8) : (bb >> 8);
}

[[nodiscard]]
static constexpr inline uint64_t ForwardFill(int c, uint64_t b) noexcept {
    if (c) {
        b |= b << 8; b |= b << 16; b |= b << 32;
    } else {
        b |= b >> 8; b |= b >> 16; b |= b >> 32;
    }

    return b;
}

[[nodiscard]]
static constexpr inline uint64_t PawnAttacksBB(int c, uint64_t pawns) noexcept {
    return (
        c ? (((pawns & ~FileA) << 7) | ((pawns & ~FileH) << 9))
        : (((pawns & ~FileA) >> 9) | ((pawns & ~FileH) >> 7))
    );
}

[[nodiscard]]
static constexpr inline uint64_t PawnDoubleAttacksBB(int c, uint64_t pawns) noexcept {
    return (
        c ? (((pawns & ~FileA) << 7) & ((pawns & ~FileH) << 9))
        : (((pawns & ~FileA) >> 9) & ((pawns & ~FileH) >> 7))
    );
}

static Score EvalPawnsAndKing(const Board& b, int c, uint64_t& passedOut, uint8_t& spaceOut) noexcept {
    const bool black = c == 1;
    const int off = c * Idx::Black;
    const int e = c ^ 1;

    const uint64_t pawns = b.GetPieceMasks()[off + Idx::Pawn];
    const uint64_t enemyPawns = b.GetPieceMasks()[e * Idx::Black + Idx::Pawn];

    Score s;
    int fileCounts[Files] = {};
    int passedOnFile[Files] = {};
    uint64_t passed = 0ull;

    for (uint64_t tmp = pawns; tmp; tmp &= tmp - 1) {
        const int sq = MaskToIndex(tmp);
        const int f = ToFile(sq);
        const int adv = Advance(c, sq);

        ++fileCounts[f];

        // the same square is worth something else depending on where the kings are
        s += PawnOwnKing[adv * 8 + std::abs(f - ToFile(MaskToIndex(b.GetPieceMasks()[off + Idx::King])))];
        s += PawnEnemyKing[adv * 8 + std::abs(f - ToFile(MaskToIndex(b.GetPieceMasks()[e * Idx::Black + Idx::King])))];

        // material + piece square table
        s += PieceValue[0] + Score(Tables::Pst::Mg(0, sq, black), Tables::Pst::Eg(0, sq, black));

        // passed
        const bool isPassed = !(EvalLUTs::PassedPawn[c][sq] & enemyPawns);
        if (isPassed) {
            passed |= IndexToMask(sq);
            ++passedOnFile[f];
        }

        // opposed, isolated, supported, phalanx
        const uint64_t frontFile = EvalLUTs::PassedPawn[c][sq] & FileMask(f);
        const bool opposed = (frontFile & enemyPawns) != 0;
        const bool isolated = !(EvalLUTs::AdjacentFiles[f] & pawns);

        const uint64_t sameRankNeighbours =
            ((f > 0) ? IndexToMask(sq - 1) : 0ull) | ((f < Files - 1) ? IndexToMask(sq + 1) : 0ull);

        const bool supported = (MoveGen::LUTs::PawnAttacks[e][sq] & pawns) != 0;
        const bool phalanx = (sameRankNeighbours & pawns) != 0;

        if (isolated) {
            if (!opposed) s += IsolatedOpen; // isolated on a half open file = target
        } else if (!opposed && !(EvalLUTs::BackSupport[c][sq] & pawns)) {
            // backward: no pawn can come up beside it and the stop square is attacked
            const int stop = sq + (black ? Files : -Files);
            if (MoveGen::LUTs::PawnAttacks[c][stop] & enemyPawns) s += BackwardOpen;
        }

        if (supported) s += Supported[adv];
        if (phalanx) s += Phalanx[adv];

        {
            // not passed yet, but has at least as many helpers as enemy stoppers, a pawn break can make it a passer
            if (!isPassed && !opposed && adv >= 3) {
                const int sentries = NumBitsOn(EvalLUTs::PassedPawn[c][sq] & EvalLUTs::AdjacentFiles[f] & enemyPawns);
                const int helpers = NumBitsOn(EvalLUTs::BackSupport[c][sq] & pawns);

                if (sentries >= 1 && helpers >= sentries) s += Candidate[adv];
            }
        }

        if (isPassed) {
            s += PassedFile[f];
            // far from the enemy king sideways = a decoy it can't easily catch
            s += PasserOutside[std::abs(f - ToFile(MaskToIndex(b.GetPieceMasks()[e * Idx::Black + Idx::King])))];
        }

        if (MoveGen::LUTs::PawnAttacks[c][sq] & enemyPawns) s += Lever[adv];
    }

    // doubled pawns
    for (int f = 0; f < Files; ++f) {
        const int count = fileCounts[f];
        if (count < 2) continue;

        const int doubled = count - 1;
        const int passedDoubled = std::min(doubled, passedOnFile[f]);
        const int normalDoubled = doubled - passedDoubled;

        s += Doubled * normalDoubled + DoubledPassed * passedDoubled;
    }

    // king: pst + shelter and storm
    {
        const int kingSq = MaskToIndex(b.GetPieceMasks()[off + Idx::King]);

        s += Score(Tables::Pst::Mg(5, kingSq, black), Tables::Pst::Eg(5, kingSq, black));

        // shelter and storm, cached with the pawns since only pawns and this king matter
        const int kingRank = ToRank(kingSq);
        const uint64_t notBehind = black ? (~0ull << (kingRank * Files)) : (~0ull >> ((Ranks - 1 - kingRank) * Files));
        const int centre = std::clamp(ToFile(kingSq), 1, Files - 2);

        // rank of the pawn closest to the king's side of the board, 0 if there is none
        const auto nearest = [c, black](uint64_t bb) {
            if (!bb) return 0;
            const int sq = black ? MaskToIndex(bb) : 63 - std::countl_zero(bb);
            return std::clamp(Advance(c, sq), 1, 6);
            };

        for (int f = centre - 1; f <= centre + 1; ++f) {
            const uint64_t file = FileMask(f) & notBehind;
            const int d = std::min(f, Files - 1 - f);
            const int mine = nearest(pawns & file);
            const int theirs = nearest(enemyPawns & file);

            s += Shelter[d][mine];
            s += (mine && theirs == mine + 1) ? BlockedStorm[d][theirs] : Storm[d][theirs];
        }
    }

    // king to the nearest pawn of each side, 0 = that side has none
    {
        const int kingSq = MaskToIndex(b.GetPieceMasks()[off + Idx::King]);

        const auto nearest = [kingSq](uint64_t set) {
            int best = set ? 7 : 0;
            for (; set; set &= set - 1) best = std::min(best, ChebDist(kingSq, MaskToIndex(set)));
            return best;
            };

        s += KingOwnPawnDist[nearest(pawns)];
        s += KingEnemyPawnDist[nearest(enemyPawns)];
    }

    {
        // central squares of our half that no pawn of ours can ever cover again
        const uint64_t camp = CenterFilesMask & (c ? 0x00000000FFFF0000ull : 0x0000FFFF00000000ull);
        s += CampHole * NumBitsOn(camp & ~ForwardFill(c, PawnAttacksBB(c, pawns)));
    }

    {
        unsigned int files = 0u;

        for (uint64_t m = pawns; m; m &= m - 1) {
            const int sq = MaskToIndex(m);
            const int rank = Advance(c, sq);

            files |= 1u << ToFile(sq);

            const int stop = black ? sq + Files : sq - Files;
            if ((rank == 4 || rank == 5) && (enemyPawns & (1ull << stop))) s += BlockedPawnAdvanced[rank - 4];
        }

        // pawn islands
        s += PawnIsland * NumBitsOn(static_cast<uint64_t>(files & ~(files << 1)));

        // pawnless flank
        const uint64_t flank = ToFile(MaskToIndex(b.GetPieceMasks()[off + Idx::King])) < 4 ? QueenWing : ~QueenWing;
        if (!((pawns | enemyPawns) & flank)) s += PawnlessFlank;

        // central squares behind the front that enemy pawns don't cover
        const uint64_t zone = CenterFilesMask & (black ? 0x00000000FFFFFF00ull : 0x00FFFFFF00000000ull);
        spaceOut = static_cast<uint8_t>(NumBitsOn(zone & ~pawns & ~PawnAttacksBB(e, enemyPawns)));
    }

    passedOut = passed;
    return s;
}

[[nodiscard]]
static Eval::PawnTable::Entry BuildPawnEntry(const Board& b) noexcept {
    Eval::PawnTable::Entry entry;

    Score total = EvalPawnsAndKing(b, 0, entry.Passed[0], entry.Space[0]);
    total -= EvalPawnsAndKing(b, 1, entry.Passed[1], entry.Space[1]);

    entry.Mg = static_cast<int16_t>(total.mg());
    entry.Eg = static_cast<int16_t>(total.eg());

    return entry;
}

struct AttackMaps {
    // squares attacked by a piece type of a color
    uint64_t byPiece[2][6]{};
    // squares attacked by anything of a color
    uint64_t all[2]{};
    // squares attacked at least twice by a color
    uint64_t twice[2]{};
};

static Score EvalPassers(
    const Board& b, int c, uint64_t passed, uint64_t occ, bool enemyToMove, const AttackMaps& am
) noexcept {
    if (!passed) return Score();

    const bool black = c == 1;
    const int e = c ^ 1;
    const uint64_t* pm = b.GetPieceMasks();

    const int ownKing = MaskToIndex(pm[c * Idx::Black + Idx::King]);
    const int oppKing = MaskToIndex(pm[e * Idx::Black + Idx::King]);

    // enemy has only king + pawns, only its king can stop a passer
    const bool onlyKingDefends = !(pm[e * Idx::Black + Idx::Bishop] | pm[e * Idx::Black + Idx::Knight] | pm[e * Idx::Black + Idx::Rook] | pm[e * Idx::Black + Idx::Queen]);

    const uint64_t ownOcc = b.GetOccupancyMap(static_cast<PieceColor>(c));
    const uint64_t enemyOcc = b.GetOccupancyMap(static_cast<PieceColor>(e));
    const uint64_t rooksAndQueens = pm[Idx::Rook] | pm[Idx::Queen] | pm[Idx::Black + Idx::Rook] | pm[Idx::Black + Idx::Queen];

    Score s;

    for (uint64_t tmp = passed; tmp; tmp &= tmp - 1) {
        const int sq = MaskToIndex(tmp);
        const int f = ToFile(sq);
        const int adv = Advance(c, sq);

        const uint64_t front = EvalLUTs::PassedPawn[c][sq] & FileMask(f);
        const int stop = sq + (black ? Files : -Files);

        // smaller if something sits on the path ahead
        int pct = 100;
        if (occ & IndexToMask(stop)) pct = PassedBlockedPct;
        else if (front & occ) pct = PassedBehindPct;

        s += PassedBase[adv] * pct / 100;
        s += PasserOwnKing[adv * 8 + ChebDist(MaskToIndex(pm[c * Idx::Black + Idx::King]), sq)];
        s += PasserEnemyKing[adv * 8 + ChebDist(oppKing, sq)];

        if (occ & enemyOcc & IndexToMask(stop)) s += PasserBlocker[static_cast<int>(b.GetPieceAt(stop).Type)];

        // king distance to the stop square: far enemy king / close own king matters
        // more the further the pawn is
        if (adv >= 3) {
            const int w = 5 * adv - 13;
            const int oppD = ChebDist(oppKing, stop);
            const int ownD = ChebDist(ownKing, stop);

            s += (KingProxOpp * (oppD * w) - KingProxOwn * (ownD * w)) / 16;

            {
                // free to advance: stop square empty, fewer enemy attackers on the path is better,
                // rooks / queens behind the pawn x-ray the whole path
                const uint64_t stopMask = IndexToMask(stop);

                if (!(occ & stopMask)) {
                    const uint64_t behind = EvalLUTs::PassedPawn[e][sq] & FileMask(f);

                    uint64_t unsafe = EvalLUTs::PassedPawn[c][sq];
                    if (!(enemyOcc & behind & rooksAndQueens)) unsafe &= am.all[e] | enemyOcc;

                    Score k = !unsafe ? PathFree : !(unsafe & front) ? PathClear : Score();

                    // own rook / queen behind the pawn, or stop square covered
                    if ((ownOcc & behind & rooksAndQueens) || (am.all[c] & stopMask)) k += PathDefended;

                    s += k * w / PathDiv;
                }
            }
        }

        // rule of the square: only the enemy king could stop it and it's out of reach
        if (onlyKingDefends && !(front & occ)) {
            int steps = Ranks - 1 - adv;
            if (adv == 1) --steps; // double push

            const int promoSq = black ? (Ranks * (Ranks - 1) + f) : f;
            const int kingDist = ChebDist(oppKing, promoSq) - (enemyToMove ? 1 : 0);

            if (kingDist > steps) s += Unstoppable;
        }
    }

    return s;
}

static Score EvalPieces(
    const Board& b, uint64_t occW, uint64_t occB, uint64_t occ, const uint64_t* passed, AttackMaps& am
) noexcept {
    const uint64_t* pm = b.GetPieceMasks();
    const uint64_t colorOcc[2] = {occW, occB};
    const uint64_t allPawns = pm[Idx::Pawn] | pm[Idx::Black + Idx::Pawn];

    am.byPiece[0][Idx::Pawn] = PawnAttacksBB(0, pm[Idx::Pawn]);
    am.byPiece[1][Idx::Pawn] = PawnAttacksBB(1, pm[Idx::Black + Idx::Pawn]);

    int kingSq[2];
    // everything attacked so far by a color
    uint64_t running[2];

    // attack maps start with pawns and kings
    for (int c = 0; c < 2; ++c) {
        kingSq[c] = MaskToIndex(pm[c * Idx::Black + Idx::King]);
        am.byPiece[c][Idx::King] = MoveGen::LUTs::KingAttacks[kingSq[c]];

        running[c] = am.byPiece[c][Idx::Pawn] | am.byPiece[c][Idx::King];
        am.twice[c] = (am.byPiece[c][Idx::Pawn] & am.byPiece[c][Idx::King]) | PawnDoubleAttacksBB(c, pm[c * Idx::Black + Idx::Pawn]);
    }

    // squares an enemy pawn can ever attack
    const uint64_t pawnSpan[2] = {ForwardFill(0, am.byPiece[0][Idx::Pawn]), ForwardFill(1, am.byPiece[1][Idx::Pawn])};
    // blocked pawns
    const uint64_t blockedPawns[2] = {pm[Idx::Pawn] & (occ << 8), pm[Idx::Black + Idx::Pawn] & (occ >> 8)};

    // mobility squares: not own pieces, not enemy pawn controlled
    uint64_t mobilityArea[2];

    // king attack info, by the attacked side
    int attackers[2] = {};
    int units[2] = {};

    Score total;

    // piece terms for both sides
    for (int c = 0; c < 2; ++c) {
        const int off = c * Idx::Black;
        const int e = c ^ 1;
        const uint64_t myOcc = colorOcc[c];
        const uint64_t enemyPawnAttacks = am.byPiece[e][Idx::Pawn];

        const uint64_t area = ~myOcc & ~enemyPawnAttacks;
        mobilityArea[c] = area;

        // mobility also counts squares our pieces can trade on, and sees through queens (rooks through
        // each other as well)
        const uint64_t mobArea = ~(enemyPawnAttacks | blockedPawns[c] | pm[off + Idx::King] | pm[off + Idx::Queen]);
        const uint64_t xrayOcc = occ & ~(pm[Idx::Queen] | pm[Idx::Black + Idx::Queen]);

        const uint64_t zone = EvalLUTs::KingZone[e][kingSq[e]];

        // outposts: enemy half, defended by our pawn, no enemy pawn can attack
        const uint64_t outposts = OutpostRanks[c] & am.byPiece[c][Idx::Pawn] & ~pawnSpan[e];

        Score s;

        // attack counts are kept for the king danger and threats below
        const auto addAttacks = [&](int pt, uint64_t atk) {
            am.byPiece[c][pt] |= atk;
            am.twice[c] |= running[c] & atk;
            running[c] |= atk;
            };

        const auto noteZone = [&](uint64_t atk, int weight = 0) {
            if (atk & zone) {
                ++attackers[e];
                units[e] += weight;
            }
            };

        // bishop + knight shared terms
        const auto minorTerms = [&](int sq, uint64_t atk, bool bishop) {
            const uint64_t sqMask = IndexToMask(sq);

            if (outposts & sqMask) s += bishop ? BishopOutpost : KnightOutpost;
            else if (outposts & atk & ~myOcc) s += bishop ? BishopReach : KnightReach;

            {
                // behind a pawn is safe
                if (Forward(c, sqMask) & allPawns) s += MinorBehind;

            }
            };

        // bishops
        for (uint64_t tmp = pm[off + Idx::Bishop]; tmp; tmp &= tmp - 1) {
            const int sq = MaskToIndex(tmp);
            const uint64_t atk = MoveGen::MagicBitboard::DiagonalAttacks(sq, occ);
            addAttacks(1, atk);

            s += MobilityScore(1, NumBitsOn(MoveGen::MagicBitboard::DiagonalAttacks(sq, xrayOcc) & mobArea));

            noteZone(atk);

            {
                minorTerms(sq, atk, true);

                // bad bishop: own pawns on its color, worse if the central ones are blocked
                const int sameColor = NumBitsOn(pm[off + Idx::Pawn] & (IsLightSquare(sq) ? LightSquaresMask : ~LightSquaresMask));
                s += BadBishop * (sameColor * (1 + NumBitsOn(blockedPawns[c] & CenterFilesMask)));

                // long diagonal bishop seeing both center squares through pawns
                if (NumBitsOn(MoveGen::MagicBitboard::DiagonalAttacks(sq, allPawns) & CenterSquares) >= 2) s += LongDiagonal;

            }
        }

        // knights
        for (uint64_t tmp = pm[off + Idx::Knight]; tmp; tmp &= tmp - 1) {
            const int sq = MaskToIndex(tmp);
            const uint64_t atk = MoveGen::LUTs::KnightAttacks[sq];
            addAttacks(2, atk);

            s += MobilityScore(0, NumBitsOn(atk & mobArea));

            minorTerms(sq, atk, false);

            noteZone(atk, UnitKnight);
        }

        // rooks
        for (uint64_t tmp = pm[off + Idx::Rook]; tmp; tmp &= tmp - 1) {
            const int sq = MaskToIndex(tmp);
            const uint64_t atk = MoveGen::MagicBitboard::OrthogonalAttacks(sq, occ);
            addAttacks(3, atk);

            s += MobilityScore(2, NumBitsOn(MoveGen::MagicBitboard::OrthogonalAttacks(sq, xrayOcc & ~pm[off + Idx::Rook]) & mobArea));

            // open / semi open file
            const uint64_t file = FileMask(ToFile(sq));
            const bool noMine = !(file & pm[off + Idx::Pawn]);
            const bool noOpp = !(file & pm[e * Idx::Black + Idx::Pawn]);
            if (noMine && noOpp) s += RookOpen;
            else if (noMine) s += RookSemi;

            {
                // trapped by own king, worse without castling rights
                if (!noMine && NumBitsOn(atk & area) <= 3) {
                    const int kf = ToFile(kingSq[c]);
                    if ((kf < 4) == (ToFile(sq) < kf)) {
                        const bool canCastle = ((b.GetCastlingRights() >> (2 * c)) & 3) != 0;
                        s += TrappedRook * (canCastle ? 1 : 2);
                    }
                }

                // behind our own passed pawn
                if (passed[c] & EvalLUTs::PassedPawn[c][sq] & file) s += RookBehindPasser;
            }

            noteZone(atk, UnitRook);
        }

        // queens
        for (uint64_t tmp = pm[off + Idx::Queen]; tmp; tmp &= tmp - 1) {
            const int sq = MaskToIndex(tmp);
            const uint64_t atk = MoveGen::MagicBitboard::CombinedAttacks(sq, occ);
            addAttacks(4, atk);

            s += MobilityScore(3, NumBitsOn(atk & mobArea));

            noteZone(atk);
        }

        if (c == 0) total += s;
        else total -= s;
    }

    for (int c = 0; c < 2; ++c) {
        am.all[c] = am.byPiece[c][Idx::Pawn] | am.byPiece[c][Idx::Bishop] | am.byPiece[c][Idx::Knight] |
            am.byPiece[c][Idx::Rook] | am.byPiece[c][Idx::Queen] | am.byPiece[c][Idx::King];
    }

    // king danger, threats, space, from attacker c's view
    for (int c = 0; c < 2; ++c) {
        const int e = c ^ 1;
        const int off = c * Idx::Black;
        const int eoff = e * Idx::Black;

        Score s; // positive = good for c

        // king safety
        // collect attack units against their king, then scale by how many
        // pieces joined in, a lone attacker counts for little
        {
            // safe checks: squares one of our pieces could check from that the enemy
            // doesn't control
            const uint64_t safe = ~colorOcc[c] & ~am.all[e];

            const uint64_t knightChecks = MoveGen::LUTs::KnightAttacks[kingSq[e]];
            const uint64_t bishopChecks = MoveGen::MagicBitboard::DiagonalAttacks(kingSq[e], occ);
            const uint64_t rookChecks = MoveGen::MagicBitboard::OrthogonalAttacks(kingSq[e], occ);

            {
                // counted directly, so checks also matter with few attackers
                const uint64_t checks[4] = {
                    am.byPiece[c][Idx::Bishop] & bishopChecks, am.byPiece[c][Idx::Knight] & knightChecks,
                    am.byPiece[c][Idx::Rook] & rookChecks, am.byPiece[c][Idx::Queen] & (bishopChecks | rookChecks)
                };

                for (int i = 0; i < 4; ++i) {
                    if (checks[i] & safe) s += SafeCheck[i];
                    else if (checks[i] & ~colorOcc[c]) s += UnsafeCheck[i];
                }
            }

            {
                // squares next to the king we hit that the defender barely covers (only king or queen,
                // not twice)
                const uint64_t zone = EvalLUTs::KingZone[e][kingSq[e]];
                const uint64_t weakRing =
                    zone & am.all[c] & ~am.twice[e] & (~am.all[e] | am.byPiece[e][Idx::King] | am.byPiece[e][Idx::Queen]);

                units[e] += WeakRingUnit * NumBitsOn(weakRing);

                // knight / bishop covering the king's squares weakens the attack
                if (am.byPiece[e][Idx::Knight] & am.byPiece[e][Idx::King]) units[e] += KnightDefUnit;
                if (am.byPiece[e][Idx::Bishop] & am.byPiece[e][Idx::King]) units[e] += BishopDefUnit;

                // attacks on the king's flank, in the defender's half
                const uint64_t flank = am.all[c] & KingFlank[ToFile(kingSq[e])] & KingCamp[e];
                const int flankAttacks = NumBitsOn(flank) + NumBitsOn(flank & am.twice[c]);
                s += FlankAttack * flankAttacks;
            }
        }

        // king danger
        int danger = units[e] * AttackerScale[std::min(attackers[e], 8)] / 100;

        // no queen = much weaker king attack
        if (!pm[off + Idx::Queen]) danger = danger * QueenlessPct / 100;

        danger = std::clamp(danger, 0, DangerCap);

        total += (c == 0) ? Score(danger, 0) : Score(-danger, 0);

        // undefended pieces invite double attacks
        s += LoosePiece * NumBitsOn((pm[off + Idx::Bishop] | pm[off + Idx::Knight] | pm[off + Idx::Rook]) & ~am.all[c]);

        {
            // pawns rammed head to head close the position: good for knights, bad for bishops
            const int rams = NumBitsOn(Forward(0, pm[Idx::Pawn]) & pm[Idx::Black + Idx::Pawn]);
            s += KnightPerRam * (rams * NumBitsOn(pm[off + Idx::Knight]));
        }

        {
            const uint64_t zone = EvalLUTs::KingZone[c][kingSq[c]];

            // holes of a color our bishop no longer guards while theirs still does
            for (const uint64_t color : {LightSquaresMask, ~LightSquaresMask}) {
                if (!(pm[off + Idx::Bishop] & color) && (pm[eoff + Idx::Bishop] & color)) {
                    s += KingColorHole * NumBitsOn(zone & color & ~am.byPiece[c][Idx::Pawn]);
                }
            }

            // minors and rooks standing next to their king
            s += KingDefenders[std::min(NumBitsOn(zone & (pm[off + Idx::Bishop] | pm[off + Idx::Knight] | pm[off + Idx::Rook])), 3)];
        }

        // pieces close to home or close to the other king
        for (int t = 1; t <= 4; ++t) {
            for (uint64_t tmp = pm[off + t]; tmp; tmp &= tmp - 1) {
                const int sq = MaskToIndex(tmp);

                s += PieceOwnKing[(t - 1) * 8 + ChebDist(sq, kingSq[c])];
                s += PieceEnemyKing[(t - 1) * 8 + ChebDist(sq, kingSq[e])];
            }
        }

        // exactly who is hitting what
        {
            const uint64_t by[4] = {
                am.byPiece[c][Idx::Pawn], am.byPiece[c][Idx::Bishop] | am.byPiece[c][Idx::Knight],
                am.byPiece[c][Idx::Rook], am.byPiece[c][Idx::Queen]
            };

            const uint64_t victims = colorOcc[e] & ~pm[eoff + Idx::King];

            for (int a = 0; a < 4; ++a) {
                for (uint64_t hit = by[a] & victims; hit; hit &= hit - 1) {
                    const int sq = MaskToIndex(hit);
                    const int v = static_cast<int>(b.GetPieceAt(sq).Type);

                    s += ThreatOn[a * 10 + v * 2 + static_cast<int>((am.all[e] >> sq) & 1ull)];
                }
            }
        }

        // our king's free squares
        s += KingMobility[NumBitsOn(am.byPiece[c][Idx::King] & ~colorOcc[c] & ~am.all[e])];

        // lines into their king and queen
        {
            const uint64_t diag = pm[off + Idx::Bishop] | pm[off + Idx::Queen];
            const uint64_t orth = pm[off + Idx::Rook] | pm[off + Idx::Queen];

            uint64_t pinners =
                (MoveGen::MagicBitboard::DiagonalAttacks(kingSq[e], 0ull) & diag) |
                (MoveGen::MagicBitboard::OrthogonalAttacks(kingSq[e], 0ull) & orth);

            for (; pinners; pinners &= pinners - 1) {
                const uint64_t between = MoveGen::LUTs::RayBetween[kingSq[e]][MaskToIndex(pinners)] & occ;
                if (!between || (between & (between - 1))) continue;

                // theirs = pinned, ours = a discovered check waiting
                if (between & colorOcc[e]) s += Pinned[static_cast<int>(b.GetPieceAt(MaskToIndex(between)).Type)];
            }

            for (uint64_t queens = pm[eoff + Idx::Queen]; queens; queens &= queens - 1) {
                const int qs = MaskToIndex(queens);

                uint64_t snipers =
                    (MoveGen::MagicBitboard::DiagonalAttacks(qs, 0ull) & pm[off + Idx::Bishop]) |
                    (MoveGen::MagicBitboard::OrthogonalAttacks(qs, 0ull) & pm[off + Idx::Rook]);

                for (; snipers; snipers &= snipers - 1) {
                    const uint64_t between = MoveGen::LUTs::RayBetween[qs][MaskToIndex(snipers)] & occ;
                    if (between && !(between & (between - 1))) s += WeakQueen;
                }
            }
        }

        // threats
        {
            const uint64_t eMinors = pm[eoff + Idx::Bishop] | pm[eoff + Idx::Knight];
            const uint64_t eRooks = pm[eoff + Idx::Rook];
            const uint64_t eQueens = pm[eoff + Idx::Queen];

            const uint64_t minorAtk = am.byPiece[c][Idx::Bishop] | am.byPiece[c][Idx::Knight];
            const uint64_t rookAtk = am.byPiece[c][Idx::Rook];

            const uint64_t ePieces = eMinors | eRooks | eQueens;

            {
                // weak = attacked and not strongly protected:
                // pawn protected, or defended twice while we don't attack twice
                const uint64_t eNoKing = colorOcc[e] & ~pm[eoff + Idx::King];
                const uint64_t stronglyProtected = am.byPiece[e][Idx::Pawn] | (am.twice[e] & ~am.twice[c]);
                const uint64_t weak = eNoKing & ~stronglyProtected & am.all[c];

                // minors and rooks hitting weak targets
                s += WeakPawnByMinor * NumBitsOn(weak & minorAtk & pm[eoff + Idx::Pawn]);
                s += WeakPawnByRook * NumBitsOn(weak & rookAtk & pm[eoff + Idx::Pawn]);
                s += WeakMinorByRook * NumBitsOn(weak & rookAtk & eMinors);

                // our king can take a weak piece
                if (weak & am.byPiece[c][Idx::King]) s += KingThreat;

                // hanging pawns: attacked and undefended
                s += HangingPawn * NumBitsOn(weak & ~am.all[e] & pm[eoff + Idx::Pawn]);

                // restricting enemy pieces
                s += Restricted * NumBitsOn(am.all[e] & ~stronglyProtected & am.all[c]);

                // safe pawn pushes that would attack something valuable
                {
                    uint64_t push = Forward(c, pm[off + Idx::Pawn]) & ~occ;
                    push |= Forward(c, push & (c ? 0x0000000000FF0000ull : 0x0000FF0000000000ull)) & ~occ;
                    push &= ~am.byPiece[e][Idx::Pawn] & (~am.all[e] | am.all[c]);

                    s += PawnPush * NumBitsOn(PawnAttacksBB(c, push) & ePieces);
                }

                // knights / sliders that could hit the queen next move
                if (NumBitsOn(eQueens) == 1) {
                    const int qs = MaskToIndex(eQueens);
                    const uint64_t safeSq = mobilityArea[c] & ~stronglyProtected;

                    s += KnightOnQueen * NumBitsOn(am.byPiece[c][Idx::Knight] & MoveGen::LUTs::KnightAttacks[qs] & safeSq);

                    const uint64_t sliders =
                        (am.byPiece[c][Idx::Bishop] & MoveGen::MagicBitboard::DiagonalAttacks(qs, occ)) |
                        (am.byPiece[c][Idx::Rook] & MoveGen::MagicBitboard::OrthogonalAttacks(qs, occ));

                    s += SliderOnQueen * NumBitsOn(sliders & safeSq & am.twice[c]);
                }
            }
        }

        if (c == 0) total += s;
        else total -= s;
    }

    return total;
}

// rooks: around passed pawns, and guarding each other
[[nodiscard]]
static Score RookTerms(const uint64_t* pm, int c, uint64_t passed) noexcept {
    const uint64_t rooks = pm[c * Idx::Black + Idx::Rook];
    const uint64_t enemyRooks = pm[(c ^ 1) * Idx::Black + Idx::Rook];

    Score score{0, 0};
    if (!(rooks | enemyRooks)) return score;

    // passers from the fourth rank on
    for (uint64_t m = passed & (c == 0 ? 0x000000FFFFFFFFFFull : 0xFFFFFFFFFF000000ull); m; m &= m - 1) {
        const int sq = MaskToIndex(m);
        const int rank = Advance(c, sq);
        const int row = ToRank(sq);

        // the file in front of the pawn and behind it
        const uint64_t ahead = c == 0 ? (1ull << (row * 8)) - 1ull : (row == 7 ? 0ull : ~0ull << ((row + 1) * 8));
        const uint64_t front = (FileA << ToFile(sq)) & ahead;
        const uint64_t behind = (FileA << ToFile(sq)) & ~front & ~(1ull << sq);

        if (enemyRooks & behind) score += EnemyRookBehindPasser;
        if (rank >= 4 && (rooks & front)) score += RookAheadOfPasser[rank - 4];
    }

    // any pair counts: with three rooks, looking at two of them depends on the color
    if (rooks & (rooks - 1)) {
        const uint64_t occupied = pm[Idx::Pawn] | pm[Idx::Black + Idx::Pawn];
        bool connected = false;

        for (uint64_t first = rooks; first && !connected; first &= first - 1) {
            const int a = MaskToIndex(first);

            for (uint64_t second = first & (first - 1); second && !connected; second &= second - 1) {
                const int b = MaskToIndex(second);
                const int step = ToRank(a) == ToRank(b) ? 1 : (ToFile(a) == ToFile(b) ? Files : 0);

                bool clear = step != 0;
                for (int s = a + step; clear && s < b; s += step) clear = !(occupied & (1ull << s));

                connected = clear;
            }
        }

        if (connected) score += ConnectedRooks;
    }

    return score;
}

// 0 pawns only, 1 minors, 2 opposite bishops, 3 rooks, 4 queens, 5 rooks and minors, 6 the rest
[[nodiscard]]
static int EndingType(const uint64_t* pm) noexcept {
    const uint64_t knights = pm[Idx::Knight] | pm[Idx::Black + Idx::Knight];
    const uint64_t bishops = pm[Idx::Bishop] | pm[Idx::Black + Idx::Bishop];
    const uint64_t rooks = pm[Idx::Rook] | pm[Idx::Black + Idx::Rook];
    const uint64_t queens = pm[Idx::Queen] | pm[Idx::Black + Idx::Queen];
    const uint64_t minors = knights | bishops;

    if (queens) return (rooks | minors) ? 6 : 4;
    if (rooks) return !minors ? 3 : (NumBitsOn(minors) <= 2 ? 5 : 6);
    if (!minors) return 0;

    const bool opposite = !knights && NumBitsOn(pm[Idx::Bishop]) == 1 && NumBitsOn(pm[Idx::Black + Idx::Bishop]) == 1 &&
        (bishops & LightSquaresMask) && (bishops & ~LightSquaresMask);

    return opposite ? 2 : 1;
}

// no pawns, rook or queen: a lone minor, knights only, or bishops of one color can't force it
[[nodiscard]]
static bool CanForceMate(const uint64_t* pm, int c) noexcept {
    const int off = c * Idx::Black;
    if (pm[off + Idx::Pawn] | pm[off + Idx::Rook] | pm[off + Idx::Queen]) return true;

    const uint64_t knights = pm[off + Idx::Knight];
    const uint64_t bishops = pm[off + Idx::Bishop];

    if (knights && bishops) return true;
    if (bishops) return (bishops & LightSquaresMask) && (bishops & ~LightSquaresMask);

    return NumBitsOn(knights) >= 3;
}

static Eval::PawnTable::Entry GetPawnData(const Board& board, Eval::PawnTable& pawnTable) noexcept {
    // pawn terms are cached
    if (const auto* cached = pawnTable.Probe(board.GetPawnAndKingHash())) {
        return *cached;
    }

    const Eval::PawnTable::Entry entry = BuildPawnEntry(board);
    pawnTable.Store(board.GetPawnAndKingHash(), entry);

    return entry;
}

#pragma region Evaluation

int Eval::Evaluate(const Board& b, PawnTable& pawnTable, float endgameWeight) noexcept {
    const uint64_t* pm = b.GetPieceMasks();
    const PieceColor sideToMove = b.GetSideToMove();

    const uint64_t occW = b.GetOccupancyMap(PieceColor::White);
    const uint64_t occB = b.GetOccupancyMap(PieceColor::Black);
    const uint64_t occ = occW | occB;

    const bool whiteToMove = sideToMove == PieceColor::White;

    // king and pawn against king is solved
    if (NumBitsOn(occ) == 3 && (pm[Idx::Pawn] | pm[Idx::Black + Idx::Pawn])) {
        const int strong = pm[Idx::Pawn] ? 0 : 1;
        const int flip = strong ? 56 : 0;

        const int strongKing = MaskToIndex(pm[strong * Idx::Black + Idx::King]) ^ flip;
        const int weakKing = MaskToIndex(pm[(strong ^ 1) * Idx::Black + Idx::King]) ^ flip;
        const int pawn = MaskToIndex(pm[strong * Idx::Black + Idx::Pawn]) ^ flip;

        const bool strongToMove = whiteToMove == (strong == 0);
        if (!KpkIsWin(strongKing, pawn, weakKing, strongToMove)) return 0;

        const int win = KpkWin + KpkWinPerRank * Advance(0, pawn);
        return strongToMove ? win : -win;
    }

    const Eval::PawnTable::Entry pawnData = GetPawnData(b, pawnTable);

    // material + piece squares are kept by the board
    Score total(pawnData.Mg + b.GetIncrementalMg(), pawnData.Eg + b.GetIncrementalEg());

    AttackMaps am;
    // pieces, king safety, threats
    total += EvalPieces(b, occW, occB, occ, pawnData.Passed, am);
    // passed pawns
    total += EvalPassers(b, 0, pawnData.Passed[0], occ, !whiteToMove, am);
    total -= EvalPassers(b, 1, pawnData.Passed[1], occ, whiteToMove, am);

    {
        // knights like pawns, baseline is 5 own pawns
        for (int c = 0; c < 2; ++c) {
            const int delta = NumBitsOn(pm[c * Idx::Black + Idx::Pawn]) - 5;
            const Score adj = KnightPerPawn * (delta * NumBitsOn(pm[c * Idx::Black + Idx::Knight]));

            if (c == 0) total += adj;
            else total -= adj;
        }
    }

    // rooks, and room behind our pawns while they have a queen to use it
    total += RookTerms(pm, 0, pawnData.Passed[0]);
    total -= RookTerms(pm, 1, pawnData.Passed[1]);
    if (pm[Idx::Black + Idx::Queen]) total += Space * pawnData.Space[0];
    if (pm[Idx::Queen]) total -= Space * pawnData.Space[1];

    total += MaterialImbalance(pm);

    // winnability: the same material edge is worth less when there is little to work with.
    // never flips who is better
    if (total.eg() != 0) {
        const int sign = total.eg() > 0 ? 1 : -1;
        const uint64_t pawns = pm[Idx::Pawn] | pm[Idx::Black + Idx::Pawn];
        const bool bothFlanks = (pawns & QueenWing) && (pawns & ~QueenWing);
        const bool pawnEnding = !NonPawnMaterial(pm, 0) && !NonPawnMaterial(pm, 1);

        Score w = WinnableBase;
        w += WinnablePawns * NumBitsOn(pawns);
        if (bothFlanks) w += WinnableBothFlanks;
        if (pawnEnding) w += WinnablePawnEnding;

        if (sign * total.eg() + w.eg() < 0) total = Score(total.mg(), 0);
        else total += w * sign;
    }

    // endgame scaling: some material leads don't win, only the eg part is scaled
    int scale = 64;

    if (total.eg() != 0) {
        const int strong = total.eg() > 0 ? 0 : 1;
        const int weak = strong ^ 1;

        const int strongPawns = NumBitsOn(pm[strong * Idx::Black + Idx::Pawn]);
        const int weakPawns = NumBitsOn(pm[weak * Idx::Black + Idx::Pawn]);
        const int npmDiff = NonPawnMaterial(pm, strong) - NonPawnMaterial(pm, weak);

        if (!strongPawns && npmDiff < 400) {
            // no pawns and less than a rook up: no forced mate
            scale = weakPawns ? ScaleNoPawnsWeakPawns : ScaleNoPawns;
        } else if (!((pm[Idx::Knight] | pm[Idx::Black + Idx::Knight]) | (pm[Idx::Queen] | pm[Idx::Black + Idx::Queen]))) {
            const uint64_t sb = pm[strong * Idx::Black + Idx::Bishop];
            const uint64_t wb = pm[weak * Idx::Black + Idx::Bishop];

            const int strongRooks = NumBitsOn(pm[strong * Idx::Black + Idx::Rook]);
            const int weakRooks = NumBitsOn(pm[weak * Idx::Black + Idx::Rook]);

            // opposite colored bishops: drawish
            if (
                sb && wb && !(sb & (sb - 1)) && !(wb & (wb - 1)) &&
                strongRooks == weakRooks && strongRooks <= 1 &&
                IsLightSquare(MaskToIndex(sb)) != IsLightSquare(MaskToIndex(wb))
            ) {
                if (strongRooks == 0) scale = (strongPawns - weakPawns >= 3) ? ScaleOcbLead : ScaleOcb;
                else scale = ScaleOcbRooks;
            }
        }

        {
            // fewer pawns = harder to convert, while lead < rook
            if (npmDiff < 400) scale = std::min(scale, ScaleBase + ScalePerPawn * strongPawns);

            // a minor each and one pawn left: the defender can usually give its piece for it
            const uint64_t strongMinors = pm[strong * Idx::Black + Idx::Bishop] | pm[strong * Idx::Black + Idx::Knight];
            const uint64_t weakMinors = pm[weak * Idx::Black + Idx::Bishop] | pm[weak * Idx::Black + Idx::Knight];

            if (
                strongPawns == 1 && NumBitsOn(strongMinors) == 1 && NumBitsOn(weakMinors) == 1 &&
                !(pm[Idx::Rook] | pm[Idx::Black + Idx::Rook] | pm[Idx::Queen] | pm[Idx::Black + Idx::Queen])
            ) {
                scale = std::min(scale, ScaleLastPawnMinors);
            }

            // wrong bishop + rook pawns vs bare king in the corner = draw
            const uint64_t strongPawnMask = pm[strong * Idx::Black + Idx::Pawn];
            const uint64_t sb = pm[strong * Idx::Black + Idx::Bishop];

            if (
                strongPawnMask && sb && !(sb & (sb - 1)) &&
                !(pm[strong * Idx::Black + Idx::Knight] | pm[strong * Idx::Black + Idx::Rook] | pm[strong * Idx::Black + Idx::Queen]) &&
                !weakPawns && !NonPawnMaterial(pm, weak) &&
                (!(strongPawnMask & ~FileA) || !(strongPawnMask & ~FileH))
            ) {
                const int cornerFile = (strongPawnMask & FileA) ? 0 : (Files - 1);
                const int queeningSq = (strong == 0 ? 0 : Ranks * (Ranks - 1)) + cornerFile;
                const int weakKing = MaskToIndex(pm[weak * Idx::Black + Idx::King]);

                if (IsLightSquare(MaskToIndex(sb)) != IsLightSquare(queeningSq) && ChebDist(weakKing, queeningSq) <= 1) {
                    scale = 0;
                }
            }
        }
    }

    // the kind of ending decides how much of an edge can still be converted
    if (total.eg() != 0) {
        const int strong = total.eg() > 0 ? 0 : 1;
        const int strongPawns = NumBitsOn(pm[strong * Idx::Black + Idx::Pawn]);

        scale = scale * EndgameScale[EndingType(pm)][std::min(strongPawns, 3)] / 64;
    }

    // middlegame and endgame blended by material left
    // blend mg and (scaled) eg
    const int egScaled = total.eg() * scale / 64;
    int v = static_cast<int>(static_cast<float>(total.mg()) + static_cast<float>(egScaled - total.mg()) * endgameWeight);

    // clear win on material, other side has nothing to push: drive the lone king
    // to the edge / corner, bring ours closer. winning side only
    for (int win = 0; win < 2; ++win) {
        const int lose = win ^ 1;

        if (
            !pm[lose * Idx::Black + Idx::Pawn] &&
            (pm[win * Idx::Black + Idx::Bishop] | pm[win * Idx::Black + Idx::Knight] | pm[win * Idx::Black + Idx::Rook] | pm[win * Idx::Black + Idx::Queen]) &&
            NonPawnMaterial(pm, win) - NonPawnMaterial(pm, lose) >= 400
        ) {
            const int loserKing = MaskToIndex(pm[lose * Idx::Black + Idx::King]);
            const int winnerKing = MaskToIndex(pm[win * Idx::Black + Idx::King]);

            const int rank = ToRank(loserKing);
            const int file = ToFile(loserKing);

            int cornerTerm = (std::max(3 - rank, rank - 4) + std::max(3 - file, file - 4)) * 10;

            // B+N only mates in the corner matching the bishop's color
            if (
                NumBitsOn(pm[win * Idx::Black + Idx::Bishop]) == 1 && NumBitsOn(pm[win * Idx::Black + Idx::Knight]) == 1 &&
                !(pm[win * Idx::Black + Idx::Rook] | pm[win * Idx::Black + Idx::Queen])
            ) {
                const bool light = IsLightSquare(MaskToIndex(pm[win * Idx::Black + Idx::Bishop]));
                // a8 (0) and h1 (63) are light, h8 (7) and a1 (56) are dark
                const int c1 = light ? 0 : 7;
                const int c2 = light ? 63 : 56;
                const int dist = std::min(ManhattanDist(loserKing, c1), ManhattanDist(loserKing, c2));

                cornerTerm = (14 - dist) * 10;
            }

            const int drive = cornerTerm + (14 - ManhattanDist(loserKing, winnerKing)) * 5;
            const int scaled = static_cast<int>(static_cast<float>(drive) * endgameWeight);

            v += (win == 0) ? scaled : -scaled;
        }
    }

    // never claim an edge with material that can't force mate
    if (v != 0 && !CanForceMate(pm, v > 0 ? 0 : 1)) v = 0;

    // side to move pov
    return Tempo.mg() + static_cast<int>(static_cast<float>(Tempo.eg() - Tempo.mg()) * endgameWeight) + (whiteToMove ? v : -v);
}
