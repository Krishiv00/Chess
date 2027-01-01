#include <cstdlib>

#include "Chess/MoveGen.hpp"
#include "Chess/Tables.hpp"

using namespace Chess;
using namespace Chess::MoveGen;

#pragma region Lookup Tables

// bit 0 is a8, bit 63 is h1
static uint64_t OrthogonalTable[64][4096];
static uint64_t DiagonalTable[64][512];

static constexpr inline const int OrthogonalDirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
static constexpr inline const int DiagonalDirs[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};

[[nodiscard]]
static uint64_t Slide(int sq, int dr, int df, uint64_t occ) {
    uint64_t attacks = 0ull;

    for (int r = ToRank(sq) + dr, f = ToFile(sq) + df; r >= 0 && r < Ranks && f >= 0 && f < Files; r += dr, f += df) {
        attacks |= IndexToMask(To2DIndex(r, f));
        if (occ & IndexToMask(To2DIndex(r, f))) break; // the blocker is included
    }

    return attacks;
}

[[nodiscard]]
static uint64_t RelevantSquares(int sq, const int(&dirs)[4][2]) {
    uint64_t mask = 0ull;

    for (const auto& [dr, df] : dirs) {
        for (int r = ToRank(sq) + dr, f = ToFile(sq) + df; r >= 0 && r < Ranks && f >= 0 && f < Files; r += dr, f += df) {
            // the last square of a ray never changes the result
            const bool lastOnRay = (dr > 0 && r == Ranks - 1) || (dr < 0 && r == 0) || (df > 0 && f == Files - 1) || (df < 0 && f == 0);
            if (lastOnRay) break;

            mask |= IndexToMask(To2DIndex(r, f));
        }
    }

    return mask;
}

[[nodiscard]]
static uint64_t SlowAttacks(int sq, uint64_t occ, const int(&dirs)[4][2]) {
    uint64_t attacks = 0ull;

    for (const auto& [dr, df] : dirs) attacks |= Slide(sq, dr, df, occ);

    return attacks;
}

static void InitMagics() {
    using namespace MagicBitboard;

    // magic bitboards
    // only the blockers in the mask matter, multiplying by the magic packs them
    // into the top bits, which index a table of precomputed attacks
    for (int sq = 0; sq < Ranks * Files; ++sq) {
        const auto populate = [sq](
            Magic& m, uint64_t* table, uint64_t magic, int shift, const int(&dirs)[4][2]
        ) -> void {
            m.Mask = RelevantSquares(sq, dirs);
            m.Number = magic;
            m.Shift = shift;
            m.Attacks = table;

            // every subset of the mask (carry rippler)
            uint64_t occ = 0ull;

            do {
                table[(occ * magic) >> shift] = SlowAttacks(sq, occ, dirs);
                occ = (occ - m.Mask) & m.Mask;
            } while (occ);
            };

        populate(OrthogonalMagics[sq], OrthogonalTable[sq], Tables::Magic::OrthogonalMagicNumbers[sq], Tables::Magic::OrthogonalShifts[sq], OrthogonalDirs);
        populate(DiagonalMagics[sq], DiagonalTable[sq], Tables::Magic::DiagonalMagicNumbers[sq], Tables::Magic::DiagonalShifts[sq], DiagonalDirs);
    }
}

static void InitAttacks() {
    for (int sq = 0; sq < Ranks * Files; ++sq) {
        const int r = ToRank(sq);
        const int f = ToFile(sq);

        // pawn attacks
        for (const int col : {0, 1}) {
            uint64_t attacks = 0ull;

            const int step = col ? Files : -Files;

            if (col ? (r < Ranks - 1) : (r > 0)) {
                // left capture
                if (f > 0) attacks |= IndexToMask(sq + step - 1);
                // right capture
                if (f < Files - 1) attacks |= IndexToMask(sq + step + 1);
            }

            LUTs::PawnAttacks[col][sq] = attacks;
        }

        // king attacks
        {
            uint64_t attacks = 0ull;

            for (int dr = -1; dr <= 1; ++dr) {
                for (int df = -1; df <= 1; ++df) {
                    if (dr == 0 && df == 0) continue;

                    const int nr = r + dr;
                    const int nf = f + df;

                    if (nr >= 0 && nr < Ranks && nf >= 0 && nf < Files) {
                        attacks |= IndexToMask(To2DIndex(nr, nf));
                    }
                }
            }

            LUTs::KingAttacks[sq] = attacks;
        }

        // knight attacks
        {
            constexpr int KnightOffsets[8][2] = {
                {-2, -1}, {-2, 1}, {-1, -2}, {-1, 2},
                {1, -2}, {1, 2}, {2, -1}, {2, 1}
            };

            uint64_t attacks = 0ull;

            for (auto [dr, df] : KnightOffsets) {
                const int nr = r + dr;
                const int nf = f + df;

                if (nr >= 0 && nr < Ranks && nf >= 0 && nf < Files) {
                    attacks |= IndexToMask(To2DIndex(nr, nf));
                }
            }

            LUTs::KnightAttacks[sq] = attacks;
        }
    }
}

