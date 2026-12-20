#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <stop_token>

#include "Chess/Board.hpp"
#include "Chess/TimeManager.hpp"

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
    };

    // white pov
    struct Evaluation {
        int Score;
        std::optional<int> Mate;
        float Confidence;
    };

    class Engine {
    private:
        struct Impl;
        std::unique_ptr<Impl> m_Impl;

    public:
        // call after MoveGen::Init
        static void Init();

        explicit Engine(unsigned int hashSizeMb = 128);
        ~Engine();

        Engine(const Engine&) = delete;
        Engine& operator=(const Engine&) = delete;

        void SetContempt(int contempt);
        void SetThreads(unsigned int threads);
        void SetHashSize(unsigned int sizeMb);

        void SetCatchAll(bool value);
        void SetEngineColor(PieceColor color);

        void SetMoveOverhead(int ms);
        void SetMinimumThinkingTime(int ms);

        void NewGame();
        void ClearHash();

        void Prepare();

        [[nodiscard]]
        int GetContempt() const noexcept;

        [[nodiscard]]
        unsigned int GetThreads() const noexcept;

        [[nodiscard]]
        unsigned int GetHashSize() const noexcept;

        [[nodiscard]]
        bool GetCatchAll() const noexcept;

        [[nodiscard]]
        int GetMoveOverhead() const noexcept;

        [[nodiscard]]
        int GetMinimumThinkingTime() const noexcept;

        void SetInfoCallback(std::function<void(const SearchInfo&)> callback);

        // fixed time, or until stopped
        [[nodiscard]]
        Move FindBestMoveByFixedTime(const Game& game, int thinkTimeMs, bool useOpeningBook = true, std::stop_token stop = {});

        // engine picks how much clock to use
        [[nodiscard]]
        Move FindBestMoveByClock(const Game& game, const TimeControl& timeControl, bool useOpeningBook = true, std::stop_token stop = {});

        // no clock, thinks around base time, more or less by position
        [[nodiscard]]
        Move FindBestMoveByBaseTime(const Game& game, int baseTimeMs, bool useOpeningBook = true, std::stop_token stop = {});

        [[nodiscard]]
        Move FindBestMoveByDepth(const Game& game, int depth, bool useOpeningBook = true, std::stop_token stop = {});

        [[nodiscard]]
        Evaluation Evaluate(const Game& game, int thinkTimeMs, std::stop_token stop = {});
    };
}
