#pragma once

#include <cstddef>
#include <cstdint>

#if defined(_MSC_VER)
#include <intrin.h>
#endif

namespace Chess {
    constexpr inline const char* EngineName = "Chess++";

    constexpr inline const int Ranks = 8;
    constexpr inline const int Files = 8;

    constexpr inline const int NullPos = Ranks * Files; // no square

    // most legal moves any position can have
    constexpr inline const int MaxLegalMoves = 218;

    constexpr inline const char* DefaultFEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

    enum class MoveFlag : uint8_t {
        None = 0,

        EnPassant = 1 << 0,
        PawnDoublePush = 1 << 1,
        Capture = 1 << 2,
        Check = 1 << 3,

        PromoteToKnight = 1 << 4,
        PromoteToBishop = 2 << 4,
        PromoteToRook = 3 << 4,
        PromoteToQueen = 4 << 4,

        CastleKingSide = 5 << 4,
        CastleQueenSide = 6 << 4,
    };

    // upper bits are one value, not separate flags: promotion or castle
    constexpr inline const uint8_t FlagGroupMask = 0b1110000;

    enum class PieceType : uint8_t {
        Pawn, Bishop, Knight,
        Rook, Queen, King,
        None
    };

    enum class PieceColor : bool {
        White, Black
    };

    namespace CastlingRights {
        enum : uint8_t {
            WhiteKingSideBit = 1 << 0,
            WhiteQueenSideBit = 1 << 1,
            BlackKingSideBit = 1 << 2,
            BlackQueenSideBit = 1 << 3,
        };
    }

    constexpr inline const MoveFlag PromotionFlags[] = {
        MoveFlag::PromoteToQueen, MoveFlag::PromoteToKnight,
        MoveFlag::PromoteToRook, MoveFlag::PromoteToBishop
    };

    constexpr inline const PieceType PromotionTypes[] = {
        PieceType::Queen, PieceType::Knight,
        PieceType::Rook, PieceType::Bishop
    };

    namespace Idx {
        constexpr inline const int Pawn = static_cast<int>(PieceType::Pawn);
        constexpr inline const int Bishop = static_cast<int>(PieceType::Bishop);
        constexpr inline const int Knight = static_cast<int>(PieceType::Knight);
        constexpr inline const int Rook = static_cast<int>(PieceType::Rook);
        constexpr inline const int Queen = static_cast<int>(PieceType::Queen);
        constexpr inline const int King = static_cast<int>(PieceType::King);
        constexpr inline const int Black = 6;
    }

    constexpr inline const int PieceValues[] = {
        1, 3, 3, 5, 9, 0
    };

    struct Piece {
        Piece() = default;
        Piece(PieceType type, PieceColor color) : Type(type), Color(color) {}

        PieceType Type : 3;
        PieceColor Color : 1;
    };

    constexpr inline bool IsPromotion(MoveFlag flag) noexcept;

    struct Move {
        Move() = default;
        constexpr Move(uint8_t start, uint8_t target) : StartingSquare(start), TargetSquare(target) {}
        constexpr Move(uint8_t start, uint8_t target, MoveFlag flag) : StartingSquare(start), TargetSquare(target), Flag(flag) {}

        uint8_t StartingSquare{NullPos};
        uint8_t TargetSquare{NullPos};

        MoveFlag Flag{MoveFlag::None};

        [[nodiscard]]
        // besides the squares, only the promotion piece matters
        inline bool operator==(Move other) const noexcept {
            if ((StartingSquare ^ other.StartingSquare) | (TargetSquare ^ other.TargetSquare)) return false;
            if (!IsPromotion(Flag) || !IsPromotion(other.Flag)) return true;

            return (static_cast<uint8_t>(Flag) & FlagGroupMask) == (static_cast<uint8_t>(other.Flag) & FlagGroupMask);
        }

        [[nodiscard]]
        // from == to is no move
        constexpr inline operator bool() const noexcept {
            return StartingSquare != TargetSquare;
        }
    };

#pragma region Squares

    [[nodiscard]]
        constexpr inline int To2DIndex(int rank, int file) noexcept {
        return rank * Files + file;
    }

    [[nodiscard]]
    constexpr inline uint64_t IndexToMask(int idx) noexcept {
        return 1ull << idx;
    }

    [[nodiscard]]
    constexpr inline int MaskToIndex(uint64_t mask) noexcept {
        return __builtin_ctzll(mask);
    }

    [[nodiscard]]
    constexpr inline int NumBitsOn(uint64_t mask) noexcept {
        return __builtin_popcountll(mask);
    }