static void InitRayBetween() {
    for (int a = 0; a < 64; ++a) {
        for (int b = 0; b < 64; ++b) {
            if (a == b) continue;

            const int ar = ToRank(a);
            const int af = ToFile(a);
            const int br = ToRank(b);
            const int bf = ToFile(b);

            const int dr = (br > ar) - (br < ar);
            const int df = (bf > af) - (bf < af);

            const bool aligned = (dr == 0) || (df == 0) || (std::abs(br - ar) == std::abs(bf - af));
            if (!aligned) continue;

            uint64_t ray = 0ull;
            int r = ar + dr;
            int f = af + df;

            while (r != br || f != bf) {
                ray |= IndexToMask(To2DIndex(r, f));
                r += dr;
                f += df;
            }

            LUTs::RayBetween[a][b] = ray;
        }
    }
}

void MoveGen::Init() {
    InitMagics();
    InitAttacks();
    InitRayBetween();
}

#pragma region Pins and Checks

struct PinMasks {
    uint64_t Pinned{0};
    uint64_t Rays[64];
};

static void ScanPins(int kingPos, uint64_t pinners, uint64_t friendlyOcc, PinMasks& result) {
    for (uint64_t tmp = pinners; tmp; tmp &= tmp - 1) {
        const int attSq = MaskToIndex(tmp);
        const uint64_t between = LUTs::RayBetween[kingPos][attSq];
        const uint64_t blocker = between & friendlyOcc;

        // exactly one friendly piece in between = pinned
        if (NumBitsOn(blocker) != 1) continue;

        const int pinnedSq = MaskToIndex(blocker);

        result.Pinned |= IndexToMask(pinnedSq);
        // it may move along the ray or take the pinner
        result.Rays[pinnedSq] = between | IndexToMask(attSq);
    }
}

[[nodiscard]]
static PinMasks GetPinMasks(const Board& b, PieceColor friendlyColor, uint64_t friendlyOcc, uint64_t totalOcc) {
    PinMasks result;

    const int enemyOff = friendlyColor == PieceColor::Black ? 0 : 6;
    const int kingSq = MaskToIndex(b.GetPieceMask(PieceIndex(PieceType::King, friendlyColor)));

    // pins
    // lift our first blockers and look out from the king again (x-ray),
    // an enemy slider seen now sits behind one of them
    const uint64_t rookBlockers = MagicBitboard::OrthogonalAttacks(kingSq, totalOcc) & friendlyOcc;
    const uint64_t rookXray = MagicBitboard::OrthogonalAttacks(kingSq, totalOcc ^ rookBlockers);
    const uint64_t enemyRooksQueens = b.GetPieceMask(enemyOff + Idx::Rook) | b.GetPieceMask(enemyOff + Idx::Queen);

    ScanPins(kingSq, rookXray & enemyRooksQueens, friendlyOcc, result);

    const uint64_t bishopBlockers = MagicBitboard::DiagonalAttacks(kingSq, totalOcc) & friendlyOcc;
    const uint64_t bishopXray = MagicBitboard::DiagonalAttacks(kingSq, totalOcc ^ bishopBlockers);
    const uint64_t enemyBishopsQueens = b.GetPieceMask(enemyOff + Idx::Bishop) | b.GetPieceMask(enemyOff + Idx::Queen);

    ScanPins(kingSq, bishopXray & enemyBishopsQueens, friendlyOcc, result);

    return result;
}

[[nodiscard]]
static uint64_t GetCheckers(const Board& b, PieceColor friendlyColor, uint64_t occ) {
    const int enemyOff = (friendlyColor == PieceColor::White) * Idx::Black;
    const bool isBlack = friendlyColor == PieceColor::Black;
    const int kingSq = MaskToIndex(b.GetPieceMask(PieceIndex(PieceType::King, friendlyColor)));

    const uint64_t enemyQueens = b.GetPieceMask(enemyOff + Idx::Queen);
    const uint64_t enemyRooksQueens = b.GetPieceMask(enemyOff + Idx::Rook) | enemyQueens;
    const uint64_t enemyBishopsQueens = b.GetPieceMask(enemyOff + Idx::Bishop) | enemyQueens;

    return (
        (MagicBitboard::OrthogonalAttacks(kingSq, occ) & enemyRooksQueens) |
        (MagicBitboard::DiagonalAttacks(kingSq, occ) & enemyBishopsQueens) |
        (LUTs::KnightAttacks[kingSq] & b.GetPieceMask(enemyOff + Idx::Knight)) |
        (LUTs::PawnAttacks[isBlack][kingSq] & b.GetPieceMask(enemyOff))
    );
}

