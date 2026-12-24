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
    void command_ponderhit();
    [[nodiscard]]
    bool searchingSilently();

    void doUciMove(const std::string& uci);

    void command_stop();
    void command_uci() const;
    void command_isready();
    void command_ucinewgame();
    void command_position(const std::string& command);
    void command_go(const std::string& command);
    void command_setoption(const std::string& command);
    void command_flip();
    void command_debug() const;

    Chess::Game m_Game;
    Chess::Engine m_Engine;

    // below: shared with the search thread, guarded by m_Mutex
    std::mutex m_Mutex;
    std::shared_ptr<Chess::PonderControl> m_Ponder;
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
