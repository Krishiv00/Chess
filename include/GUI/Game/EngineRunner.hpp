#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>

#include "Chess/Chess.hpp"
#include "GUI/Tables.hpp"

struct SearchLimit {
    bool ByDepth{false};
    int TimeMs{250};
    int Depth{12};
    bool UseBook{true};
};

class EngineRunner final {
public:
    struct Result {
        Chess::Move Move;
        bool Suggestion;
    };

private:
    // position after our move, and the reply we expect
    struct Expected {
        Chess::Game Position;
        Chess::Move Reply;
    };

    void stopAll();
    void publish(const Chess::Game& game, const Chess::SearchResult& result, bool suggestion);

    // turns a matching ponder into the real search
    bool adoptPonder(const Chess::Game& game, const SearchLimit& limit);

    Chess::Engine m_Engine;

    std::jthread m_Thread;

    std::atomic<bool> m_Thinking{false};

    std::mutex m_Mutex;
    std::optional<Result> m_Result;
    std::optional<Expected> m_Expected;

    // the position being pondered and the link to that search
    std::shared_ptr<Chess::PonderControl> m_Ponder;
    Chess::Game m_PonderGame;
    SearchLimit m_PonderLimit;

public:
    EngineRunner() = default;
    ~EngineRunner();

    EngineRunner(const EngineRunner&) = delete;
    EngineRunner& operator=(const EngineRunner&) = delete;

    [[nodiscard]]
    inline Chess::Engine& Engine() noexcept {
        return m_Engine;
    }

    void Search(const Chess::Game& game, const SearchLimit& limit, bool suggestion);

    void Ponder(const Chess::Game& game, const SearchLimit& limit);
    void StopPonder();

    void Skip(); // cut the search short, still gives a move
    void Reset(); // drop the search and any pending answer

    [[nodiscard]]
    inline bool Thinking() const noexcept {
        return m_Thinking;
    }

    [[nodiscard]]
    std::optional<Result> Take();
};

// searches one position in the background, the reading gets better with every depth
class AnalysisRunner final {
public:
    struct Reading {
        Chess::Evaluation Eval;
        int Depth;
        bool Done;
    };

private:
    Chess::Engine m_Engine{Tables::Analysis::HashMB};

    std::optional<Chess::Game> m_Game;
    Chess::PieceColor m_Side{Chess::PieceColor::White};

    mutable std::mutex m_Mutex;
    std::optional<Reading> m_Latest;

    // last member, joins before the rest is destroyed
    std::jthread m_Thread;

public:
    AnalysisRunner();

    AnalysisRunner(const AnalysisRunner&) = delete;
    AnalysisRunner& operator=(const AnalysisRunner&) = delete;

    // keeps going if it already is on this position
    void Analyse(const Chess::Game& game);
    void Stop();
    void NewGame();

    [[nodiscard]]
    std::optional<Reading> Latest() const;
};