[[nodiscard]]
static uint64_t GetCheckMask(const Board& b, PieceColor friendlyColor, uint64_t occ) {
    const uint64_t checkers = GetCheckers(b, friendlyColor, occ);

    // not in check, all squares valid
    if (!checkers) return ~0ull;

    // double check, only the king can move
    if (checkers & (checkers - 1)) return 0ull;

    const int kingSq = MaskToIndex(b.GetPieceMask(PieceIndex(PieceType::King, friendlyColor)));

    // capture or block, ray is empty for knights and pawns
    return LUTs::RayBetween[kingSq][MaskToIndex(checkers)] | checkers;
}

[[nodiscard]]
static uint64_t GetAttackedSquares(const Board& b, PieceColor attacker, uint64_t occ) {
    // where the king may not go
    uint64_t attacked = 0ull;

    // king can't hide behind itself on a ray
    const uint64_t occNoKing = occ & ~b.GetPieceMask(PieceIndex(PieceType::King, InvertColor(attacker)));

    const int off = attacker == PieceColor::Black ? Idx::Black : 0;
    const uint64_t pawns = b.GetPieceMask(off + Idx::Pawn);

    // pawn
    if (attacker == PieceColor::White) {
        attacked |= ((pawns & ~0x0101010101010101ull) >> 9) | ((pawns & ~0x8080808080808080ull) >> 7);
    } else {
        attacked |= ((pawns & ~0x8080808080808080ull) << 9) | ((pawns & ~0x0101010101010101ull) << 7);
    }

    // knights
    for (uint64_t tmp = b.GetPieceMask(off + Idx::Knight); tmp; tmp &= tmp - 1) {
        attacked |= LUTs::KnightAttacks[MaskToIndex(tmp)];
    }

    // bishops
    for (uint64_t tmp = b.GetPieceMask(off + Idx::Bishop); tmp; tmp &= tmp - 1) {
        attacked |= MagicBitboard::DiagonalAttacks(MaskToIndex(tmp), occNoKing);
    }

    // rooks
    for (uint64_t tmp = b.GetPieceMask(off + Idx::Rook); tmp; tmp &= tmp - 1) {
        attacked |= MagicBitboard::OrthogonalAttacks(MaskToIndex(tmp), occNoKing);
    }

    // queens
    for (uint64_t tmp = b.GetPieceMask(off + Idx::Queen); tmp; tmp &= tmp - 1) {
        attacked |= MagicBitboard::CombinedAttacks(MaskToIndex(tmp), occNoKing);
    }

    // king
    attacked |= LUTs::KingAttacks[MaskToIndex(b.GetPieceMask(off + Idx::King))];

    return attacked;
}

bool MoveGen::IsAttacked(const Board& board, int position, PieceColor attacker) {
    const bool isBlack = attacker == PieceColor::Black;
    const int atkOff = isBlack ? Idx::Black : 0;

    const uint64_t occ = board.GetOccupancyMap();

    return (
        // pawn attacks
        (LUTs::PawnAttacks[!isBlack][position] & board.GetPieceMask(atkOff)) ||
        // knight attacks
        (LUTs::KnightAttacks[position] & board.GetPieceMask(atkOff + Idx::Knight)) ||
        // king attacks
        (LUTs::KingAttacks[position] & board.GetPieceMask(atkOff + Idx::King)) ||
        // bishop / queen attacks
        (MagicBitboard::DiagonalAttacks(position, occ) & (board.GetPieceMask(atkOff + Idx::Bishop) | board.GetPieceMask(atkOff + Idx::Queen))) ||
        // rook / queen attacks
        (MagicBitboard::OrthogonalAttacks(position, occ) & (board.GetPieceMask(atkOff + Idx::Rook) | board.GetPieceMask(atkOff + Idx::Queen)))
    );
}

uint64_t MoveGen::CheckMask(const Board& board) {
    return GetCheckMask(board, board.GetSideToMove(), board.GetOccupancyMap());
}

uint64_t MoveGen::Checkers(const Board& board) {
    return GetCheckers(board, board.GetSideToMove(), board.GetOccupancyMap());
}

