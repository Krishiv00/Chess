#pragma once

#include <span>
#include <vector>

#include "Chess/Shared.hpp"

namespace Chess {
    // description of a position
    struct Placement {
        Placement() {
            for (Piece& piece : Squares) piece = Piece(PieceType::None, PieceColor::White);
        }

        Piece Squares[Ranks * Files];

        PieceColor SideToMove{PieceColor::White};

        uint8_t CastlingRights{0};
        uint8_t EnPassantSquare{NullPos};
        uint8_t HalfMoveClock{0};
        uint16_t FullMoveNumber{1};
    };

    enum class Outcome : uint8_t {
        Ongoing,
        Checkmate,
        Stalemate,
        FiftyMoveRule,
        ThreefoldRepetition,
        InsufficientMaterial
    };

    class Board {
    private:
        // hot in movegen: occupancy, masks, side, rights, ep
        // derived from the masks, kept for speed
        uint64_t m_ColorOcc[2]{};
        // 6 types x 2 colors, white first
        uint64_t m_PieceMask[6 * 2]{};
        PieceColor m_SideToMove{PieceColor::White};
        uint8_t m_CastlingRights{0};
        uint8_t m_EnPassantSquare{NullPos};
        uint8_t m_HalfMoveClock{0};

        // true while m_Hash contains the ep file key
        bool m_EnPassantHashed{false};

        // zobrist: pieces, side, castling, ep file (only if ep is legal)
        uint64_t m_Hash{0};
        // pawns and kings only
        uint64_t m_PawnAndKingHash{0};

        // material + pst sums and phase, updated by every move
        int m_IncMg{0};
        int m_IncEg{0};
        int m_Phase{0};

        Piece m_Mailbox[Ranks * Files];

        uint16_t m_FullMoveNumber{1};

        void refreshDerivedState();

        // puts the ep key in or takes it out of m_Hash, needs a fully updated board
        void refreshEnPassantHash() noexcept;

        [[nodiscard]]
        bool hasInsufficientMinors() const noexcept;

    public:
        // call once before any board is made
        static void Init();

        // zobrist keys, for upcoming repetition checks
        [[nodiscard]]
        static uint64_t ZobristPieceKey(int pieceIdx, int sq) noexcept;
        [[nodiscard]]
        static uint64_t ZobristSideKey() noexcept;

        // starting position
        Board();

        // placement must be plausible, see Notation::IsPlausible
        explicit Board(const Placement& placement);

        [[nodiscard]]
        Placement GetPlacement() const;

        void DoMove(Move move);

        // null move, search only: clears ep and flips the side
        void DoNullMove();

        // flips side + hash, ep square stays
        void FlipSideToMove();

        [[nodiscard]]
        bool IsUnderCheck() const;

        // the piece on idx shields its own king from a slider, any color
        [[nodiscard]]
        bool IsPinned(int idx) const;

        [[nodiscard]]
        bool HasAnyLegalMoves() const;

        [[nodiscard]]
        inline bool FiftyMoveRule() const noexcept {
            return m_HalfMoveClock >= 100;
        }

        [[nodiscard]]
        inline bool HasInsufficientMaterial() const noexcept {
            // pawn, rook or queen (masks 0/6, 3/9, 4/10) = can always mate
            if (
                m_PieceMask[0] || m_PieceMask[6] ||
                m_PieceMask[3] || m_PieceMask[9] ||
                m_PieceMask[4] || m_PieceMask[10]
            ) {
                return false;
            }

            return hasInsufficientMinors();
        }

        // history = hashes of all played positions, current last
        [[nodiscard]]
        bool IsThreefoldRepetition(std::span<const uint64_t> history) const noexcept;

        [[nodiscard]]
        std::vector<Move> GetLegalMoves() const;

        // legal moves of the piece on idx, any color
        [[nodiscard]]
        std::vector<Move> GetLegalMoves(int idx) const;

        // side's material in pawns, no king
        [[nodiscard]]
        int GetMaterial(PieceColor color) const noexcept;

        [[nodiscard]]
        inline PieceColor GetSideToMove() const noexcept {
            return m_SideToMove;
        }

        [[nodiscard]]
        inline uint16_t GetFullMoveNumber() const noexcept {
            return m_FullMoveNumber;
        }

        [[nodiscard]]
        inline uint8_t GetHalfMoveClock() const noexcept {
            return m_HalfMoveClock;
        }

        [[nodiscard]]
        inline uint8_t GetCastlingRights() const noexcept {
            return m_CastlingRights;
        }

        [[nodiscard]]
        inline uint8_t GetEnPassantSquare() const noexcept {
            return m_EnPassantSquare;
        }

        [[nodiscard]]
        inline uint64_t GetHash() const noexcept {
            return m_Hash;
        }

        [[nodiscard]]
        inline uint64_t GetPawnAndKingHash() const noexcept {
            return m_PawnAndKingHash;
        }

        [[nodiscard]]
        inline uint64_t GetPieceMask(int idx) const noexcept {
            return m_PieceMask[idx];
        }

        [[nodiscard]]
        inline const uint64_t* GetPieceMasks() const noexcept {
            return m_PieceMask;
        }

        [[nodiscard]]
        inline Piece GetPieceAt(int position) const noexcept {
            return m_Mailbox[position];
        }

        // one color
        [[nodiscard]]
        inline uint64_t GetOccupancyMap(PieceColor color) const noexcept {
            return m_ColorOcc[static_cast<int>(color)];
        }

        // both colors
        [[nodiscard]]
        inline uint64_t GetOccupancyMap() const noexcept {
            return m_ColorOcc[0] | m_ColorOcc[1];
        }

        // incremental eval state
        [[nodiscard]]
        inline int GetIncrementalMg() const noexcept {
            return m_IncMg;
        }

        [[nodiscard]]
        inline int GetIncrementalEg() const noexcept {
            return m_IncEg;
        }

        [[nodiscard]]
        inline int GetPhase() const noexcept {
            return m_Phase;
        }
    };

    class Game {
    private:
        Board m_Board;
        std::vector<uint64_t> m_History;
        int m_RecaptureSquare{NullPos};

    public:
        Game();
        explicit Game(const Board& board);

        void Reset(const Board& board);

        void DoMove(Move move);

        // where the last move captured, NullPos if it didn't
        [[nodiscard]]
        inline int GetRecaptureSquare() const noexcept {
            return m_RecaptureSquare;
        }

        // same position reached through the same positions
        [[nodiscard]]
        bool Matches(const Game& other) const noexcept;

        [[nodiscard]]
        bool IsThreefoldRepetition() const noexcept;

        [[nodiscard]]
        Outcome GetOutcome() const;

        [[nodiscard]]
        inline const Board& GetBoard() const noexcept {
            return m_Board;
        }

        [[nodiscard]]
        inline std::span<const uint64_t> GetHistory() const noexcept {
            return m_History;
        }
    };

    // rook's half of a castle
    [[nodiscard]]
    constexpr inline Move CastleRookMove(Move king) noexcept {
        const bool kingSide = HasFlag(king.Flag, MoveFlag::CastleKingSide);

        return Move(
            static_cast<uint8_t>(king.StartingSquare + (kingSide ? 3 : -4)),
            static_cast<uint8_t>(king.TargetSquare + (kingSide ? -1 : 1))
        );
    }

    // square of the pawn an ep capture removes
    [[nodiscard]]
    constexpr inline int EnPassantVictim(Move move) noexcept {
        return move.TargetSquare > move.StartingSquare ? move.TargetSquare - Files : move.TargetSquare + Files;
    }
}
