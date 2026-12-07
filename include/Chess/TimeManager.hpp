#pragma once

#include <cstdint>

#include "Chess/Board.hpp"

namespace Chess {
    constexpr inline const int DefaultMoveOverhead = 10; // ms
    constexpr inline const int DefaultMinimumThinkingTime = 30; // ms

    struct TimeControl {
        int Wtime{-1};
        int Btime{-1};
        int Winc{0};
        int Binc{0};
        int Movestogo{0};
        int Movetime{-1};
    };

    struct TimeSettings {
        int MoveOverhead{DefaultMoveOverhead};
        int MinimumThinkingTime{DefaultMinimumThinkingTime};
    };

    struct TimeBudget {
        int Soft;
        int Hard;
    };

    struct IterationResult {
        int64_t ElapsedMs;

        int Depth;
        int Score;
        float RootEffort;

        Move BestMove;
    };

    class SoftLimit {
    private:
        int m_SoftMs;

        bool m_HasPrevious{false};
        Move m_PreviousMove{};
        int m_PreviousScore{0};
        int m_StableIterations{0};

        int64_t m_LastElapsedMs{0};
        int64_t m_LastIterationMs{0};

    public:
        explicit SoftLimit(int softMs) noexcept : m_SoftMs(softMs) {}

        [[nodiscard]]
        bool ShouldStop(const IterationResult& result) noexcept;
    };

    namespace TimeManager {
        [[nodiscard]]
        TimeBudget FromClock(const Board& board, const TimeControl& timeControl, const TimeSettings& settings);

        [[nodiscard]]
        TimeBudget FromThinkTime(const Board& board, int baseTimeMs, const TimeSettings& settings);
    }
}