bool MoveGen::CanCaptureEnPassant(const Board& board) noexcept {
    const int epSq = board.GetEnPassantSquare();
    if (epSq == NullPos) return false;

    const bool isBlack = board.GetSideToMove() == PieceColor::Black;

    // only the side answering the double push can use the square
    if (ToRank(epSq) != (isBlack ? 5 : 2)) return false;

    const int myOff = isBlack ? Idx::Black : 0;
    const int enemyOff = myOff ^ 6;

    // our pawns that attack the ep square, usually none
    uint64_t capturers = LUTs::PawnAttacks[!isBlack][epSq] & board.GetPieceMask(myOff);
    if (!capturers) return false;

    const uint64_t victim = IndexToMask(isBlack ? epSq - Files : epSq + Files);
    const int kingSq = MaskToIndex(board.GetPieceMask(myOff + Idx::King));

    const uint64_t enemyQueens = board.GetPieceMask(enemyOff + Idx::Queen);
    const uint64_t enemyRooksQueens = board.GetPieceMask(enemyOff + Idx::Rook) | enemyQueens;
    const uint64_t enemyBishopsQueens = board.GetPieceMask(enemyOff + Idx::Bishop) | enemyQueens;

    // checks from non sliders don't depend on which pawn captures
    if (
        (LUTs::KnightAttacks[kingSq] & board.GetPieceMask(enemyOff + Idx::Knight)) ||
        (LUTs::PawnAttacks[isBlack][kingSq] & board.GetPieceMask(enemyOff) & ~victim)
    ) {
        return false;
    }

    // victim gone, ep square filled
    const uint64_t baseOcc = (board.GetOccupancyMap() & ~victim) | IndexToMask(epSq);

    // one legal capturer is enough
    for (; capturers; capturers &= capturers - 1) {
        const uint64_t occ = baseOcc & ~(capturers & (0ull - capturers));

        if (
            !(MagicBitboard::OrthogonalAttacks(kingSq, occ) & enemyRooksQueens) &&
            !(MagicBitboard::DiagonalAttacks(kingSq, occ) & enemyBishopsQueens)
        ) {
            return true;
        }
    }

    return false;
}

#pragma region Generation

struct CheckDetector {
    // piece mask offset of the side giving check
    int MyOff;
    int KingSq;
    uint64_t KingMask;
    // squares where our pawn gives direct check
    uint64_t PawnChecks;
    // squares where our knight gives direct check
    uint64_t KnightChecks;
    // pieces that can discover check
    uint64_t DcCandidates;
};

[[nodiscard]]
static CheckDetector BuildCheckDetector(const Board& b, bool attackerIsBlack, int enemyKingSq, uint64_t occ, uint64_t friendlyOcc) {
    const int myOff = attackerIsBlack ? Idx::Black : 0;

    // built once per node, so flagging checks is cheap
    CheckDetector cd;
    cd.MyOff = myOff;
    cd.KingSq = enemyKingSq;
    cd.KingMask = IndexToMask(enemyKingSq);

    // reverse lookup: squares from which our pawn/knight attacks their king
    cd.PawnChecks = LUTs::PawnAttacks[!attackerIsBlack][enemyKingSq];
    cd.KnightChecks = LUTs::KnightAttacks[enemyKingSq];

    // dc candidates: our pieces on an xray line between our slider and their king
    const uint64_t ourBQ = b.GetPieceMask(myOff + Idx::Bishop) | b.GetPieceMask(myOff + Idx::Queen);
    const uint64_t ourRQ = b.GetPieceMask(myOff + Idx::Rook) | b.GetPieceMask(myOff + Idx::Queen);

    uint64_t dc = 0ull;

    const uint64_t diagRays = MagicBitboard::DiagonalAttacks(enemyKingSq, occ);
    const uint64_t diagBlock = diagRays & friendlyOcc;
    if (diagBlock && (MagicBitboard::DiagonalAttacks(enemyKingSq, occ ^ diagBlock) & ourBQ)) dc |= diagBlock;

    const uint64_t orthRays = MagicBitboard::OrthogonalAttacks(enemyKingSq, occ);
    const uint64_t orthBlock = orthRays & friendlyOcc;
    if (orthBlock && (MagicBitboard::OrthogonalAttacks(enemyKingSq, occ ^ orthBlock) & ourRQ)) dc |= orthBlock;

    cd.DcCandidates = dc;
    return cd;
}

// per side info for the generator
struct Gen {
    Gen(const Board& board, PieceColor side, uint64_t checkMask, int filterIdx, bool flagChecks, Move* out, unsigned int& count) :
        B(board), Side(side), IsBlack(side == PieceColor::Black),
        MyOff(IsBlack ? 6 : 0), EnmOff(MyOff ^ 6),
        Friendly(board.GetOccupancyMap(side)), Enemy(board.GetOccupancyMap(InvertColor(side))),
        Occ(Friendly | Enemy), CheckMask(checkMask), FilterIdx(filterIdx), FlagChecks(flagChecks),
        Pins(GetPinMasks(board, side, Friendly, Occ)), Out(out), Count(count) {
        if (flagChecks) {
            Cd = BuildCheckDetector(B, IsBlack, MaskToIndex(B.GetPieceMask(EnmOff + Idx::King)), Occ, Friendly);
        }
    }

    const Board& B;
    PieceColor Side;
    bool IsBlack;
    int MyOff;
    int EnmOff;
    uint64_t Friendly;
    uint64_t Enemy;
    uint64_t Occ;
    uint64_t CheckMask;
    // -1 = all pieces, >= 0 = only this square
    int FilterIdx;
    // false = skip MoveFlag::Check, for callers that never read it
    bool FlagChecks;
    PinMasks Pins;
    CheckDetector Cd;
    Move* Out;
    unsigned int& Count;

