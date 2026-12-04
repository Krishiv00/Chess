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
        // masks for 6 piece types for 2 colors
        uint64_t m_PieceMask[6 * 2]{};
        Piece m_Mailbox[Ranks * Files];

        // efficiency
        uint64_t m_ColorOcc[2]{};

        // pieces, side to move, castling rights and the en passant file
        uint64_t m_Hash{0};
        uint64_t m_PawnAndKingHash{0};

        // material and piece square sums, kept up to date by every move
        int m_IncMg{0};
        int m_IncEg{0};
        int m_Phase{0};

        uint16_t m_FullMoveNumber{1};

        uint8_t m_CastlingRights{0};
        uint8_t m_EnPassantSquare{NullPos};
        uint8_t m_HalfMoveClock{0};

        PieceColor m_SideToMove{PieceColor::White};

        void refreshDerivedState();

        [[nodiscard]]
        bool hasInsufficientMinors() const noexcept;

    public:
        // call once before any board is made
        static void Init();

        // zobrist components, used for detecting upcoming repetitions
        [[nodiscard]] static uint64_t ZobristPieceKey(int pieceIdx, int sq) noexcept;
        [[nodiscard]] static uint64_t ZobristSideKey() noexcept;

        // starting position
        Board();

        // the placement has to be a plausible position, see Notation::IsPlausible
        explicit Board(const Placement& placement);

        [[nodiscard]]
        Placement GetPlacement() const;

        void DoMove(Move move);

        // passes the turn, only meant for the search
        void DoNullMove();

        // flips the side to move without playing anything, hash included
        void FlipSideToMove();

        [[nodiscard]]
        bool IsUnderCheck() const;

        [[nodiscard]]
        bool HasAnyLegalMoves() const;

        [[nodiscard]]
        inline bool FiftyMoveRule() const noexcept {
            return m_HalfMoveClock >= 100;
        }

        [[nodiscard]]
        inline bool HasInsufficientMaterial() const noexcept {
            // any pawns, rooks or queens = mating material always possible
            if (
                m_PieceMask[0] || m_PieceMask[6] ||
                m_PieceMask[3] || m_PieceMask[9] ||
                m_PieceMask[4] || m_PieceMask[10]
            ) {
                return false;
            }

            return hasInsufficientMinors();
        }

        // history holds the hash of every position played so far with the current one last
        [[nodiscard]]
        bool IsThreefoldRepetition(std::span<const uint64_t> history) const noexcept;

        [[nodiscard]]
        std::vector<Move> GetLegalMoves() const;

        // legal moves of the piece standing on idx, whoever it belongs to
        [[nodiscard]]
        std::vector<Move> GetLegalMoves(int idx) const;

        // material of a side in pawns, kings not counted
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

        [[nodiscard]]
        inline uint64_t GetOccupancyMap(PieceColor color) const noexcept {
            return m_ColorOcc[static_cast<int>(color)];
        }

        [[nodiscard]]
        inline uint64_t GetOccupancyMap() const noexcept {
            return m_ColorOcc[0] | m_ColorOcc[1];
        }

        // incremental evaluation state: material + piece square sums and the game phase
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

    public:
        Game();
        explicit Game(const Board& board);

        void Reset(const Board& board);

        void DoMove(Move move);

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

    // where the rook goes when the king makes this castling move
    [[nodiscard]]
    constexpr inline Move CastleRookMove(Move king) noexcept {
        const bool kingSide = HasFlag(king.Flag, MoveFlag::CastleKingSide);

        return Move(
            static_cast<uint8_t>(king.StartingSquare + (kingSide ? 3 : -4)),
            static_cast<uint8_t>(king.TargetSquare + (kingSide ? -1 : 1))
        );
    }

    // the square of the pawn an en passant capture removes
    [[nodiscard]]
    constexpr inline int EnPassantVictim(Move move) noexcept {
        return move.TargetSquare > move.StartingSquare ? move.TargetSquare - Files : move.TargetSquare + Files;
    }
}
