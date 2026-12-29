#include "GUI/Shared/App/EngineRunner.hpp"

EngineRunner::EngineRunner() {
    // runs on the search thread
    m_Engine.SetInfoCallback([this](const Chess::SearchInfo& info) {
        // a book move comes with a placeholder score
        if (!m_Report || info.Nodes <= 1) return;

        std::lock_guard lock(m_Mutex);
        m_Reading = PositionReading{m_SearchKey, {Chess::Engine::ToEvaluation(info, m_SearchSide), info.Depth, false}};
    });
}

void EngineRunner::watch(const Chess::Game& game, bool report) noexcept {
    m_SearchKey = PositionKey(game);
    m_SearchSide = game.GetBoard().GetSideToMove();
    m_Report = report;
}

EngineRunner::~EngineRunner() {
    stopAll();
}

void EngineRunner::stopAll() {
    m_Ponder.reset();

    if (!m_Thread.joinable()) return;

    m_Thread.request_stop();
    m_Thread.join();
}

void EngineRunner::publish(const Chess::Game& game, const Chess::SearchResult& result, bool suggestion, bool ownMove) {
    m_Thinking = false;
    m_Result = Result{result.Best, suggestion};

    // hints and moves played for the user leave nothing to ponder
    if (!ownMove) return;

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
    if (limit.Clock.has_value() != m_PonderLimit.Clock.has_value()) return false;
    if (limit.ByDepth && limit.Depth != m_PonderLimit.Depth) return false;

    // published before the hit, the search thread reads it once released
    m_Thinking = true;

    if (limit.ByDepth) m_Engine.PonderHitByDepth(*m_Ponder);
    else if (limit.Clock) m_Engine.PonderHitByClock(*m_Ponder, game, *limit.Clock);
    else m_Engine.PonderHitByBaseTime(*m_Ponder, game, limit.TimeMs);

    m_Ponder.reset();

    return true;
}

void EngineRunner::Search(const Chess::Game& game, const SearchLimit& limit, bool suggestion, bool ownMove) {
    if (m_Thinking) return;

    // a suggestion is marked, not played, so it never takes over a ponder
    if (ownMove && adoptPonder(game, limit)) return;

    // wrong guess or no ponder, start over
    stopAll();

    m_Thinking = true;

    // thread uses its own copy of the game
    m_Thread = std::jthread([this, game, limit, suggestion, ownMove](std::stop_token stop) {
        // catch all scores only match the bar's when the engine plays its own side
        watch(game, ownMove || !m_Engine.GetCatchAll());

        const Chess::SearchResult result = limit.ByDepth
            ? m_Engine.FindBestMoveByDepth(game, limit.Depth, limit.UseBook, stop)
            : limit.Clock
            ? m_Engine.FindBestMoveByClock(game, *limit.Clock, limit.UseBook, stop)
            : m_Engine.FindBestMoveByBaseTime(game, limit.TimeMs, limit.UseBook, stop);

        std::lock_guard lock(m_Mutex);
        publish(game, result, suggestion, ownMove);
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
        // only the engine's own side ponders
        watch(game, true);

        const Chess::SearchResult result = limit.ByDepth
            ? m_Engine.PonderByDepth(game, *control, limit.Depth, limit.UseBook, stop)
            : limit.Clock
            ? m_Engine.PonderByClock(game, *control, *limit.Clock, limit.UseBook, stop)
            : m_Engine.PonderByBaseTime(game, *control, limit.TimeMs, limit.UseBook, stop);

        std::lock_guard lock(m_Mutex);

        // stopped before the hit
        if (!m_Thinking) return;

        publish(game, result, false, true);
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
    m_Reading.reset();
    m_Thinking = false;
}

void EngineRunner::Cancel() {
    if (!m_Ponder) Reset();
}

std::optional<EngineRunner::Result> EngineRunner::Take() {
    std::lock_guard lock(m_Mutex);

    std::optional<Result> result;
    result.swap(m_Result);

    return result;
}

std::optional<PositionReading> EngineRunner::TakeReading() {
    std::lock_guard lock(m_Mutex);

    std::optional<PositionReading> reading;
    reading.swap(m_Reading);

    return reading;
}

AnalysisRunner::AnalysisRunner() {
    // runs on the search thread, m_Side and m_Key only change while that thread is down
    m_Engine.SetInfoCallback([this](const Chess::SearchInfo& info) {
        std::lock_guard lock(m_Mutex);
        m_Latest = PositionReading{m_Key, {Chess::Engine::ToEvaluation(info, m_Side), info.Depth, false}};
    });
}

bool AnalysisRunner::SetRules(bool catchAll, Chess::PieceColor engineColor) {
    if (catchAll == m_CatchAll && (!catchAll || engineColor == m_CatchColor)) return false;

    Stop();

    m_CatchAll = catchAll;
    m_CatchColor = engineColor;

    // either change makes the engine drop its table before the next search
    m_Engine.SetCatchAll(catchAll);
    m_Engine.SetEngineColor(engineColor);

    return true;
}

void AnalysisRunner::Analyse(const Chess::Game& game, int depth) {
    if (m_Game && m_Game->Matches(game) && m_Depth >= depth) return;

    Stop();

    m_Game = game;
    m_Side = game.GetBoard().GetSideToMove();
    m_Key = PositionKey(game);
    m_Depth = depth;
    m_Busy = true;

    m_Thread = std::jthread([this, game, depth](std::stop_token stop) {
        m_Engine.AnalyseByDepth(game, depth, stop);

        {
            std::lock_guard lock(m_Mutex);

            // ended on its own: depth reached or a mate
            if (m_Latest && !stop.stop_requested()) {
                // short of the depth asked for: a mate, deeper won't change it
                if (m_Latest->Value.Depth < depth) m_Latest->Value.Done = true;
            }
        }

        m_Busy = false;
    });
}

void AnalysisRunner::Stop() {
    if (m_Thread.joinable()) {
        m_Thread.request_stop();
        m_Thread.join();
    }

    m_Game.reset();
    m_Busy = false;

    std::lock_guard lock(m_Mutex);
    m_Latest.reset();
}

void AnalysisRunner::NewGame() {
    Stop();
    m_Engine.NewGame();
}

std::optional<PositionReading> AnalysisRunner::Latest() const {
    std::lock_guard lock(m_Mutex);
    return m_Latest;
}