    [[nodiscard]]
    inline bool ShouldProcess(int sq) const noexcept {
        return FilterIdx < 0 || sq == FilterIdx;
    }

    [[nodiscard]]
    inline uint64_t Allowed(int sq) const noexcept {
        // stay on the pin ray and answer the check
        return ((Pins.Pinned & IndexToMask(sq)) ? Pins.Rays[sq] : ~0ull) & CheckMask;
    }
};

[[nodiscard]]
static bool MoveGivesCheck(const Board& b, const CheckDetector& cd, uint64_t occ, Move move) {
    const int myOff = cd.MyOff;

    // direct or discovered check, without making the move
    const uint64_t fromMask = IndexToMask(move.StartingSquare);
    const uint64_t toMask = IndexToMask(move.TargetSquare);

    PieceType landingType = b.GetPieceAt(move.StartingSquare).Type;
    if (IsPromotion(move.Flag)) landingType = PromotionPiece(move.Flag);

    const bool isEnPassant = HasFlag(move.Flag, MoveFlag::EnPassant);

    // ep removes two pawns, can uncover something
    const bool isDC = isEnPassant || (fromMask & cd.DcCandidates);

    // non sliders: table lookup, no magics
    if (landingType == PieceType::Pawn && (toMask & cd.PawnChecks)) return true;
    if (landingType == PieceType::Knight && (toMask & cd.KnightChecks)) return true;

    // non slider, no dc potential: done
    if ((landingType == PieceType::Pawn || landingType == PieceType::Knight) && !isDC) return false;

    // new occupancy, shared by slider check and dc check
    uint64_t newOcc = (occ & ~fromMask) | toMask;

    if (isEnPassant) newOcc &= ~IndexToMask(EnPassantVictim(move));

    // slider direct check, newOcc covers a piece blocking its own ray
    if (landingType == PieceType::Bishop || landingType == PieceType::Queen)
        if (MagicBitboard::DiagonalAttacks(move.TargetSquare, newOcc) & cd.KingMask) return true;

    if (landingType == PieceType::Rook || landingType == PieceType::Queen)
        if (MagicBitboard::OrthogonalAttacks(move.TargetSquare, newOcc) & cd.KingMask) return true;

    // castle: check the rook's new square
    if (landingType == PieceType::King && IsCastle(move.Flag)) {
        const Move rookMove = CastleRookMove(move);
        const uint64_t cOcc = (newOcc & ~IndexToMask(rookMove.StartingSquare)) | IndexToMask(rookMove.TargetSquare);

        if (MagicBitboard::OrthogonalAttacks(rookMove.TargetSquare, cOcc) & cd.KingMask) return true;
    }

    // discovered check, only dc candidates pay for it
    if (isDC) {
        const uint64_t myBQ = (b.GetPieceMask(myOff + Idx::Bishop) | b.GetPieceMask(myOff + Idx::Queen)) & ~fromMask;
        const uint64_t myRQ = (b.GetPieceMask(myOff + Idx::Rook) | b.GetPieceMask(myOff + Idx::Queen)) & ~fromMask;

        if (MagicBitboard::DiagonalAttacks(cd.KingSq, newOcc) & myBQ) return true;
        if (MagicBitboard::OrthogonalAttacks(cd.KingSq, newOcc) & myRQ) return true;
    }

    return false;
}

template <bool CapturesOnly>
static inline void Push(Gen& g, Move move) {
    // qsearch captures never read the check flag
    if constexpr (!CapturesOnly) {
        if (g.FlagChecks && MoveGivesCheck(g.B, g.Cd, g.Occ, move)) move.Flag = AddFlag(move.Flag, MoveFlag::Check);
    }

    g.Out[g.Count++] = move;
}

template <bool CapturesOnly>
static inline void PushPromotions(Gen& g, int from, int to, MoveFlag flag) {
    constexpr MoveFlag Promotions[] = {
        MoveFlag::PromoteToQueen, MoveFlag::PromoteToRook,
        MoveFlag::PromoteToKnight, MoveFlag::PromoteToBishop
    };

    for (const MoveFlag promotion : Promotions) {
        Push<CapturesOnly>(g, Move(from, to, AddFlag(flag, promotion)));
    }
}

