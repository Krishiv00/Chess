#include "GUI/Game/EngineRunner.hpp"

EngineRunner::~EngineRunner() {
    stopAll();
}

void EngineRunner::stopAll() {
    m_Ponder.reset();

    if (!m_Thread.joinable()) return;

    m_Thread.request_stop();
    m_Thread.join();
}

void EngineRunner::publish(const Chess::Game& game, const Chess::SearchResult& result, bool suggestion) {
    m_Thinking = false;
    m_Result = Result{result.Best, suggestion};

    if (suggestion) return;

    // keep the reply to ponder on
    m_Expected.reset();

    if (!result.Reply) return;

    m_Expected = Expected{game, result.Reply};
    m_Expected->Position.DoMove(result.Best);
}

bool EngineRunner::adoptPonder(const Chess::Game& game, const SearchLimit& limit) {
    if (!m_Ponder || !m_PonderGame.Matches(game)) return false;

    // settings changed since: that search would end on the wrong terms
    if (limit.ByDepth != m_PonderLimit.ByDepth || limit.UseBook != m_PonderLimit.UseBook) return false;
    if (limit.ByDepth && limit.Depth != m_PonderLimit.Depth) return false;

    // published before the hit, the search thread reads it once released
    m_Thinking = true;

    if (limit.ByDepth) m_Engine.PonderHitByDepth(*m_Ponder);
    else m_Engine.PonderHitByBaseTime(*m_Ponder, game, limit.TimeMs);

    m_Ponder.reset();

    return true;
}

void EngineRunner::Search(const Chess::Game& game, const SearchLimit& limit, bool suggestion) {
    if (m_Thinking) return;

    // a suggestion is marked, not played, so it never takes over a ponder
    if (!suggestion && adoptPonder(game, limit)) return;

    // wrong guess or no ponder, start over
    stopAll();

    m_Thinking = true;

    // thread uses its own copy of the game
    m_Thread = std::jthread([this, game, limit, suggestion](std::stop_token stop) {
        const Chess::SearchResult result = limit.ByDepth
            ? m_Engine.FindBestMoveByDepth(game, limit.Depth, limit.UseBook, stop)
            : m_Engine.FindBestMoveByBaseTime(game, limit.TimeMs, limit.UseBook, stop);

        std::lock_guard lock(m_Mutex);
        publish(game, result, suggestion);
    });
}

void EngineRunner::Ponder(const Chess::Game& game, const SearchLimit& limit) {
    if (m_Thinking) return;

    stopAll();

    Chess::Game expected = game;

    {
        // only if this is the position after our last move
        std::lock_guard lock(m_Mutex);

        if (!m_Expected || !m_Expected->Position.Matches(game)) return;

        expected.DoMove(m_Expected->Reply);
    }

    m_Ponder = std::make_shared<Chess::PonderControl>();
    m_PonderGame = expected;
    m_PonderLimit = limit;

    m_Thread = std::jthread([this, game = std::move(expected), control = m_Ponder, limit](std::stop_token stop) {
        const Chess::SearchResult result = limit.ByDepth
            ? m_Engine.PonderByDepth(game, *control, limit.Depth, limit.UseBook, stop)
            : m_Engine.PonderByBaseTime(game, *control, limit.TimeMs, limit.UseBook, stop);

        std::lock_guard lock(m_Mutex);

        // stopped before the hit
        if (!m_Thinking) return;

        publish(game, result, false);
    });
}

void EngineRunner::StopPonder() {
    if (m_Thinking) return;

    stopAll();
}

void EngineRunner::Skip() {
    // move now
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

AnalysisRunner::AnalysisRunner() {
    // runs on the search thread, m_Side only changes while that thread is down
    m_Engine.SetInfoCallback([this](const Chess::SearchInfo& info) {
        std::lock_guard lock(m_Mutex);
        m_Latest = Reading{Chess::Engine::ToEvaluation(info, m_Side), info.Depth, false};
    });
}

void AnalysisRunner::Analyse(const Chess::Game& game) {
    if (m_Game && m_Game->Matches(game)) return;

    Stop();

    m_Game = game;
    m_Side = game.GetBoard().GetSideToMove();

    m_Thread = std::jthread([this, game](std::stop_token stop) {
        (void)m_Engine.FindBestMoveByDepth(game, Tables::Analysis::MaxDepth, false, stop);

        std::lock_guard lock(m_Mutex);

        // ended on its own: depth reached, mate or only one move
        if (m_Latest && !stop.stop_requested()) m_Latest->Done = true;
    });
}

void AnalysisRunner::Stop() {
    if (m_Thread.joinable()) {
        m_Thread.request_stop();
        m_Thread.join();
    }

    m_Game.reset();

    std::lock_guard lock(m_Mutex);
    m_Latest.reset();
}

void AnalysisRunner::NewGame() {
    Stop();
    m_Engine.NewGame();
}

std::optional<AnalysisRunner::Reading> AnalysisRunner::Latest() const {
    std::lock_guard lock(m_Mutex);
    return m_Latest;
}
