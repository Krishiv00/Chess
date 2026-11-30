#pragma once

#include <atomic>
#include <optional>
#include <thread>

#include "Chess/Chess.hpp"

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
    void stopAll();

    Chess::Engine m_Engine;

    std::jthread m_Thread;

    std::atomic<bool> m_Thinking{false};

    std::mutex m_Mutex;
    std::optional<Result> m_Result;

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

    void Ponder(Chess::Game game);
    void StopPonder();

    void Skip();
    void Reset();

    [[nodiscard]]
    inline bool Thinking() const noexcept {
        return m_Thinking;
    }

    [[nodiscard]]
    std::optional<Result> Take();
};
