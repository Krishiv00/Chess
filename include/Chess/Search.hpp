#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <stop_token>

#include "Chess/Board.hpp"
#include "Chess/TimeManager.hpp"

struct SearchState;

namespace Chess {
    struct SearchInfo {
        uint64_t Nodes;
        int64_t TimeMs;

        // moves to mate, side to move pov
        std::optional<int> Mate;

        int Depth;
        int SelDepth;
        // cp, side to move pov
        int Score;

        Move BestMove;

        // which line this is, 1 = best. only analysis asks for more
        unsigned int Line{1u};
    };

    // white pov
    struct Evaluation {
        int Score;
        std::optional<int> Mate;
        float Confidence; // 0..1, white winning
    };

    struct SearchResult {
        Move Best;
        Move Reply; // expected answer to Best, may be null
    };

    // shared between a ponder search and whoever reports the hit
    class PonderControl {
    private:
        friend class Engine;
        friend struct ::SearchState;

        std::mutex m_Mutex;
        std::condition_variable_any m_Changed;

        // published last, the two fields below are fixed once it reads true
        std::atomic<bool> m_Hit{false};
        std::optional<TimeBudget> m_Budget; // none = depth limited
        std::chrono::steady_clock::time_point m_HitTime{};

        // what the search learned, only its own thread touches these
        std::optional<int> m_Score;
        float m_TimeReduction{1.f};
        std::optional<int> m_MateDue;
        uint64_t m_MateRoot{0};

        void hit(std::optional<TimeBudget> budget) noexcept;
        void waitForHit(std::stop_token stop);
    };

    class Engine {
    private:
        struct Impl;
        std::unique_ptr<Impl> m_Impl;

        [[nodiscard]]
        SearchResult ponder(const Game& game, PonderControl& control, bool timed, TimeBudget budget, bool useOpeningBook, std::stop_token stop);

    public:
        // call after MoveGen::Init
        static void Init();

        explicit Engine(unsigned int hashSizeMb = 128);
        ~Engine();

        Engine(const Engine&) = delete;
        Engine& operator=(const Engine&) = delete;

        void SetThreads(unsigned int threads);
        // lines every search reports, the move played is always from line 1
        void SetMultiPV(unsigned int lines);
        void SetHashSize(unsigned int sizeMb);

        void SetCatchAll(bool value);
        void SetEngineColor(PieceColor color);

        void SetMoveOverhead(int ms);
        void SetPonderFactor(int factor);
        void SetMinimumThinkingTime(int ms);

        void NewGame();
        void ClearHash();

        // apply pending changes now if no search is running
        void Prepare();

        // ponder blocks until hit or stopped
        [[nodiscard]]
        SearchResult PonderByClock(const Game& game, PonderControl& control, const TimeControl& timeControl, bool useOpeningBook = true, std::stop_token stop = {});

        [[nodiscard]]
        SearchResult PonderByBaseTime(const Game& game, PonderControl& control, int baseTimeMs, bool useOpeningBook = true, std::stop_token stop = {});

        [[nodiscard]]
        SearchResult PonderByDepth(const Game& game, PonderControl& control, int depth, bool useOpeningBook = true, std::stop_token stop = {});

        void PonderHitByClock(PonderControl& control, const Game& game, const TimeControl& timeControl) const;
        void PonderHitByBaseTime(PonderControl& control, const Game& game, int baseTimeMs) const;
        void PonderHitByDepth(PonderControl& control) const;

        // a search report, scored for the side to move, as an evaluation from white's side
        [[nodiscard]]
        static Evaluation ToEvaluation(const SearchInfo& info, PieceColor sideToMove) noexcept;

        [[nodiscard]]
        unsigned int GetThreads() const noexcept;
        [[nodiscard]]
        unsigned int GetMultiPV() const noexcept;

        [[nodiscard]]
        unsigned int GetHashSize() const noexcept;

        [[nodiscard]]
        bool GetCatchAll() const noexcept;

        [[nodiscard]]
        int GetMoveOverhead() const noexcept;
        [[nodiscard]]
        int GetPonderFactor() const noexcept;

        [[nodiscard]]
        int GetMinimumThinkingTime() const noexcept;

        void SetInfoCallback(std::function<void(const SearchInfo&)> callback);

        // fixed time, or until stopped
        [[nodiscard]]
        SearchResult FindBestMoveByFixedTime(const Game& game, int thinkTimeMs, bool useOpeningBook = true, std::stop_token stop = {});

        // engine picks how much clock to use
        [[nodiscard]]
        SearchResult FindBestMoveByClock(const Game& game, const TimeControl& timeControl, bool useOpeningBook = true, std::stop_token stop = {});

        // visits at most that many nodes, no clock
        [[nodiscard]]
        SearchResult FindBestMoveByNodes(const Game& game, uint64_t nodes, bool useOpeningBook = true, std::stop_token stop = {});

        // no clock, thinks around base time, more or less by position
        [[nodiscard]]
        SearchResult FindBestMoveByBaseTime(const Game& game, int baseTimeMs, bool useOpeningBook = true, std::stop_token stop = {});

        [[nodiscard]]
        SearchResult FindBestMoveByDepth(const Game& game, int depth, bool useOpeningBook = true, std::stop_token stop = {});

        // to a depth for reading the score, not for choosing a move
        void AnalyseByDepth(const Game& game, int depth, std::stop_token stop = {}, unsigned int lines = 1u);

        [[nodiscard]]
        Evaluation Evaluate(const Game& game, int thinkTimeMs, std::stop_token stop = {});
    };
}