[[nodiscard]]
static bool EnPassantIsLegal(const Gen& g, int sq) {
    const int epSq = g.B.GetEnPassantSquare();
    const int capturedSq = g.IsBlack ? epSq - Files : epSq + Files;

    // must capture the checker or block the check
    if (!((IndexToMask(epSq) | IndexToMask(capturedSq)) & g.CheckMask)) return false;

    // a pinned pawn may only move along its pin
    if ((g.Pins.Pinned & IndexToMask(sq)) && !(g.Pins.Rays[sq] & IndexToMask(epSq))) return false;

    // two pawns leave at once, can open a line to the king
    // capturing pawn lands on the ep square, can block a ray too
    const uint64_t occAfterEP = (g.Occ & ~IndexToMask(sq) & ~IndexToMask(capturedSq)) | IndexToMask(epSq);
    const int kingSq = MaskToIndex(g.B.GetPieceMask(g.MyOff + Idx::King));

    const uint64_t enemyQueens = g.B.GetPieceMask(g.EnmOff + Idx::Queen);
    const uint64_t enemyRooksQueens = g.B.GetPieceMask(g.EnmOff + Idx::Rook) | enemyQueens;
    const uint64_t enemyBishopsQueens = g.B.GetPieceMask(g.EnmOff + Idx::Bishop) | enemyQueens;

    return !(
        (MagicBitboard::OrthogonalAttacks(kingSq, occAfterEP) & enemyRooksQueens) ||
        (MagicBitboard::DiagonalAttacks(kingSq, occAfterEP) & enemyBishopsQueens)
    );
}

template <bool CapturesOnly>
static void GenKing(Gen& g) {
    const int kingSq = MaskToIndex(g.B.GetPieceMask(g.MyOff + Idx::King));

    if (!g.ShouldProcess(kingSq)) return;

    const PieceColor enemyColor = InvertColor(g.Side);

    if constexpr (CapturesOnly) {
        // attack map only if there is something to capture
        if (uint64_t kingCaptures = LUTs::KingAttacks[kingSq] & g.Enemy) {
            kingCaptures &= ~GetAttackedSquares(g.B, enemyColor, g.Occ);

            for (; kingCaptures; kingCaptures &= kingCaptures - 1) {
                g.Out[g.Count++] = Move(kingSq, MaskToIndex(kingCaptures), MoveFlag::Capture);
            }
        }
    } else {
        const uint64_t attacked = GetAttackedSquares(g.B, enemyColor, g.Occ);

        for (uint64_t tmp = LUTs::KingAttacks[kingSq] & ~g.Friendly & ~attacked; tmp; tmp &= tmp - 1) {
            const int to = MaskToIndex(tmp);
            Push<false>(g, Move(kingSq, to, (g.Enemy & IndexToMask(to)) ? MoveFlag::Capture : MoveFlag::None));
        }

        // can't castle out of check
        if (g.CheckMask != ~0ull) return;

        const int ksRight = g.IsBlack ? CastlingRights::BlackKingSideBit : CastlingRights::WhiteKingSideBit;
        const int qsRight = g.IsBlack ? CastlingRights::BlackQueenSideBit : CastlingRights::WhiteQueenSideBit;

        // kingside
        if (
            // has right to castle
            (g.B.GetCastlingRights() & ksRight) &&
            // f and g are empty
            !(g.Occ & (IndexToMask(kingSq + 1) | IndexToMask(kingSq + 2))) &&
            // f and g aren't under attack
            !(attacked & (IndexToMask(kingSq + 1) | IndexToMask(kingSq + 2)))
        ) {
            Push<false>(g, Move(kingSq, kingSq + 2, MoveFlag::CastleKingSide));
        }

        // queenside
        if (
            // has right to castle
            (g.B.GetCastlingRights() & qsRight) &&
            // b, c and d are empty
            !(g.Occ & (IndexToMask(kingSq - 1) | IndexToMask(kingSq - 2) | IndexToMask(kingSq - 3))) &&
            // c and d aren't under attack
            !(attacked & (IndexToMask(kingSq - 1) | IndexToMask(kingSq - 2)))
        ) {
            Push<false>(g, Move(kingSq, kingSq - 2, MoveFlag::CastleQueenSide));
        }
    }
}

