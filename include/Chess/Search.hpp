#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <stop_token>

#include "Chess/Board.hpp"
#include "Chess/TimeManager.hpp"

namespace Chess {
    struct SearchInfo {
        int Depth;
        int SelDepth;

        // centipawns from the point of view of the side to move
        int Score;
        // moves until checkmate from the point of view of the side to move
        std::optional<int> Mate;

        uint64_t Nodes;
        int64_t TimeMs;

        Move BestMove;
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

        // searches for exactly this long, or until stopped
        [[nodiscard]]
        Move FindBestMoveByTime(const Game& game, int thinkTimeMs, bool useOpeningBook = true, std::stop_token stop = {});

        // plays against a clock, the engine decides how much of it to use
        [[nodiscard]]
        Move FindBestMoveByClock(const Game& game, const TimeControl& timeControl, bool useOpeningBook = true, std::stop_token stop = {});

        // there is no clock, the engine thinks around the base time and takes less or more depending on the position
        [[nodiscard]]
        Move FindBestMoveByThinkTime(const Game& game, int baseTimeMs, bool useOpeningBook = true, std::stop_token stop = {});

        [[nodiscard]]
        Move FindBestMoveByDepth(const Game& game, int depth, bool useOpeningBook = true, std::stop_token stop = {});

        // how well White is doing, from 0 (lost) to 1 (won)
        [[nodiscard]]
        float GetConfidence(const Game& game, int thinkTimeMs, std::stop_token stop = {});
    };
}
