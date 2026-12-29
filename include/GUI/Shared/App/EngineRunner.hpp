#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>

#include "Chess/Chess.hpp"
#include "Chess/TimeManager.hpp"
#include "GUI/Shared/Tables.hpp"

struct SearchLimit {
    bool ByDepth{false};
    int TimeMs{250};
    int Depth{12};
    bool UseBook{true};

    // set in a clock game: the engine budgets its own time, as it does over uci
    std::optional<Chess::TimeControl> Clock;
};

// a score for one position, from the analysis or from the engine's own search
struct Reading {
    Chess::Evaluation Eval;
    int Depth;
    bool Done; // no deeper look will change it
};

struct PositionReading {
    uint64_t Key;
    Reading Value;
};

// identifies a position at its place in the game, so repetitions stay apart
[[nodiscard]]
inline uint64_t PositionKey(const Chess::Game& game) noexcept {
    return game.GetBoard().GetHash() ^ (0x9E3779B97F4A7C15ull * game.GetHistory().size());
}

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
    // called on the search thread before a search of this position
    void watch(const Chess::Game& game, bool report) noexcept;
    void publish(const Chess::Game& game, const Chess::SearchResult& result, bool suggestion, bool ownMove);

    // turns a matching ponder into the real search
    bool adoptPonder(const Chess::Game& game, const SearchLimit& limit);

    Chess::Engine m_Engine;

    std::atomic<bool> m_Thinking{false};

    std::mutex m_Mutex;
    std::optional<Result> m_Result;
    std::optional<Expected> m_Expected;

    // the position being pondered and the link to that search
    std::shared_ptr<Chess::PonderControl> m_Ponder;
    Chess::Game m_PonderGame;
    SearchLimit m_PonderLimit;

    // position being searched, only the search thread touches these
    uint64_t m_SearchKey{0};
    Chess::PieceColor m_SearchSide{Chess::PieceColor::White};
    bool m_Report{false};

    // newest report of the running search
    std::optional<PositionReading> m_Reading;

    // last member, joins before the rest is destroyed
    std::jthread m_Thread;

public:
    EngineRunner();
    ~EngineRunner();

    EngineRunner(const EngineRunner&) = delete;
    EngineRunner& operator=(const EngineRunner&) = delete;

    [[nodiscard]]
    inline Chess::Engine& Engine() noexcept {
        return m_Engine;
    }

    // ownMove: the engine plays this as its own side in a game, only then is there
    // a reply worth pondering on
    void Search(const Chess::Game& game, const SearchLimit& limit, bool suggestion, bool ownMove);

    void Ponder(const Chess::Game& game, const SearchLimit& limit);
    void StopPonder();

    void Skip(); // cut the search short, still gives a move
    void Reset(); // drop the search and any pending answer
    void Cancel(); // the same, but a ponder goes on

    [[nodiscard]]
    inline bool Thinking() const noexcept {
        return m_Thinking;
    }

    [[nodiscard]]
    std::optional<Result> Take();

    [[nodiscard]]
    std::optional<PositionReading> TakeReading();
};

// searches one position in the background, the reading gets better with every depth
class AnalysisRunner final {
private:
    Chess::Engine m_Engine{Tables::Analysis::HashMB};

    std::optional<Chess::Game> m_Game;
    Chess::PieceColor m_Side{Chess::PieceColor::White};
    uint64_t m_Key{0};
    int m_Depth{0};
    std::atomic<bool> m_Busy{false};

    bool m_CatchAll{false};
    Chess::PieceColor m_CatchColor{Chess::PieceColor::White};

    mutable std::mutex m_Mutex;
    std::optional<PositionReading> m_Latest;

    // last member, joins before the rest is destroyed
    std::jthread m_Thread;

public:
    AnalysisRunner();

    AnalysisRunner(const AnalysisRunner&) = delete;
    AnalysisRunner& operator=(const AnalysisRunner&) = delete;

    // how positions are scored, engineColor only matters with catchAll.
    // true if that changed: earlier readings no longer hold
    [[nodiscard]]
    bool SetRules(bool catchAll, Chess::PieceColor engineColor);

    // keeps going if it already is on this position and aims deep enough
    void Analyse(const Chess::Game& game, int depth);
    void Stop();
    void NewGame();

    // still searching
    [[nodiscard]]
    inline bool Busy() const noexcept {
        return m_Busy;
    }

    [[nodiscard]]
    std::optional<PositionReading> Latest() const;
};
