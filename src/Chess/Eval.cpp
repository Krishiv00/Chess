#include "Chess/Eval.hpp"

#include <cstdlib>

#include "Chess/MoveGen.hpp"

using namespace Chess;
using namespace Chess::Tables::Eval;

#pragma region Lookup Tables

namespace {
    namespace EvalLUTs {
        // squares in front of a pawn and on the files next to it, no enemy pawn there means it's passed
        uint64_t PassedPawn[2][64];
        // pawn shield squares (immediate rank in front of king, 3 files wide)
        uint64_t PawnShield[2][64];
        // pawn shield second rank
        uint64_t PawnShield2[2][64];
        // pawns on the files next to a given file
        uint64_t AdjacentFiles[8];
        // adjacent-file squares on the same rank or behind (own side), used to detect backward pawns
        uint64_t BackSupport[2][64];
        // king zone: king square + ring + one extra rank towards the enemy
        uint64_t KingZone[2][64];
    }

    void InitPassedPawnTable() {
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

    void InitPawnShieldTable() {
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

    void InitPawnHelperTables() {
        for (int f = 0; f < Files; ++f) {
            uint64_t m = 0ull;
            if (f > 0) m |= 0x0101010101010101ull << (f - 1);
            if (f < Files - 1) m |= 0x0101010101010101ull << (f + 1);
            EvalLUTs::AdjacentFiles[f] = m;
        }

        for (int sq = 0; sq < Ranks * Files; ++sq) {
            const int r = ToRank(sq);
            const int f = ToFile(sq);

            for (const int col : {0, 1}) {
                // "behind" for white = higher rank index, for black = lower rank index
                const int back = col ? -1 : 1;
                uint64_t support = 0ull;

                for (int nr = r; nr >= 0 && nr < Ranks; nr += back) {
                    for (const int df : {-1, 1}) {
                        const int nf = f + df;
                        if (nf >= 0 && nf < Files) support |= IndexToMask(To2DIndex(nr, nf));
                    }
                }

                EvalLUTs::BackSupport[col][sq] = support;

                // king zone: 3x3 around the king plus the rank in front of that (towards the enemy)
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

}

void Eval::Init() {
    InitPassedPawnTable();
    InitPawnShieldTable();
    InitPawnHelperTables();
}

#pragma region Eval Helpers

namespace {
    [[nodiscard]]
    constexpr inline int ChebDist(int a, int b) noexcept {
        return std::max(std::abs(ToRank(a) - ToRank(b)), std::abs(ToFile(a) - ToFile(b)));
    }

    [[nodiscard]]
    constexpr inline int ManhattanDist(int a, int b) noexcept {
        return std::abs(ToRank(a) - ToRank(b)) + std::abs(ToFile(a) - ToFile(b));
    }

    constexpr uint64_t FileA = 0x0101010101010101ull;
    constexpr uint64_t FileH = 0x8080808080808080ull;

    constexpr uint64_t LightSquaresMask = 0xAA55AA55AA55AA55ull;
    constexpr uint64_t CenterFilesMask = 0x3C3C3C3C3C3C3C3Cull;
    constexpr uint64_t CenterSquares = (1ull << 27) | (1ull << 28) | (1ull << 35) | (1ull << 36); // d5 e5 d4 e4

    constexpr uint64_t OutpostRanks[2] = {0x000000FFFFFF0000ull, 0x0000FFFFFF000000ull};
    constexpr uint64_t KingCamp[2] = {~0x0000000000FFFFFFull, 0x000000FFFFFFFFFFull};
    constexpr uint64_t KingFlank[8] = {
        0x0707070707070707ull, 0x0F0F0F0F0F0F0F0Full, 0x0F0F0F0F0F0F0F0Full, 0x3C3C3C3C3C3C3C3Cull,
        0x3C3C3C3C3C3C3C3Cull, 0xF0F0F0F0F0F0F0F0ull, 0xF0F0F0F0F0F0F0F0ull, 0xE0E0E0E0E0E0E0E0ull
    };

    [[nodiscard]]
    inline Score MobilityScore(int pt, int n) noexcept {
        switch (pt) {
        case 0: return KnightMobility[n];
        case 1: return BishopMobility[n];
        case 2: return RookMobility[n];
        default: return QueenMobility[n];
        }
    }

    [[nodiscard]]
    inline int NonPawnMaterial(const uint64_t* pm, int c) noexcept {
        return (
            300 * (NumBitsOn(pm[c * 6 + 1]) + NumBitsOn(pm[c * 6 + 2])) +
            500 * NumBitsOn(pm[c * 6 + 3]) + 900 * NumBitsOn(pm[c * 6 + 4])
        );
    }

    [[nodiscard]]
    constexpr inline bool IsLightSquare(int sq) noexcept {
        return ((ToRank(sq) + ToFile(sq)) & 1) == 0;
    }

    [[nodiscard]]
    constexpr inline int Advance(int c, int sq) noexcept {
        return c ? ToRank(sq) : (Ranks - 1 - ToRank(sq));
    }

    [[nodiscard]]
    constexpr inline uint64_t Forward(int c, uint64_t bb) noexcept {
        return c ? (bb << 8) : (bb >> 8);
    }

    [[nodiscard]]
    constexpr inline uint64_t ForwardFill(int c, uint64_t b) noexcept {
        if (c) {
            b |= b << 8; b |= b << 16; b |= b << 32;
        } else {
            b |= b >> 8; b |= b >> 16; b |= b >> 32;
        }

        return b;
    }

    [[nodiscard]]
    constexpr inline uint64_t PawnAttacksBB(int c, uint64_t pawns) noexcept {
        return (
            c ? (((pawns & ~FileA) << 7) | ((pawns & ~FileH) << 9))
            : (((pawns & ~FileA) >> 9) | ((pawns & ~FileH) >> 7))
        );
    }

    [[nodiscard]]
    constexpr inline uint64_t PawnDoubleAttacksBB(int c, uint64_t pawns) noexcept {
        return (
            c ? (((pawns & ~FileA) << 7) & ((pawns & ~FileH) << 9))
            : (((pawns & ~FileA) >> 9) & ((pawns & ~FileH) >> 7))
        );
    }

    Score EvalPawnsAndKing(const Board& b, int c, uint64_t& passedOut) noexcept {
        const bool black = c == 1;
        const int off = c * 6;
        const int e = c ^ 1;

        const uint64_t pawns = b.GetPieceMasks()[off];
        const uint64_t enemyPawns = b.GetPieceMasks()[e * 6];

        Score s;
        int fileCounts[Files] = {};
        int passedOnFile[Files] = {};
        uint64_t passed = 0ull;

        for (uint64_t tmp = pawns; tmp; tmp &= tmp - 1) {
            const int sq = MaskToIndex(tmp);
            const int f = ToFile(sq);
            const int r = ToRank(sq);
            const int adv = black ? r : (Ranks - 1 - r);

            ++fileCounts[f];

            // material + piece square table
            s += PieceValue[0] + Score(Tables::Pst::Mg(0, sq, black), Tables::Pst::Eg(0, sq, black));

            const bool isPassed = !(EvalLUTs::PassedPawn[c][sq] & enemyPawns);
            if (isPassed) {
                passed |= IndexToMask(sq);
                ++passedOnFile[f];
            }

            const uint64_t frontFile = EvalLUTs::PassedPawn[c][sq] & FileMask(f);
            const bool opposed = (frontFile & enemyPawns) != 0;
            const bool isolated = !(EvalLUTs::AdjacentFiles[f] & pawns);

            const uint64_t sameRankNeighbours =
                ((f > 0) ? IndexToMask(sq - 1) : 0ull) | ((f < Files - 1) ? IndexToMask(sq + 1) : 0ull);

            const bool supported = (MoveGen::LUTs::PawnAttacks[e][sq] & pawns) != 0;
            const bool phalanx = (sameRankNeighbours & pawns) != 0;

            if (isolated) {
                s += Isolated;
                if (!opposed) s += IsolatedOpen; // isolated on a half open file is a target
            } else if (!(EvalLUTs::BackSupport[c][sq] & pawns)) {
                const int stop = sq + (black ? Files : -Files);
                if (MoveGen::LUTs::PawnAttacks[c][stop] & enemyPawns) {
                    s += Backward;
                    if (!opposed) s += BackwardOpen;
                }
            }

            if (supported) s += Supported[adv];
            if (phalanx) s += Phalanx[adv];

            {
                // a pawn that is not passed yet, but has at least as many helpers as there are enemy
                // pawns that could stop it, so a pawn break can turn it into a passer
                if (!isPassed && !opposed && adv >= 3) {
                    const int sentries = NumBitsOn(EvalLUTs::PassedPawn[c][sq] & EvalLUTs::AdjacentFiles[f] & enemyPawns);
                    const int helpers = NumBitsOn(EvalLUTs::BackSupport[c][sq] & pawns);

                    if (sentries >= 1 && helpers >= sentries) s += Candidate[adv];
                }
            }

            if (isPassed) s += PassedFile[f];
        }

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

        /* king: piece square table + pawn shield + open files in front of it */ {
            const int kingSq = MaskToIndex(b.GetPieceMasks()[off + 5]);

            s += Score(Tables::Pst::Mg(5, kingSq, black), Tables::Pst::Eg(5, kingSq, black));

            const int missing1 = NumBitsOn(EvalLUTs::PawnShield[c][kingSq] & ~pawns);
            const int missing2 = NumBitsOn(EvalLUTs::PawnShield2[c][kingSq] & ~pawns);

            s += ShieldMissing1 * missing1 + ShieldMissing2 * missing2;

            const int kf = ToFile(kingSq);
            for (int f = std::max(0, kf - 1); f <= std::min(Files - 1, kf + 1); ++f) {
                const uint64_t fm = FileMask(f);
                if (!(fm & pawns)) s += (fm & enemyPawns) ? KingFileSemi : KingFileOpen;
            }
        }

        passedOut = passed;
        return s;
    }

    [[nodiscard]]
    Eval::PawnTable::Entry BuildPawnEntry(const Board& b) noexcept {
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

    Score EvalPassers(
        const Board& b, int c, uint64_t passed, uint64_t occ, bool enemyToMove, const AttackMaps& am
    ) noexcept {
        if (!passed) return Score();

        const bool black = c == 1;
        const int e = c ^ 1;
        const uint64_t* pm = b.GetPieceMasks();

        const int ownKing = MaskToIndex(pm[c * 6 + 5]);
        const int oppKing = MaskToIndex(pm[e * 6 + 5]);

        // the enemy has only a king + pawns, so only his king can stop a passed pawn
        const bool onlyKingDefends = !(pm[e * 6 + 1] | pm[e * 6 + 2] | pm[e * 6 + 3] | pm[e * 6 + 4]);

        const uint64_t ownOcc = b.GetOccupancyMap(static_cast<PieceColor>(c));
        const uint64_t enemyOcc = b.GetOccupancyMap(static_cast<PieceColor>(e));
        const uint64_t rooksAndQueens = pm[3] | pm[4] | pm[9] | pm[10];

        Score s;

        for (uint64_t tmp = passed; tmp; tmp &= tmp - 1) {
            const int sq = MaskToIndex(tmp);
            const int f = ToFile(sq);
            const int r = ToRank(sq);
            const int adv = black ? r : (Ranks - 1 - r);

            const uint64_t front = EvalLUTs::PassedPawn[c][sq] & FileMask(f);
            const int stop = sq + (black ? Files : -Files);

            // reduce bonus if a piece is blocking the promotion path, a lot more if it is the stop square
            int pct = 100;
            if (occ & IndexToMask(stop)) pct = PassedBlockedPct;
            else if (front & occ) pct = PassedBehindPct;

            s += Score(PassedBase[adv].mg * pct / 100, PassedBase[adv].eg * pct / 100);

            // king proximity to the stop square: the enemy king being far / our king being close matters
            // more the further the pawn has advanced
            if (adv >= 3) {
                const int w = 5 * adv - 13;
                const int oppD = ChebDist(oppKing, stop);
                const int ownD = ChebDist(ownKing, stop);

                s += Score(0, ((oppD * KingProxOpp / 4 - ownD * KingProxOwn) * w) / 4);

                {
                    // free to advance: nothing on the stop square and, the fewer enemy attackers / pieces
                    // there are on the way to the queening square, the better. Enemy rooks / queens behind the
                    // pawn x-ray the whole path
                    const uint64_t stopMask = IndexToMask(stop);

                    if (!(occ & stopMask)) {
                        const uint64_t behind = EvalLUTs::PassedPawn[e][sq] & FileMask(f);

                        uint64_t unsafe = EvalLUTs::PassedPawn[c][sq];
                        if (!(enemyOcc & behind & rooksAndQueens)) unsafe &= am.all[e] | enemyOcc;

                        int k = !unsafe ? PathFree : !(unsafe & front) ? PathClear : !(unsafe & stopMask) ? PathStop : 0;

                        // our own rook / queen behind the pawn, or the stop square is covered
                        if ((ownOcc & behind & rooksAndQueens) || (am.all[c] & stopMask)) k += PathDefended;

                        s += Score(k * w / PathDiv, k * w / PathDiv);
                    }
                }
            }

            // rule of the square: nothing but the enemy king can stop the pawn and it is out of reach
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

    Score EvalPieces(
        const Board& b, uint64_t occW, uint64_t occB, uint64_t occ, const uint64_t* passed, AttackMaps& am
    ) noexcept {
        const uint64_t* pm = b.GetPieceMasks();
        const uint64_t colorOcc[2] = {occW, occB};
        const uint64_t allPawns = pm[0] | pm[6];

        am.byPiece[0][0] = ((pm[0] & ~FileA) >> 9) | ((pm[0] & ~FileH) >> 7);
        am.byPiece[1][0] = ((pm[6] & ~FileA) << 7) | ((pm[6] & ~FileH) << 9);

        int kingSq[2];
        // running union of everything attacked so far by a color
        uint64_t running[2];

        for (int c = 0; c < 2; ++c) {
            kingSq[c] = MaskToIndex(pm[c * 6 + 5]);
            am.byPiece[c][5] = MoveGen::LUTs::KingAttacks[kingSq[c]];

            running[c] = am.byPiece[c][0] | am.byPiece[c][5];
            am.twice[c] = (am.byPiece[c][0] & am.byPiece[c][5]) | PawnDoubleAttacksBB(c, pm[c * 6]);
        }

        // every square an enemy pawn could ever attack
        const uint64_t pawnSpan[2] = {ForwardFill(0, am.byPiece[0][0]), ForwardFill(1, am.byPiece[1][0])};
        // pawns with something directly in front of them
        const uint64_t blockedPawns[2] = {pm[0] & (occ << 8), pm[6] & (occ >> 8)};

        // squares that count for mobility: not our own pieces, not controlled by an enemy pawn
        uint64_t mobilityArea[2];

        // king attack bookkeeping, indexed by the side whose king is being attacked
        int attackers[2] = {};
        int units[2] = {};
        int zoneHits[2] = {};

        Score total;

        for (int c = 0; c < 2; ++c) {
            const int off = c * 6;
            const int e = c ^ 1;
            const uint64_t myOcc = colorOcc[c];
            const uint64_t enemyPawnAttacks = am.byPiece[e][0];

            const uint64_t area = ~myOcc & ~enemyPawnAttacks;
            mobilityArea[c] = area;

            const uint64_t zone = EvalLUTs::KingZone[e][kingSq[e]];

            const uint64_t forkTargets = pm[e * 6 + 3] | pm[e * 6 + 4] | pm[e * 6 + 5];

            // squares in the enemy half, defended by one of our pawns, that no enemy pawn can ever attack
            const uint64_t outposts = OutpostRanks[c] & am.byPiece[c][0] & ~pawnSpan[e];

            Score s;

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

            // terms shared by bishops and knights
            const auto minorTerms = [&](int sq, uint64_t atk, bool bishop) {
                const uint64_t sqMask = IndexToMask(sq);

                if (outposts & sqMask) s += bishop ? BishopOutpost : KnightOutpost;
                else if (outposts & atk & ~myOcc) s += bishop ? BishopReach : KnightReach;

                {
                    // sitting right behind a pawn is safe
                    if (Forward(c, sqMask) & allPawns) s += MinorBehind;

                    // minor pieces should stay close to their own king
                    s += KingProtector * ChebDist(sq, kingSq[c]);
                }
                };

            // bishops
            for (uint64_t tmp = pm[off + 1]; tmp; tmp &= tmp - 1) {
                const int sq = MaskToIndex(tmp);
                const uint64_t atk = MoveGen::MagicBitboard::DiagonalAttacks(sq, occ);
                addAttacks(1, atk);

                s += MobilityScore(1, NumBitsOn(atk & area));

                noteZone(atk, UnitBishop);

                {
                    minorTerms(sq, atk, true);

                    // bad bishop: our pawns on its color, much worse when the central ones are blocked
                    const int sameColor = NumBitsOn(pm[off] & (IsLightSquare(sq) ? LightSquaresMask : ~LightSquaresMask));
                    s += BadBishop * (sameColor * (1 + NumBitsOn(blockedPawns[c] & CenterFilesMask)));

                    // long diagonal bishop that sees both central squares through the pawns
                    if (NumBitsOn(MoveGen::MagicBitboard::DiagonalAttacks(sq, allPawns) & CenterSquares) >= 2) s += LongDiagonal;
                }
            }

            if (NumBitsOn(pm[off + 1]) >= 2) s += BishopPair;

            // knights
            for (uint64_t tmp = pm[off + 2]; tmp; tmp &= tmp - 1) {
                const int sq = MaskToIndex(tmp);
                const uint64_t atk = MoveGen::LUTs::KnightAttacks[sq];
                addAttacks(2, atk);

                s += MobilityScore(0, NumBitsOn(atk & area));

                if (NumBitsOn(atk & forkTargets) >= 2 && !(enemyPawnAttacks & IndexToMask(sq))) s += KnightFork;

                minorTerms(sq, atk, false);

                noteZone(atk, UnitKnight);
            }

            // rooks
            for (uint64_t tmp = pm[off + 3]; tmp; tmp &= tmp - 1) {
                const int sq = MaskToIndex(tmp);
                const uint64_t atk = MoveGen::MagicBitboard::OrthogonalAttacks(sq, occ);
                addAttacks(3, atk);

                const int n = NumBitsOn(atk & area);
                s += MobilityScore(2, n);

                // open / semi open file
                const uint64_t file = FileMask(ToFile(sq));
                const bool noMine = !(file & pm[off]);
                const bool noOpp = !(file & pm[e * 6]);
                if (noMine && noOpp) s += RookOpen;
                else if (noMine) s += RookSemi;

                {
                    // locked in by its own king: worse when we can not castle any more
                    if (!noMine && n <= 3) {
                        const int kf = ToFile(kingSq[c]);
                        if ((kf < 4) == (ToFile(sq) < kf)) {
                            const bool canCastle = ((b.GetCastlingRights() >> (2 * c)) & 3) != 0;
                            s += TrappedRook * (canCastle ? 1 : 2);
                        }
                    }

                    // a rook on the 5th rank or beyond that eyes enemy pawns
                    if (Advance(c, sq) >= 4) {
                        s += RookOnPawn * NumBitsOn(pm[e * 6] & MoveGen::MagicBitboard::OrthogonalAttacks(sq, 0ull));
                    }

                    // behind our own passed pawn
                    if (passed[c] & EvalLUTs::PassedPawn[c][sq] & file) s += RookBehindPasser;
                }

                noteZone(atk, UnitRook);
            }

            // queens
            for (uint64_t tmp = pm[off + 4]; tmp; tmp &= tmp - 1) {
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
            am.all[c] = am.byPiece[c][0] | am.byPiece[c][1] | am.byPiece[c][2] |
                am.byPiece[c][3] | am.byPiece[c][4] | am.byPiece[c][5];
        }

        // ---- king danger, threats and space, from the point of view of the attacking side c ----
        for (int c = 0; c < 2; ++c) {
            const int e = c ^ 1;
            const int off = c * 6;
            const int eoff = e * 6;

            Score s; // positive = good for c

            {
                // safe checks: squares from which one of our pieces could check the king that the
                // enemy does not control
                const uint64_t safe = ~colorOcc[c] & ~am.all[e];

                const uint64_t knightChecks = MoveGen::LUTs::KnightAttacks[kingSq[e]];
                const uint64_t bishopChecks = MoveGen::MagicBitboard::DiagonalAttacks(kingSq[e], occ);
                const uint64_t rookChecks = MoveGen::MagicBitboard::OrthogonalAttacks(kingSq[e], occ);

                if (am.byPiece[c][2] & knightChecks & safe) units[e] += CheckKnight;
                if (am.byPiece[c][1] & bishopChecks & safe) units[e] += CheckBishop;
                if (am.byPiece[c][3] & rookChecks & safe) units[e] += CheckRook;
                if (am.byPiece[c][4] & (bishopChecks | rookChecks) & safe) units[e] += CheckQueen;

                {
                    // squares next to the king that we hit and the defender barely covers (only by his king or
                    // queen, and not twice)
                    const uint64_t zone = EvalLUTs::KingZone[e][kingSq[e]];
                    const uint64_t weakRing =
                        zone & am.all[c] & ~am.twice[e] & (~am.all[e] | am.byPiece[e][5] | am.byPiece[e][4]);

                    units[e] += WeakRingUnit * NumBitsOn(weakRing);

                    // a knight / bishop that covers the squares around the king takes the sting out of attacks
                    if (am.byPiece[e][2] & am.byPiece[e][5]) units[e] += KnightDefUnit;
                    if (am.byPiece[e][1] & am.byPiece[e][5]) units[e] += BishopDefUnit;

                    // attacks on the flank the king lives on, in the defender's half of the board
                    const uint64_t flank = am.all[c] & KingFlank[ToFile(kingSq[e])] & KingCamp[e];
                    const int flankAttacks = NumBitsOn(flank) + NumBitsOn(flank & am.twice[c]);
                    s += FlankAttack * flankAttacks;
                }
            }

            int danger = units[e] * AttackerScale[std::min(attackers[e], 8)] / 100 + zoneHits[e] * ZoneHitUnit;

            // without a queen an attack on the king is much less dangerous
            if (!pm[off + 4]) danger = danger * QueenlessPct / 100;

            danger = std::clamp(danger, 0, DangerCap);

            total += (c == 0) ? Score(danger, 0) : Score(-danger, 0);

            {
                const uint64_t eMinors = pm[eoff + 1] | pm[eoff + 2];
                const uint64_t eRooks = pm[eoff + 3];
                const uint64_t eQueens = pm[eoff + 4];

                const uint64_t pawnAtk = am.byPiece[c][0];
                const uint64_t minorAtk = am.byPiece[c][1] | am.byPiece[c][2];
                const uint64_t rookAtk = am.byPiece[c][3];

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
                    // pieces (and pawns) of the enemy that are attacked by us and are not "strongly protected":
                    // protected by a pawn, or defended twice while we do not attack twice
                    const uint64_t eNoKing = colorOcc[e] & ~pm[eoff + 5];
                    const uint64_t stronglyProtected = am.byPiece[e][0] | (am.twice[e] & ~am.twice[c]);
                    const uint64_t weak = eNoKing & ~stronglyProtected & am.all[c];

                    // minors hitting weak pieces (the existing terms above already cover rooks / queens)
                    uint64_t t = weak & minorAtk;
                    s += WeakPawnByMinor * NumBitsOn(t & pm[eoff]);
                    s += WeakKnightByMinor * NumBitsOn(t & pm[eoff + 2]);
                    s += WeakBishopByMinor * NumBitsOn(t & pm[eoff + 1]);

                    // rooks hitting weak pieces
                    t = weak & rookAtk;
                    s += WeakPawnByRook * NumBitsOn(t & pm[eoff]);
                    s += WeakMinorByRook * NumBitsOn(t & eMinors);
                    s += WeakRookByRook * NumBitsOn(t & eRooks);

                    // our king can take a weak piece
                    if (weak & am.byPiece[c][5]) s += KingThreat;

                    // hanging: weak and not defended at all, or attacked twice with a non pawn target
                    const uint64_t hanging = weak & (~am.all[e] | (ePieces & am.twice[c]));
                    s += HangingPiece * NumBitsOn(hanging & ePieces);
                    s += HangingPawn * NumBitsOn(hanging & pm[eoff]);

                    // restricting enemy pieces
                    s += Restricted * NumBitsOn(am.all[e] & ~stronglyProtected & am.all[c]);

                    // safe pawn pushes that would attack something valuable
                    {
                        uint64_t push = Forward(c, pm[off]) & ~occ;
                        push |= Forward(c, push & (c ? 0x0000000000FF0000ull : 0x0000FF0000000000ull)) & ~occ;
                        push &= ~am.byPiece[e][0] & (~am.all[e] | am.all[c]);

                        s += PawnPush * NumBitsOn(PawnAttacksBB(c, push) & ePieces);
                    }

                    // knights / sliders that could hit the queen next move
                    if (NumBitsOn(eQueens) == 1) {
                        const int qs = MaskToIndex(eQueens);
                        const uint64_t safeSq = mobilityArea[c] & ~stronglyProtected;

                        s += KnightOnQueen * NumBitsOn(am.byPiece[c][2] & MoveGen::LUTs::KnightAttacks[qs] & safeSq);

                        const uint64_t sliders =
                            (am.byPiece[c][1] & MoveGen::MagicBitboard::DiagonalAttacks(qs, occ)) |
                            (am.byPiece[c][3] & MoveGen::MagicBitboard::OrthogonalAttacks(qs, occ));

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
    Eval::PawnTable::Entry GetPawnData(const Board& board, Eval::PawnTable& pawnTable) noexcept {
        if (const auto* cached = pawnTable.Probe(board.GetPawnAndKingHash())) {
            return *cached;
        }

        const Eval::PawnTable::Entry entry = BuildPawnEntry(board);
        pawnTable.Store(board.GetPawnAndKingHash(), entry);

        return entry;
    }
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

    Score total(pawnData.Mg + b.GetIncrementalMg(), pawnData.Eg + b.GetIncrementalEg());

    AttackMaps am;
    total += EvalPieces(b, occW, occB, occ, pawnData.Passed, am);
    total += EvalPassers(b, 0, pawnData.Passed[0], occ, !whiteToMove, am);
    total -= EvalPassers(b, 1, pawnData.Passed[1], occ, whiteToMove, am);

    {
        // knights get better the more pawns there are on the board, rooks get worse: they want open lines.
        // Baseline is 5 own pawns
        for (int c = 0; c < 2; ++c) {
            const int delta = NumBitsOn(pm[c * 6]) - 5;
            const Score adj =
                KnightPerPawn * (delta * NumBitsOn(pm[c * 6 + 2])) +
                RookPerPawn * (delta * NumBitsOn(pm[c * 6 + 3]));

            if (c == 0) total += adj;
            else total -= adj;
        }
    }

    // endgame scaling: some material advantages do not win. Only the endgame part of the score is scaled
    int scale = 64;

    if (total.eg != 0) {
        const int strong = total.eg > 0 ? 0 : 1;
        const int weak = strong ^ 1;

        const int strongPawns = NumBitsOn(pm[strong * 6]);
        const int weakPawns = NumBitsOn(pm[weak * 6]);
        const int npmDiff = NonPawnMaterial(pm, strong) - NonPawnMaterial(pm, weak);

        if (!strongPawns && npmDiff < 400) {
            // no pawns to promote and less than a rook up: can't force mate
            scale = weakPawns ? ScaleNoPawnsWeakPawns : ScaleNoPawns;
        } else if (!((pm[2] | pm[8]) | (pm[4] | pm[10]))) {
            const uint64_t sb = pm[strong * 6 + 1];
            const uint64_t wb = pm[weak * 6 + 1];

            const int strongRooks = NumBitsOn(pm[strong * 6 + 3]);
            const int weakRooks = NumBitsOn(pm[weak * 6 + 3]);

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
            // fewer pawns means a smaller chance to convert, as long as the material lead is less than a rook
            if (npmDiff < 400) scale = std::min(scale, ScaleBase + ScalePerPawn * strongPawns);

            // wrong colored bishop with only rook pawns against a bare king in the corner is a draw
            const uint64_t strongPawnMask = pm[strong * 6];
            const uint64_t sb = pm[strong * 6 + 1];

            if (
                strongPawnMask && sb && !(sb & (sb - 1)) &&
                !(pm[strong * 6 + 2] | pm[strong * 6 + 3] | pm[strong * 6 + 4]) &&
                !weakPawns && !NonPawnMaterial(pm, weak) &&
                (!(strongPawnMask & ~FileA) || !(strongPawnMask & ~FileH))
            ) {
                const int cornerFile = (strongPawnMask & FileA) ? 0 : (Files - 1);
                const int queeningSq = (strong == 0 ? 0 : Ranks * (Ranks - 1)) + cornerFile;
                const int weakKing = MaskToIndex(pm[weak * 6 + 5]);

                if (IsLightSquare(MaskToIndex(sb)) != IsLightSquare(queeningSq) && ChebDist(weakKing, queeningSq) <= 1) {
                    scale = 0;
                }
            }
        }
    }

    // interpolate between middlegame and (scaled) endgame once
    const int egScaled = total.eg * scale / 64;
    int v = static_cast<int>(static_cast<float>(total.mg) + static_cast<float>(egScaled - total.mg) * endgameWeight);

    // when one side is clearly winning on material and the other has nothing to push, drive the
    // lone king to the edge / corner and bring our own king closer. Only for the winning side.
    for (int win = 0; win < 2; ++win) {
        const int lose = win ^ 1;

        if (
            !pm[lose * 6] &&
            (pm[win * 6 + 1] | pm[win * 6 + 2] | pm[win * 6 + 3] | pm[win * 6 + 4]) &&
            NonPawnMaterial(pm, win) - NonPawnMaterial(pm, lose) >= 400
        ) {
            const int loserKing = MaskToIndex(pm[lose * 6 + 5]);
            const int winnerKing = MaskToIndex(pm[win * 6 + 5]);

            const int rank = ToRank(loserKing);
            const int file = ToFile(loserKing);

            int cornerTerm = (std::max(3 - rank, rank - 4) + std::max(3 - file, file - 4)) * 10;

            // bishop + knight can only mate in a corner that matches the bishop's color
            if (
                NumBitsOn(pm[win * 6 + 1]) == 1 && NumBitsOn(pm[win * 6 + 2]) == 1 &&
                !(pm[win * 6 + 3] | pm[win * 6 + 4])
            ) {
                const bool light = IsLightSquare(MaskToIndex(pm[win * 6 + 1]));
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

    return Tempo + (whiteToMove ? v : -v); // tempo bonus for being the side to move
}
