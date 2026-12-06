#pragma once

#include <iostream>
#include <thread>
#include <cstdint>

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
    };

    GoParams parseGoParams(const std::string& command) const;

    void stopCurrentSearch();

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

    std::jthread m_SearchThread;

public:
    UciHandler();
    ~UciHandler();

    void HandleCommand(const std::string& command);
};
