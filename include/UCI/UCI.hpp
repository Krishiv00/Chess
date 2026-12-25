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
        bool Perft{false};
        bool Infinite{false};
        bool Ponder{false};
    };

    GoParams parseGoParams(const std::string& command) const;

    void stopCurrentSearch();

    // search thread: answer, then think ahead on the opponent's time
    void runSearch(Chess::Game game, GoParams params, std::shared_ptr<Chess::PonderControl> control, bool ownBook, bool ponder, std::stop_token stop);
    bool activatePonder(const GoParams& params);
    void commandPonderHit();
    [[nodiscard]]
    bool searchingSilently();

    void doUciMove(const std::string& uci);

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
    // pondering on its own: nobody asked, so nothing is printed
    bool m_Silent{false};
    std::string m_LastInfo;
    Chess::ClockTracker m_Clock;
    // when the running search got its clock
    std::chrono::steady_clock::time_point m_ClockStart{};

    // last member, joins before the rest is destroyed
    std::jthread m_SearchThread;

public:
    UciHandler();
    ~UciHandler();

    void HandleCommand(const std::string& command);
};