template <bool CapturesOnly>
static void GenPawns(Gen& g) {
    const int pushDir = g.IsBlack ? Files : -Files;
    const int promoRankMin = g.IsBlack ? 56 : 0;
    const int promoRankMax = g.IsBlack ? 63 : 7;
    const uint64_t homeRank = g.IsBlack ? 0x000000000000FF00ull : 0x00FF000000000000ull;

    const int epSq = g.B.GetEnPassantSquare();

    const auto isPromoSq = [&](int sq) { return sq >= promoRankMin && sq <= promoRankMax; };

    for (uint64_t tmp = g.B.GetPieceMask(g.MyOff); tmp; tmp &= tmp - 1) {
        const int sq = MaskToIndex(tmp);
        if (!g.ShouldProcess(sq)) continue;

        const uint64_t sqMask = IndexToMask(sq);
        const uint64_t allowed = g.Allowed(sq);
        const uint64_t diag = LUTs::PawnAttacks[g.IsBlack][sq];

        // captures
        for (uint64_t cap = diag & allowed & g.Enemy; cap; cap &= cap - 1) {
            const int to = MaskToIndex(cap);

            if (isPromoSq(to)) PushPromotions<CapturesOnly>(g, sq, to, MoveFlag::Capture);
            else Push<CapturesOnly>(g, Move(sq, to, MoveFlag::Capture));
        }

        // en-passant
        if (epSq != NullPos && (diag & IndexToMask(epSq)) && EnPassantIsLegal(g, sq)) {
            Push<CapturesOnly>(g, Move(sq, epSq, AddFlag(MoveFlag::EnPassant, MoveFlag::Capture)));
        }

        if constexpr (!CapturesOnly) {
            // single push
            const int to1 = sq + pushDir;
            const uint64_t to1mask = IndexToMask(to1);

            if (g.Occ & to1mask) continue;

            if (to1mask & allowed) {
                if (isPromoSq(to1)) PushPromotions<false>(g, sq, to1, MoveFlag::None);
                else Push<false>(g, Move(sq, to1, MoveFlag::None));
            }

            // double push from home rank
            if (sqMask & homeRank) {
                const int to2 = to1 + pushDir;
                const uint64_t to2mask = IndexToMask(to2);

                if (!(g.Occ & to2mask) && (to2mask & allowed)) {
                    Push<false>(g, Move(sq, to2, MoveFlag::PawnDoublePush));
                }
            }
        }
    }
}

template <bool CapturesOnly>
static inline void PushTargets(Gen& g, int sq, uint64_t targets) {
    for (; targets; targets &= targets - 1) {
        const int to = MaskToIndex(targets);

        if constexpr (CapturesOnly) {
            g.Out[g.Count++] = Move(sq, to, MoveFlag::Capture);
        } else {
            Push<false>(g, Move(sq, to, (g.Enemy & IndexToMask(to)) ? MoveFlag::Capture : MoveFlag::None));
        }
    }
}

template <bool CapturesOnly>
static void GenKnights(Gen& g) {
    const uint64_t targets = CapturesOnly ? g.Enemy : ~g.Friendly;

    // a pinned knight can never move
    for (uint64_t tmp = g.B.GetPieceMask(g.MyOff + Idx::Knight) & ~g.Pins.Pinned; tmp; tmp &= tmp - 1) {
        const int sq = MaskToIndex(tmp);
        if (!g.ShouldProcess(sq)) continue;

        PushTargets<CapturesOnly>(g, sq, LUTs::KnightAttacks[sq] & targets & g.CheckMask);
    }
}

template <bool CapturesOnly, typename AttackFn>
static void GenSliders(Gen& g, int pieceType, AttackFn attacks) {
    const uint64_t targets = CapturesOnly ? g.Enemy : ~g.Friendly;

    for (uint64_t tmp = g.B.GetPieceMask(g.MyOff + pieceType); tmp; tmp &= tmp - 1) {
        const int sq = MaskToIndex(tmp);
        if (!g.ShouldProcess(sq)) continue;

        PushTargets<CapturesOnly>(g, sq, attacks(sq, g.Occ) & targets & g.Allowed(sq));
    }
}

template <bool CapturesOnly>
static void Generate(const Board& board, PieceColor side, uint64_t checkMask, int filterIdx, Move* out, unsigned int& count, bool flagChecks = !CapturesOnly) {
    Gen g(board, side, checkMask, filterIdx, flagChecks, out, count);

    GenKing<CapturesOnly>(g);

    // double check, only the king moves
    if (checkMask == 0ull) return;

    GenPawns<CapturesOnly>(g);
    GenKnights<CapturesOnly>(g);

    GenSliders<CapturesOnly>(g, 1,
        [](int sq, uint64_t occ) -> uint64_t {
            return MagicBitboard::DiagonalAttacks(sq, occ);
        }
    );

    GenSliders<CapturesOnly>(g, 3,
        [](int sq, uint64_t occ) -> uint64_t {
            return MagicBitboard::OrthogonalAttacks(sq, occ);
        }
    );

    GenSliders<CapturesOnly>(g, 4,
        [](int sq, uint64_t occ) -> uint64_t {
            return MagicBitboard::CombinedAttacks(sq, occ);
        }
    );
}

void MoveGen::Legal(const Board& board, Move* out, unsigned int& count) {
    Legal(board, CheckMask(board), out, count);
}

void MoveGen::Legal(const Board& board, uint64_t checkMask, Move* out, unsigned int& count) {
    Generate<false>(board, board.GetSideToMove(), checkMask, -1, out, count);
}

void MoveGen::LegalUnflagged(const Board& board, uint64_t checkMask, Move* out, unsigned int& count) {
    Generate<false>(board, board.GetSideToMove(), checkMask, -1, out, count, false);
}

