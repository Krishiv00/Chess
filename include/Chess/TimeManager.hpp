#pragma once

#include <cstdint>
#include <deque>
#include <optional>

#include "Chess/Board.hpp"

namespace Chess {
    constexpr inline const int DefaultMoveOverhead = 10; // ms
    constexpr inline const int DefaultMinimumThinkingTime = 30; // ms
    constexpr inline const int DefaultMaxPonderTime = 60'000; // ms

    struct TimeControl {
        int Wtime{-1};
        int Btime{-1};
        int Winc{0};
        int Binc{0};
        int Movestogo{0};
        int Movetime{-1};

        // not part of uci, filled by ClockTracker
        int Lag{0}; // ms our clock loses per move outside the search
    };

    struct TimeSettings {
        int MoveOverhead{DefaultMoveOverhead};
        int MinimumThinkingTime{DefaultMinimumThinkingTime};
    };

    struct TimeBudget {
        int Soft; // ms to aim for
        int Hard; // ms never to pass
        int Extra{0}; // ms of banked lead a critical move may add
        // a game on the clock
        bool Clock{false};
    };

    // what makes the current best move an easy or a hard choice
    struct MoveTraits {
        int LegalMoves{0};
        bool Recapture{false};
        bool OnlyRecapture{false};
        bool Sacrifice{false};
        bool OnlyGoodMove{false};
        // the move simply wins a piece or more
        bool WinsMaterial{false};
        // past the opening, where a level score can mean a clock race
        bool LateGame{false};
    };

    struct IterationResult {
        int64_t ElapsedMs;

        int Depth;
        int Score;
        float RootEffort;

        Move BestMove;
        MoveTraits Traits{};
    };

    // adjusts the soft target as the search goes
    class SoftLimit {
    private:
        bool m_HasPrevious{false};
        Move m_PreviousMove{};
        int m_StableIterations{0};
        int m_Depth{0};

        int64_t m_LastElapsedMs{0};
        int64_t m_LastIterationMs{0};

        float m_Scale{1.f};
        float m_NextIterationMs{0.f};

        float m_Changes{0.f};
        float m_ScoreAverage{0.f};
        float m_Need{0.f}; // 0..1, how much of Extra to use

        std::optional<int> m_LastMoveScore;
        bool m_Flat{false}; // drawn looking
        // obvious or already won, not worth finishing a long iteration for
        bool m_Easy{false};

        [[nodiscard]]
        float target(const TimeBudget& budget) const noexcept;

    public:
        inline void SetLastMoveScore(std::optional<int> score) noexcept {
            m_LastMoveScore = score;
        }

        // iterations in a row with the same best move
        [[nodiscard]]
        inline int StableIterations() const noexcept {
            return m_StableIterations;
        }

        // drawn looking: move fast and let the clock decide
        [[nodiscard]]
        inline bool Flat() const noexcept {
            return m_Flat;
        }

        // the latest a running iteration may go on, never past budget.Hard
        [[nodiscard]]
        int Limit(const TimeBudget& budget) const noexcept;

        // call after every finished iteration
        void Observe(const IterationResult& result) noexcept;

        // don't start another iteration
        [[nodiscard]]
        bool ShouldStop(const TimeBudget& budget) const noexcept;

        // target already passed, abandon even a running iteration
        [[nodiscard]]
        bool Expired(const TimeBudget& budget, int64_t elapsedMs) const noexcept;
    };

    // learns lag from the clocks of successive moves
    class ClockTracker {
    private:
        // latest lag samples
        std::deque<int> m_Samples;
        int m_LastMove{-1};
        int m_LastClock{0};
        int m_LastThinkMs{-1};
        int m_Lag{0};

    public:
        void Reset() noexcept;

        // call once per own turn, fills Lag
        void Observe(const Board& board, TimeControl& timeControl);

        // time from receiving the clock to sending the move
        inline void Moved(int thinkMs) noexcept {
            m_LastThinkMs = thinkMs;
        }
    };

    namespace TimeManager {
        [[nodiscard]]
        TimeBudget FromClock(const Board& board, const TimeControl& timeControl, const TimeSettings& settings);

        [[nodiscard]]
        TimeBudget FromThinkTime(const Board& board, int baseTimeMs, const TimeSettings& settings);
    }
}
