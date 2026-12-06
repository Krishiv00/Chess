#include "GUI/Game/EngineRunner.hpp"

#include <limits>

EngineRunner::~EngineRunner() {
    stopAll();
}

void EngineRunner::stopAll() {
    if (!m_Thread.joinable()) return;

    m_Thread.request_stop();
    m_Thread.join();
}

void EngineRunner::Search(const Chess::Game& game, const SearchLimit& limit, bool suggestion) {
    if (m_Thinking) return;

    stopAll();

    m_Thinking = true;

    // the thread works on its own copy of the game
    m_Thread = std::jthread([this, game, limit, suggestion](std::stop_token stop) {
        const Chess::Move best = limit.ByDepth
            ? m_Engine.FindBestMoveByDepth(game, limit.Depth, limit.UseBook, stop)
            : m_Engine.FindBestMoveByThinkTime(game, limit.TimeMs, limit.UseBook, stop);

        std::lock_guard lock(m_Mutex);
        m_Thinking = false;
        m_Result = Result{best, suggestion};
    });
}

void EngineRunner::Ponder(Chess::Game game) {
    if (m_Thinking) return;

    stopAll();

    const Chess::Move reply = m_Engine.FindBestMoveByDepth(game, 1);

    if (!reply) return;

    game.DoMove(reply);

    if (!game.GetBoard().HasAnyLegalMoves()) return;

    m_Thread = std::jthread([this, game = std::move(game)](std::stop_token stop) {
        (void)m_Engine.FindBestMoveByTime(game, std::numeric_limits<int>::max(), false, stop);
    });
}

void EngineRunner::StopPonder() {
    if (m_Thinking) return;

    stopAll();
}

void EngineRunner::Skip() {
    if (m_Thinking) m_Thread.request_stop();
}

void EngineRunner::Reset() {
    stopAll();

    std::lock_guard lock(m_Mutex);
    m_Result.reset();
    m_Thinking = false;
}

std::optional<EngineRunner::Result> EngineRunner::Take() {
    std::lock_guard lock(m_Mutex);

    std::optional<Result> result;
    result.swap(m_Result);

    return result;
}