    [[nodiscard]]
    constexpr inline int ToRank(int idx) noexcept {
        return idx / Files;
    }

    [[nodiscard]]
    constexpr inline int ToFile(int idx) noexcept {
        return idx % Files;
    }

    [[nodiscard]]
    constexpr inline uint64_t FileMask(int file) noexcept {
        return 0x0101010101010101ull << file;
    }

#pragma region Pieces

    [[nodiscard]]
        constexpr inline PieceColor InvertColor(PieceColor color) noexcept {
        return color == PieceColor::White ? PieceColor::Black : PieceColor::White;
    }

    // index into the 12 piece masks, white first
    [[nodiscard]]
    constexpr inline int PieceIndex(PieceType type, PieceColor color) noexcept {
        const int pt = static_cast<int>(type);
        return color == PieceColor::Black ? (pt + 6) : pt;
    }

    [[nodiscard]]
    constexpr inline char PieceToChar(Piece p) noexcept {
        constexpr char Chars[] = {'p', 'b', 'n', 'r', 'q', 'k'};
        const char c = Chars[static_cast<int>(p.Type)];

        return p.Color == PieceColor::White ? static_cast<char>(c - 'a' + 'A') : c;
    }

#pragma region Move Flags

    [[nodiscard]]
        constexpr inline bool HasFlag(MoveFlag value, MoveFlag flag) noexcept {
        const uint8_t f = static_cast<uint8_t>(flag);

        // group values compare whole, single bits with and
        if (f & FlagGroupMask) {
            return (static_cast<uint8_t>(value) & FlagGroupMask) == f;
        }

        return static_cast<uint8_t>(value) & f;
    }

    [[nodiscard]]
    constexpr inline MoveFlag AddFlag(MoveFlag base, MoveFlag flag) noexcept {
        return static_cast<MoveFlag>(static_cast<uint8_t>(base) | static_cast<uint8_t>(flag));
    }

    [[nodiscard]]
    constexpr inline bool IsPromotion(MoveFlag flag) noexcept {
        const uint8_t group = static_cast<uint8_t>(flag) & FlagGroupMask;

        return (
            group >= static_cast<uint8_t>(MoveFlag::PromoteToKnight) &&
            group <= static_cast<uint8_t>(MoveFlag::PromoteToQueen)
        );
    }

    [[nodiscard]]
    constexpr inline bool IsCastle(MoveFlag flag) noexcept {
        const uint8_t group = static_cast<uint8_t>(flag) & FlagGroupMask;

        return (
            group == static_cast<uint8_t>(MoveFlag::CastleKingSide) ||
            group == static_cast<uint8_t>(MoveFlag::CastleQueenSide)
        );
    }

    [[nodiscard]]
    constexpr inline PieceType PromotionPiece(MoveFlag flag) noexcept {
        if (HasFlag(flag, MoveFlag::PromoteToQueen)) return PieceType::Queen;
        if (HasFlag(flag, MoveFlag::PromoteToRook)) return PieceType::Rook;
        if (HasFlag(flag, MoveFlag::PromoteToKnight)) return PieceType::Knight;
        return PieceType::Bishop;
    }

#pragma region Low Level Helpers

    // 64 bit key to [0, n), no division
    [[nodiscard]]
        inline std::size_t FastRange(uint64_t key, std::size_t n) noexcept {
    #if defined(__SIZEOF_INT128__)
        return static_cast<std::size_t>((static_cast<unsigned __int128>(key) * n) >> 64);
    #elif defined(_MSC_VER) && defined(_M_X64)
        return static_cast<std::size_t>(__umulh(key, static_cast<uint64_t>(n)));
    #else
        return static_cast<std::size_t>(key % n);
    #endif
    }

    inline void PrefetchAddress(const void* p) noexcept {
    #if defined(__GNUC__) || defined(__clang__)
        __builtin_prefetch(p);
    #elif defined(_MSC_VER)
        _mm_prefetch(static_cast<const char*>(p), _MM_HINT_T0);
    #else
        (void)p;
    #endif
    }

    // stack buffer without ctor, for move lists filled right away
    template <typename T, std::size_t N>
    class UninitArray {
    private:
        alignas(T) unsigned char m_Storage[sizeof(T) * N];

    public:
        UninitArray() noexcept {}

        [[nodiscard]]
        inline T* data() noexcept {
            return reinterpret_cast<T*>(m_Storage);
        }

        [[nodiscard]]
        inline T& operator[](std::size_t i) noexcept {
            return data()[i];
        }

        [[nodiscard]]
        inline operator T* () noexcept {
            return data();
        }
    };
}
