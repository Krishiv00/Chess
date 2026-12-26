#include "Chess/Eval.hpp"

#include <cstdlib>

#include "Chess/MoveGen.hpp"

using namespace Chess;
using namespace Chess::Tables::Eval;

#pragma region Lookup Tables

namespace EvalLUTs {
    // squares ahead of a pawn on its and the adjacent files, no enemy pawn there = passed
    static uint64_t PassedPawn[2][64];
    // pawn shield: rank in front of the king, 3 files wide
    static uint64_t PawnShield[2][64];
    // pawn shield, 2nd rank
    static uint64_t PawnShield2[2][64];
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

static void InitPawnShieldTable() {
    for (int sq = 0; sq < Ranks * Files; ++sq) {
        const int r = ToRank(sq);
        const int f = ToFile(sq);

        uint64_t shield1W = 0ull;
        uint64_t shield2W = 0ull;
        uint64_t shield1B = 0ull;
        uint64_t shield2B = 0ull;

        for (int df = -1; df <= 1; ++df) {
            const int nf = f + df;
            if (nf < 0 || nf >= Files) continue;

            // white shields
            if (r - 1 >= 0) shield1W |= IndexToMask(To2DIndex(r - 1, nf));
            if (r - 2 >= 0) shield2W |= IndexToMask(To2DIndex(r - 2, nf));

            // black shields
            if (r + 1 < Ranks) shield1B |= IndexToMask(To2DIndex(r + 1, nf));
            if (r + 2 < Ranks) shield2B |= IndexToMask(To2DIndex(r + 2, nf));
        }

        EvalLUTs::PawnShield[0][sq] = shield1W;
        EvalLUTs::PawnShield2[0][sq] = shield2W;
        EvalLUTs::PawnShield[1][sq] = shield1B;
        EvalLUTs::PawnShield2[1][sq] = shield2B;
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

void Eval::Init() {
    InitPassedPawnTable();
    InitPawnShieldTable();
    InitPawnHelperTables();
}

#pragma region Eval Helpers

[[nodiscard]]
static constexpr inline int ChebDist(int a, int b) noexcept {
    return std::max(std::abs(ToRank(a) - ToRank(b)), std::abs(ToFile(a) - ToFile(b)));
}

[[nodiscard]]
static constexpr inline int ManhattanDist(int a, int b) noexcept {
    return std::abs(ToRank(a) - ToRank(b)) + std::abs(ToFile(a) - ToFile(b));
}

static constexpr inline const uint64_t FileA = 0x0101010101010101ull;
static constexpr inline const uint64_t FileH = 0x8080808080808080ull;

static constexpr inline const uint64_t LightSquaresMask = 0xAA55AA55AA55AA55ull;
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

static Score EvalPawnsAndKing(const Board& b, int c, uint64_t& passedOut) noexcept {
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
            // isolated pawn penalty
            s += Isolated;
            if (!opposed) s += IsolatedOpen; // isolated on a half open file = target
        } else if (!(EvalLUTs::BackSupport[c][sq] & pawns)) {
            // backward: no pawn can come up beside it and the stop square is attacked
            const int stop = sq + (black ? Files : -Files);
            if (MoveGen::LUTs::PawnAttacks[c][stop] & enemyPawns) {
                s += Backward;
                if (!opposed) s += BackwardOpen;
            }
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

        if (isPassed) s += PassedFile[f];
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

    // connected passed pawns
    for (int f = 0; f < Files; ++f) {
        if (!passedOnFile[f]) continue;
        const bool leftPassed = (f > 0) && passedOnFile[f - 1];
        const bool rightPassed = (f < Files - 1) && passedOnFile[f + 1];

        if (leftPassed || rightPassed) s += ConnectedPassers;
    }

    // king: pst + pawn shield + open files in front
    {
        const int kingSq = MaskToIndex(b.GetPieceMasks()[off + Idx::King]);

        s += Score(Tables::Pst::Mg(5, kingSq, black), Tables::Pst::Eg(5, kingSq, black));

        // pawn shield
        const int missing1 = NumBitsOn(EvalLUTs::PawnShield[c][kingSq] & ~pawns);
        const int missing2 = NumBitsOn(EvalLUTs::PawnShield2[c][kingSq] & ~pawns);

        s += ShieldMissing1 * missing1 + ShieldMissing2 * missing2;

        const int kf = ToFile(kingSq);
        // open files next to the king
        for (int f = std::max(0, kf - 1); f <= std::min(Files - 1, kf + 1); ++f) {
            const uint64_t fm = FileMask(f);
            if (!(fm & pawns)) s += (fm & enemyPawns) ? KingFileSemi : KingFileOpen;
        }
    }

    passedOut = passed;
    return s;
}

[[nodiscard]]
static Eval::PawnTable::Entry BuildPawnEntry(const Board& b) noexcept {
    Eval::PawnTable::Entry entry;

    Score total = EvalPawnsAndKing(b, 0, entry.Passed[0]);
    total -= EvalPawnsAndKing(b, 1, entry.Passed[1]);

    entry.Mg = static_cast<int16_t>(total.mg);
    entry.Eg = static_cast<int16_t>(total.eg);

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

        s += Score(PassedBase[adv].mg * pct / 100, PassedBase[adv].eg * pct / 100);

        // king distance to the stop square: far enemy king / close own king matters
        // more the further the pawn is
        if (adv >= 3) {
            const int w = 5 * adv - 13;
            const int oppD = ChebDist(oppKing, stop);
            const int ownD = ChebDist(ownKing, stop);

            s += Score(0, ((oppD * KingProxOpp / 4 - ownD * KingProxOwn) * w) / 4);

            {
                // free to advance: stop square empty, fewer enemy attackers on the path is better,
                // rooks / queens behind the pawn x-ray the whole path
                const uint64_t stopMask = IndexToMask(stop);

                if (!(occ & stopMask)) {
                    const uint64_t behind = EvalLUTs::PassedPawn[e][sq] & FileMask(f);

                    uint64_t unsafe = EvalLUTs::PassedPawn[c][sq];
                    if (!(enemyOcc & behind & rooksAndQueens)) unsafe &= am.all[e] | enemyOcc;

                    int k = !unsafe ? PathFree : !(unsafe & front) ? PathClear : !(unsafe & stopMask) ? PathStop : 0;

                    // own rook / queen behind the pawn, or stop square covered
                    if ((ownOcc & behind & rooksAndQueens) || (am.all[c] & stopMask)) k += PathDefended;

                    s += Score(k * w / PathDiv, k * w / PathDiv);
                }
            }
        }

        // rule of the square: only the enemy king could stop it and it's out of reach
        if (onlyKingDefends && !(front & occ)) {
            int steps = Ranks - 1 - adv;
            if (adv == 1) --steps; // double push

            const int promoSq = black ? (Ranks * (Ranks - 1) + f) : f;
            const int kingDist = ChebDist(oppKing, promoSq) - (enemyToMove ? 1 : 0);

            if (kingDist > steps) s += Score(0, UnstoppableEg);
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
    int zoneHits[2] = {};

    Score total;

    // piece terms for both sides
    for (int c = 0; c < 2; ++c) {
        const int off = c * Idx::Black;
        const int e = c ^ 1;
        const uint64_t myOcc = colorOcc[c];
        const uint64_t enemyPawnAttacks = am.byPiece[e][Idx::Pawn];

        const uint64_t area = ~myOcc & ~enemyPawnAttacks;
        mobilityArea[c] = area;

        const uint64_t zone = EvalLUTs::KingZone[e][kingSq[e]];

        const uint64_t forkTargets = pm[e * Idx::Black + Idx::Rook] | pm[e * Idx::Black + Idx::Queen] | pm[e * Idx::Black + Idx::King];

        // outposts: enemy half, defended by our pawn, no enemy pawn can attack
        const uint64_t outposts = OutpostRanks[c] & am.byPiece[c][Idx::Pawn] & ~pawnSpan[e];

        Score s;

        // attack counts are kept for the king danger and threats below
        const auto addAttacks = [&](int pt, uint64_t atk) {
            am.byPiece[c][pt] |= atk;
            am.twice[c] |= running[c] & atk;
            running[c] |= atk;
            };

        const auto noteZone = [&](uint64_t atk, int weight) {
            if (atk & zone) {
                ++attackers[e];
                units[e] += weight;
                zoneHits[e] += NumBitsOn(atk & zone);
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

                // minors stay near their own king
                s += KingProtector * ChebDist(sq, kingSq[c]);
            }
            };

        // bishops
        for (uint64_t tmp = pm[off + Idx::Bishop]; tmp; tmp &= tmp - 1) {
            const int sq = MaskToIndex(tmp);
            const uint64_t atk = MoveGen::MagicBitboard::DiagonalAttacks(sq, occ);
            addAttacks(1, atk);

            s += MobilityScore(1, NumBitsOn(atk & area));

            noteZone(atk, UnitBishop);

            {
                minorTerms(sq, atk, true);

                // bad bishop: own pawns on its color, worse if the central ones are blocked
                const int sameColor = NumBitsOn(pm[off + Idx::Pawn] & (IsLightSquare(sq) ? LightSquaresMask : ~LightSquaresMask));
                s += BadBishop * (sameColor * (1 + NumBitsOn(blockedPawns[c] & CenterFilesMask)));

                // long diagonal bishop seeing both center squares through pawns
                if (NumBitsOn(MoveGen::MagicBitboard::DiagonalAttacks(sq, allPawns) & CenterSquares) >= 2) s += LongDiagonal;
            }
        }

        if (NumBitsOn(pm[off + Idx::Bishop]) >= 2) s += BishopPair;

        // knights
        for (uint64_t tmp = pm[off + Idx::Knight]; tmp; tmp &= tmp - 1) {
            const int sq = MaskToIndex(tmp);
            const uint64_t atk = MoveGen::LUTs::KnightAttacks[sq];
            addAttacks(2, atk);

            s += MobilityScore(0, NumBitsOn(atk & area));

            // knight fork
            if (NumBitsOn(atk & forkTargets) >= 2 && !(enemyPawnAttacks & IndexToMask(sq))) s += KnightFork;

            minorTerms(sq, atk, false);

            noteZone(atk, UnitKnight);
        }

        // rooks
        for (uint64_t tmp = pm[off + Idx::Rook]; tmp; tmp &= tmp - 1) {
            const int sq = MaskToIndex(tmp);
            const uint64_t atk = MoveGen::MagicBitboard::OrthogonalAttacks(sq, occ);
            addAttacks(3, atk);

            const int n = NumBitsOn(atk & area);
            s += MobilityScore(2, n);

            // open / semi open file
            const uint64_t file = FileMask(ToFile(sq));
            const bool noMine = !(file & pm[off + Idx::Pawn]);
            const bool noOpp = !(file & pm[e * Idx::Black + Idx::Pawn]);
            if (noMine && noOpp) s += RookOpen;
            else if (noMine) s += RookSemi;

            {
                // trapped by own king, worse without castling rights
                if (!noMine && n <= 3) {
                    const int kf = ToFile(kingSq[c]);
                    if ((kf < 4) == (ToFile(sq) < kf)) {
                        const bool canCastle = ((b.GetCastlingRights() >> (2 * c)) & 3) != 0;
                        s += TrappedRook * (canCastle ? 1 : 2);
                    }
                }

                // rook on 5th rank or beyond hitting pawns
                if (Advance(c, sq) >= 4) {
                    s += RookOnPawn * NumBitsOn(pm[e * Idx::Black + Idx::Pawn] & MoveGen::MagicBitboard::OrthogonalAttacks(sq, 0ull));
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

            s += MobilityScore(3, NumBitsOn(atk & area));

            noteZone(atk, UnitQueen);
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

            if (am.byPiece[c][Idx::Knight] & knightChecks & safe) units[e] += CheckKnight;
            if (am.byPiece[c][Idx::Bishop] & bishopChecks & safe) units[e] += CheckBishop;
            if (am.byPiece[c][Idx::Rook] & rookChecks & safe) units[e] += CheckRook;
            if (am.byPiece[c][Idx::Queen] & (bishopChecks | rookChecks) & safe) units[e] += CheckQueen;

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
        int danger = units[e] * AttackerScale[std::min(attackers[e], 8)] / 100 + zoneHits[e] * ZoneHitUnit;

        // no queen = much weaker king attack
        if (!pm[off + Idx::Queen]) danger = danger * QueenlessPct / 100;

        danger = std::clamp(danger, 0, DangerCap);

        total += (c == 0) ? Score(danger, 0) : Score(-danger, 0);

        // threats
        {
            const uint64_t eMinors = pm[eoff + Idx::Bishop] | pm[eoff + Idx::Knight];
            const uint64_t eRooks = pm[eoff + Idx::Rook];
            const uint64_t eQueens = pm[eoff + Idx::Queen];

            const uint64_t pawnAtk = am.byPiece[c][Idx::Pawn];
            const uint64_t minorAtk = am.byPiece[c][Idx::Bishop] | am.byPiece[c][Idx::Knight];
            const uint64_t rookAtk = am.byPiece[c][Idx::Rook];

            // pawns attacking pieces
            s += PawnAttackMinor * NumBitsOn(pawnAtk & eMinors);
            s += PawnAttackRook * NumBitsOn(pawnAtk & eRooks);
            s += PawnAttackQueen * NumBitsOn(pawnAtk & eQueens);

            // minors attacking rooks / queens, rooks attacking queens
            s += MinorAttackRook * NumBitsOn(minorAtk & eRooks);
            s += MinorAttackQueen * NumBitsOn(minorAtk & eQueens);
            s += RookAttackQueen * NumBitsOn(rookAtk & eQueens);

            const uint64_t ePieces = eMinors | eRooks | eQueens;

            {
                // weak = attacked and not strongly protected:
                // pawn protected, or defended twice while we don't attack twice
                const uint64_t eNoKing = colorOcc[e] & ~pm[eoff + Idx::King];
                const uint64_t stronglyProtected = am.byPiece[e][Idx::Pawn] | (am.twice[e] & ~am.twice[c]);
                const uint64_t weak = eNoKing & ~stronglyProtected & am.all[c];

                // minors hitting weak pieces (rooks / queens covered above)
                uint64_t t = weak & minorAtk;
                s += WeakPawnByMinor * NumBitsOn(t & pm[eoff + Idx::Pawn]);
                s += WeakKnightByMinor * NumBitsOn(t & pm[eoff + Idx::Knight]);
                s += WeakBishopByMinor * NumBitsOn(t & pm[eoff + Idx::Bishop]);

                // rooks hitting weak pieces
                t = weak & rookAtk;
                s += WeakPawnByRook * NumBitsOn(t & pm[eoff + Idx::Pawn]);
                s += WeakMinorByRook * NumBitsOn(t & eMinors);
                s += WeakRookByRook * NumBitsOn(t & eRooks);

                // our king can take a weak piece
                if (weak & am.byPiece[c][Idx::King]) s += KingThreat;

                // hanging: weak and undefended, or attacked twice with a non pawn target
                const uint64_t hanging = weak & (~am.all[e] | (ePieces & am.twice[c]));
                s += HangingPiece * NumBitsOn(hanging & ePieces);
                s += HangingPawn * NumBitsOn(hanging & pm[eoff + Idx::Pawn]);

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

[[nodiscard]]
static Score PositionalTerms(const uint64_t* pm, int c) noexcept {
    const int them = c ^ 1;
    const uint64_t pawns = pm[c * Idx::Black + Idx::Pawn], enemyPawns = pm[them * Idx::Black + Idx::Pawn];
    const uint64_t rooks = pm[c * Idx::Black + Idx::Rook], enemyRooks = pm[them * Idx::Black + Idx::Rook];
    const uint64_t queens = pm[c * Idx::Black + Idx::Queen];
    const int king = MaskToIndex(pm[c * Idx::Black + Idx::King]);

    // all squares on the ranks in front of sq
    const auto ahead = [c](int sq) {
        const int row = ToRank(sq);
        const uint64_t rows = c == 0 ? (1ull << (row * 8)) - 1ull : (row == 7 ? 0ull : ~0ull << ((row + 1) * 8));

        return rows;
        };

    Score score{0, 0};
    unsigned int files = 0u;

    // passers, blocked pawns
    for (uint64_t m = pawns; m; m &= m - 1) {
        const int sq = MaskToIndex(m);
        const int file = ToFile(sq);
        const int rank = Advance(c, sq);
        const uint64_t fileMask = FileA << file;
        const uint64_t adjacent = (file > 0 ? FileA << (file - 1) : 0ull) | (file < 7 ? FileA << (file + 1) : 0ull);

        files |= 1u << file;

        const int stop = c == 0 ? sq - 8 : sq + 8;
        if ((rank == 4 || rank == 5) && (enemyPawns & (1ull << stop))) score += BlockedPawnAdvanced[rank - 4];

        if (rank < 3 || (enemyPawns & ahead(sq) & (fileMask | adjacent))) continue;

        const uint64_t front = fileMask & ahead(sq);
        const uint64_t behind = fileMask & ~front & ~(1ull << sq);

        if (enemyRooks & behind) score += EnemyRookBehindPasser;

        if (rank >= 4 && (rooks & front)) {
            score += RookAheadOfPasser[rank - 4];

            if (rank == 6 && (file == 0 || file == 7) && (rooks & (1ull << stop))) score += RookTrapsRookPawn;
        }
    }

    // rook on 7th
    for (uint64_t m = rooks; m; m &= m - 1) {
        if (Advance(c, MaskToIndex(m)) == 6) score += RookOnSeventh;
    }

    // connected rooks
    if (rooks & (rooks - 1)) {
        const int a = MaskToIndex(rooks), b = MaskToIndex(rooks & (rooks - 1));
        const uint64_t occupied = pawns | enemyPawns;
        const int step = ToRank(a) == ToRank(b) ? 1 : (ToFile(a) == ToFile(b) ? Files : 0);

        bool clear = step != 0;
        for (int s = a + step; clear && s < b; s += step) clear = !(occupied & (1ull << s));

        if (clear) score += ConnectedRooks;
    }

    // pawn islands
    score += PawnIsland * NumBitsOn(static_cast<uint64_t>(files & ~(files << 1)));

    // central squares behind the front that enemy pawns don't cover
    // space
    const uint64_t centre = (FileA << 2) | (FileA << 3) | (FileA << 4) | (FileA << 5);
    const uint64_t zone = centre & (c == 0 ? 0x00FFFFFF00000000ull : 0x00000000FFFFFF00ull);
    const uint64_t covered = PawnAttacksBB(them, enemyPawns);

    if (pm[them * Idx::Black + Idx::Queen]) score += Space * NumBitsOn(zone & ~pawns & ~covered);

    // pawn storm on the files around the king
    const int kingFile = ToFile(king);
    const int centreFile = std::clamp(kingFile, 1, 6);

    for (int file = centreFile - 1; file <= centreFile + 1; ++file) {
        for (uint64_t m = enemyPawns & (FileA << file); m; m &= m - 1) {
            const int sq = MaskToIndex(m);
            const int rank = Advance(c, sq);

            if (rank > 5 || rank <= Advance(c, king)) continue;

            const int down = c == 0 ? sq + 8 : sq - 8;
            const int index = std::max(rank - 1, 0);

            if (index < 5) score += (pawns & (1ull << down)) ? BlockedStorm[index] : PawnStorm[index];
        }
    }

    // pawnless flank
    const uint64_t flank = kingFile < 4
        ? FileA | (FileA << 1) | (FileA << 2) | (FileA << 3)
        : FileH | (FileH >> 1) | (FileH >> 2) | (FileH >> 3);

    if (!((pawns | enemyPawns) & flank)) score += PawnlessFlank;

    // queen infiltration
    for (uint64_t m = queens; m; m &= m - 1) {
        if (Advance(c, MaskToIndex(m)) >= 4) score += QueenInfiltration;
    }

    const uint64_t bishops = pm[c * Idx::Black + Idx::Bishop];
    // bishop pair, worth more with pawns on
    if ((bishops & LightSquaresMask) && (bishops & ~LightSquaresMask)) score += BishopPairPawns * NumBitsOn(pawns | enemyPawns);

    return score;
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

    const Eval::PawnTable::Entry pawnData = GetPawnData(b, pawnTable);

    const bool whiteToMove = sideToMove == PieceColor::White;

    // material + piece squares are kept by the board
    Score total(pawnData.Mg + b.GetIncrementalMg(), pawnData.Eg + b.GetIncrementalEg());

    AttackMaps am;
    // pieces, king safety, threats
    total += EvalPieces(b, occW, occB, occ, pawnData.Passed, am);
    // passed pawns
    total += EvalPassers(b, 0, pawnData.Passed[0], occ, !whiteToMove, am);
    total -= EvalPassers(b, 1, pawnData.Passed[1], occ, whiteToMove, am);

    {
        // knights like pawns, rooks want open lines, baseline is 5 own pawns
        for (int c = 0; c < 2; ++c) {
            const int delta = NumBitsOn(pm[c * Idx::Black + Idx::Pawn]) - 5;
            const Score adj =
                KnightPerPawn * (delta * NumBitsOn(pm[c * Idx::Black + Idx::Knight])) +
                RookPerPawn * (delta * NumBitsOn(pm[c * Idx::Black + Idx::Rook]));

            if (c == 0) total += adj;
            else total -= adj;
        }
    }

    // smaller leftovers
    for (int c = 0; c < 2; ++c) {
        const Score terms = PositionalTerms(pm, c);

        if (c == 0) total += terms;
        else total -= terms;
    }

    // endgame scaling: some material leads don't win, only the eg part is scaled
    int scale = 64;

    if (total.eg != 0) {
        const int strong = total.eg > 0 ? 0 : 1;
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

    // middlegame and endgame blended by material left
    // blend mg and (scaled) eg
    const int egScaled = total.eg * scale / 64;
    int v = static_cast<int>(static_cast<float>(total.mg) + static_cast<float>(egScaled - total.mg) * endgameWeight);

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

    // side to move pov
    return Tempo + (whiteToMove ? v : -v);
}