void MoveGen::FlagChecks(const Board& board, Move* moves, unsigned int count) {
    if (!count) return;

    const PieceColor side = board.GetSideToMove();
    const uint64_t friendly = board.GetOccupancyMap(side);
    const uint64_t occ = friendly | board.GetOccupancyMap(InvertColor(side));
    const bool isBlack = side == PieceColor::Black;
    const int enemyKing = MaskToIndex(board.GetPieceMask((isBlack ? 0 : Idx::Black) + Idx::King));
    const CheckDetector cd = BuildCheckDetector(board, isBlack, enemyKing, occ, friendly);

    for (unsigned int i = 0u; i < count; ++i) {
        if (MoveGivesCheck(board, cd, occ, moves[i])) moves[i].Flag = AddFlag(moves[i].Flag, MoveFlag::Check);
    }
}

void MoveGen::Captures(const Board& board, Move* out, unsigned int& count) {
    Captures(board, CheckMask(board), out, count);
}

void MoveGen::Captures(const Board& board, uint64_t checkMask, Move* out, unsigned int& count) {
    Generate<true>(board, board.GetSideToMove(), checkMask, -1, out, count);
}

void MoveGen::QueenPromotions(const Board& board, uint64_t checkMask, Move* out, unsigned int& count) {
    // double check, only the king moves
    if (checkMask == 0ull) return;

    Gen g(board, board.GetSideToMove(), checkMask, -1, false, out, count);

    const int pushDir = g.IsBlack ? Files : -Files;
    const uint64_t lastStep = g.IsBlack ? 0x00FF000000000000ull : 0x000000000000FF00ull;

    for (uint64_t tmp = board.GetPieceMask(g.MyOff) & lastStep; tmp; tmp &= tmp - 1) {
        const int sq = MaskToIndex(tmp);
        const int to = sq + pushDir;
        const uint64_t toMask = IndexToMask(to);

        if ((g.Occ & toMask) || !(toMask & g.Allowed(sq))) continue;

        g.Out[g.Count++] = Move(sq, to, MoveFlag::PromoteToQueen);
    }
}

#pragma region Board Queries

static void LegalNoCheckFlags(const Board& board, Move* out, unsigned int& count) {
    Generate<false>(board, board.GetSideToMove(), MoveGen::CheckMask(board), -1, out, count, false);
}

bool Board::IsUnderCheck() const {
    const int kingSq = MaskToIndex(m_PieceMask[PieceIndex(PieceType::King, m_SideToMove)]);
    return IsAttacked(*this, kingSq, InvertColor(m_SideToMove));
}

bool Board::IsPinned(int idx) const {
    const Piece piece = m_Mailbox[idx];
    if (piece.Type == PieceType::None) return false;

    const PinMasks pins = GetPinMasks(*this, piece.Color, GetOccupancyMap(piece.Color), GetOccupancyMap());

    return pins.Pinned & IndexToMask(idx);
}

bool Board::HasAnyLegalMoves() const {
    UninitArray<Move, MaxLegalMoves> moves;
    unsigned int numMoves = 0u;

    LegalNoCheckFlags(*this, moves, numMoves);

    return numMoves > 0u;
}

std::vector<Move> Board::GetLegalMoves() const {
    UninitArray<Move, MaxLegalMoves> moves;
    unsigned int numMoves = 0u;

    Legal(*this, moves, numMoves);

    return std::vector<Move>(moves.data(), moves.data() + numMoves);
}

std::vector<Move> Board::GetLegalMoves(int idx) const {
    const Piece piece = m_Mailbox[idx];
    if (piece.Type == PieceType::None) return {};

    UninitArray<Move, MaxLegalMoves> moves;
    unsigned int numMoves = 0u;

    // uses the piece's color even if it isn't their turn
    Generate<false>(*this, piece.Color, GetCheckMask(*this, piece.Color, GetOccupancyMap()), idx, moves, numMoves);

    return std::vector<Move>(moves.data(), moves.data() + numMoves);
}

#pragma region Perft

uint64_t MoveGen::Perft(const Board& board, int depth) {
    if (depth <= 0) return 1ull;

    UninitArray<Move, MaxLegalMoves> moves;
    unsigned int numMoves = 0u;

    LegalNoCheckFlags(board, moves, numMoves);

    // last depth: count without making the move
    if (depth == 1) return numMoves;

    uint64_t total = 0ull;

    for (unsigned int i = 0u; i < numMoves; ++i) {
        Board copy = board;
        copy.DoMove(moves[i]);

        total += Perft(copy, depth - 1);
    }

    return total;
}

std::vector<std::pair<Move, uint64_t>> MoveGen::Divide(const Board& board, int depth) {
    UninitArray<Move, MaxLegalMoves> moves;
    unsigned int numMoves = 0u;

    Legal(board, moves, numMoves);

    std::vector<std::pair<Move, uint64_t>> result;
    result.reserve(numMoves);

    for (unsigned int i = 0u; i < numMoves; ++i) {
        Board copy = board;
        copy.DoMove(moves[i]);

        result.emplace_back(moves[i], Perft(copy, depth - 1));
    }

    return result;
}
