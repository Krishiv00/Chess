#pragma once

#include <chrono>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include "Chess/Chess.hpp"

class UciHandler {
private:
    struct Options {
        static inline bool Ponder;
        static inline bool OwnBook;
    };

    struct GoParams {
        Chess::TimeControl Time;
        int Depth{-1};
        uint64_t Nodes{0}; // 0 = no limit
        bool Perft{false};
        bool Infinite{false};
        bool Ponder{false};
    };

    GoParams parseGoParams(const std::string& command) const;

    void stopCurrentSearch();

    void runSearch(const Chess::Game& game, const GoParams& params, const std::shared_ptr<Chess::PonderControl>& control, bool ownBook, bool ponder, std::stop_token stop);
    void commandPonderHit();

    bool doUciMove(const std::string& uci);

    void commandStop();
    void commandUci() const;
    void commandIsReady();
    void commandUciNewGame();
    void commandPosition(const std::string& command);
    void commandGo(const std::string& command);
    void commandSetOption(const std::string& command);
    void commandFlip();
    void commandDebug() const;

    Chess::Game m_Game;
    Chess::Engine m_Engine;

    // below: shared with the search thread, guarded by m_Mutex
    std::mutex m_Mutex;
    std::shared_ptr<Chess::PonderControl> m_Ponder; // set while a go ponder waits for the hit
    Chess::Game m_PonderGame;
    GoParams m_PonderParams;
    Chess::ClockTracker m_Clock;
    // when the running search got its clock
    std::chrono::steady_clock::time_point m_ClockStart{};

    // last member, joins before the rest is destroyed
    std::jthread m_SearchThread;

public:
    UciHandler();
    ~UciHandler();

    void HandleCommand(const std::string& line);

    // any run of spaces, tabs or line ends becomes one space, none at either end
    [[nodiscard]]
    static std::string Trim(const std::string& command);
};
