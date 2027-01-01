#pragma once

#include <cstdint>
#include <utility>
#include <vector>

#include "Chess/Board.hpp"

namespace Chess::MoveGen {
    // builds all lookup tables
    void Init();

    namespace LUTs {
        // diagonal captures only, by pawn color
        inline uint64_t PawnAttacks[2][64];
        inline uint64_t KnightAttacks[64];
        inline uint64_t KingAttacks[64];
        // squares between a and b, 0 if not aligned
        inline uint64_t RayBetween[64][64];
    }

    namespace MagicBitboard {
        struct Magic {
            uint64_t Mask;
            uint64_t Number;
            int Shift;
            uint64_t* Attacks;
        };

        inline Magic OrthogonalMagics[64];
        inline Magic DiagonalMagics[64];

        [[nodiscard]]
        inline uint64_t OrthogonalAttacks(int sq, uint64_t occ) noexcept {
            const Magic& m = OrthogonalMagics[sq];
            return m.Attacks[((occ & m.Mask) * m.Number) >> m.Shift];
        }

        [[nodiscard]]
        inline uint64_t DiagonalAttacks(int sq, uint64_t occ) noexcept {
            const Magic& m = DiagonalMagics[sq];
            return m.Attacks[((occ & m.Mask) * m.Number) >> m.Shift];
        }

        [[nodiscard]]
        inline uint64_t CombinedAttacks(int sq, uint64_t occ) noexcept {
            return OrthogonalAttacks(sq, occ) | DiagonalAttacks(sq, occ);
        }
    }

    // computes the check mask itself
    void Legal(const Board& board, Move* out, unsigned int& count);
    void Captures(const Board& board, Move* out, unsigned int& count);

    // takes a check mask you already have
    void Legal(const Board& board, uint64_t checkMask, Move* out, unsigned int& count);
    void Captures(const Board& board, uint64_t checkMask, Move* out, unsigned int& count);

    // like Legal but without MoveFlag::Check, which FlagChecks can add to the moves that need it
    void LegalUnflagged(const Board& board, uint64_t checkMask, Move* out, unsigned int& count);
    void FlagChecks(const Board& board, Move* moves, unsigned int count);

    void QueenPromotions(const Board& board, uint64_t checkMask, Move* out, unsigned int& count);

    // ~0 no check, 0 double check, else squares that capture or block the checker
    [[nodiscard]]
    uint64_t CheckMask(const Board& board);

    // checkers of the side to move
    [[nodiscard]]
    uint64_t Checkers(const Board& board);

    [[nodiscard]]
    bool IsAttacked(const Board& board, int position, PieceColor attacker);

    // can the side to move legally capture en passant
    [[nodiscard]]
    bool CanCaptureEnPassant(const Board& board) noexcept;

    // leaf count, for testing movegen
    [[nodiscard]]
    uint64_t Perft(const Board& board, int depth);

    // leaf count per root move
    [[nodiscard]]
    std::vector<std::pair<Move, uint64_t>> Divide(const Board& board, int depth);
}
