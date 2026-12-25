#pragma once

#include <array>
#include <cstdint>
#include <deque>
#include <optional>

#include "Chess/Board.hpp"

namespace Chess {
    constexpr inline const int DefaultMoveOverhead = 10; // ms
    constexpr inline const int DefaultMinimumThinkingTime = 30; // ms
    constexpr inline const int DefaultPonderFactor = 2; // x think time, 0 = infinite
    constexpr inline const int MaxPonderFactor = 100;

    struct TimeControl {
        int Wtime{-1};
        int Btime{-1};
        int Winc{0};
        int Binc{0};
        int Movestogo{0};
        int Movetime{-1};

        // not part of uci, filled by ClockTracker
        int Lag{0}; // ms our clock loses per move outside the search
        int StartClock{-1}; // our clock on the first move of the game
        bool Ponder{false}; // we also get to think on the opponent's time
    };

    struct TimeSettings {
        int MoveOverhead{DefaultMoveOverhead};
        int MinimumThinkingTime{DefaultMinimumThinkingTime};
    };

    struct TimeBudget {
        int Soft; // ms to aim for
        int Hard; // ms never to pass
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
    };

    struct IterationResult {
        int64_t ElapsedMs;

        int Depth;
        int Score;
        float RootEffort;
        int BestMoveChanges; // times the root changed its mind this iteration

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

        // clock games
        float m_ClockScale{1.f};
        float m_RootChanges{0.f};
        int m_ChangeDepth{0};
        std::array<int, 4> m_Scores{}; // scores of the last iterations
        int m_ScoreSlot{0};
        float m_TimeReduction{1.f};
        float m_LastTimeReduction{1.f};

        std::optional<int> m_LastMoveScore;
        [[nodiscard]]
        float target(const TimeBudget& budget) const noexcept;

        void observeClock(const IterationResult& result) noexcept;

    public:
        inline void SetLastMove(std::optional<int> score, float timeReduction) noexcept {
            m_LastMoveScore = score;
            m_LastTimeReduction = timeReduction;
        }

        // how settled this move was, the next one gets some of the saved time
        [[nodiscard]]
        inline float TimeReduction() const noexcept {
            return m_TimeReduction;
        }

        // iterations in a row with the same best move
        [[nodiscard]]
        inline int StableIterations() const noexcept {
            return m_StableIterations;
        }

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
        int m_StartClock{-1};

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
