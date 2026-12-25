#include "Chess/TimeManager.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "Chess/Eval.hpp"

using namespace Chess;

// time shares and factors
static constexpr inline const double HardLimitFactor = 3.0;
static constexpr inline const float TargetCalibration = 1.2f;
static constexpr inline const double IncrementShare = 0.9;
// cp, the game is as good as over
static constexpr inline const int DecidedScore = 700;
static constexpr inline const float WonScale = 0.5f;
static constexpr inline const float FreeMaterialEase = 0.25f;
static constexpr inline const int EasyMinDepth = 8;
// bounds on how far one position can shrink or stretch its time
static constexpr inline const float MinScale = 0.3f;
static constexpr inline const float MaxScale = 2.5f;
// share of the banked lead one critical move may use
static constexpr inline const double BankShare = 0.2;
// cp, drawn looking
static constexpr inline const int FlatScore = 20;
// lag samples kept
static constexpr inline const std::size_t LagWindow = 5;

[[nodiscard]]
static double PhaseFactor(const Board& board) noexcept {
    // more time in the middlegame, peaks at half material
    const double material = 1.0 - Eval::EndgameWeight(board);
    return 0.85 + 0.45 * 4.0 * material * (1.0 - material);
}

[[nodiscard]]
static TimeBudget Finalize(double idealMs, int ceiling, int floorMs) noexcept {
    const double cap = static_cast<double>(ceiling);

    const int soft = std::clamp(static_cast<int>(std::min(idealMs, cap)), std::max(1, floorMs), ceiling);
    const int hard = std::clamp(static_cast<int>(std::min(idealMs * HardLimitFactor, cap)), soft, ceiling);

    return {soft, hard};
}

[[nodiscard]]
// winning chances from 0 to 1, a pawn matters when level, hardly when a queen up
static float WinChance(float score) noexcept {
    return 1.f / (1.f + std::exp(-score / 250.f));
}

[[nodiscard]]
static float Ease(const MoveTraits& traits) noexcept {
    // share of the normal time an obvious choice deserves
    float ease = 1.f;

    if (traits.OnlyGoodMove) ease = 0.35f;
    if (traits.Recapture) ease = std::min(ease, traits.OnlyRecapture ? 0.45f : 0.65f);
    // usually a check with few ways out
    if (traits.LegalMoves <= 3) ease = std::min(ease, 0.6f);

    return ease;
}

void SoftLimit::Observe(const IterationResult& result) noexcept {
    // the budget is set before the search, this bends it as the picture changes
    // stable or obvious move: less time. changing best move, falling score: more
    const int64_t iterationMs = result.ElapsedMs - m_LastElapsedMs;
    const bool changed = m_HasPrevious && !(result.BestMove == m_PreviousMove);

    m_StableIterations = (m_HasPrevious && !changed) ? m_StableIterations + 1 : 0;

    const float growth = m_LastIterationMs > 0
        ? std::clamp(static_cast<float>(iterationMs) / static_cast<float>(m_LastIterationMs), 1.3f, 3.f)
        : 2.f;

    const float score = static_cast<float>(result.Score);

    // worse than a moment ago, or than what our last move expected
    float drop = 0.f;

    if (m_HasPrevious && result.Depth >= 6) {
        // in winning chances, not centipawns: +14 to +13 is no reason to think
        drop = std::clamp((WinChance(m_ScoreAverage) - WinChance(score)) / 0.06f, 0.f, 1.f);

        if (m_LastMoveScore) drop = std::max(drop, std::clamp((WinChance(static_cast<float>(*m_LastMoveScore)) - WinChance(score)) / 0.08f, 0.f, 1.f));
    }

    static constexpr float StabilityScale[] = {1.5f, 1.3f, 1.15f, 1.f, 0.9f, 0.8f, 0.75f, 0.7f};

    // cut short only once deep enough to have seen simple traps, and nothing looks wrong
    const bool trusted = result.Depth >= EasyMinDepth && m_StableIterations >= 2 && drop < 0.25f && !result.Traits.Sacrifice;
    float ease = trusted ? Ease(result.Traits) : 1.f;

    // a gifted piece needs no long look, one repeat of the move is enough
    if (result.Traits.WinsMaterial && result.Depth >= EasyMinDepth && m_StableIterations >= 1 && drop < 0.25f) {
        ease = std::min(ease, FreeMaterialEase);
    }

    const bool won = result.Score > DecidedScore && result.Depth >= EasyMinDepth && drop < 0.25f;

    // target scale
    float scale = StabilityScale[std::min(m_StableIterations, 7)];
    scale *= std::clamp(1.6f - result.RootEffort, 0.7f, 1.3f);
    scale *= 1.f + 0.6f * drop;
    if (result.Traits.Sacrifice) scale *= 1.25f;
    scale *= ease;
    if (won) scale = std::min(scale, WonScale);

    // shallow iterations flip around too much to mean anything
    if (result.Depth >= 6) {
        // recent best move changes, older ones fade
        m_Changes = m_Changes * 0.6f + (changed ? 1.f : 0.f);

        float instability = std::min(m_Changes, 1.f);

        // swapping between equal moves in a flat position matters less
        if (std::abs(score) <= 20.f && std::abs(score - m_ScoreAverage) <= 10.f) instability *= 0.5f;

        const float spread = std::clamp((0.6f - result.RootEffort) / 0.4f, 0.f, 1.f);
        const float doubt = std::max({instability, drop, result.Traits.Sacrifice ? 0.5f : 0.f});

        m_Need = std::clamp(doubt * (0.7f + 0.6f * spread), 0.f, 1.f);

        // already decided either way
        if (std::abs(result.Score) > DecidedScore) m_Need *= 0.3f;
        // an obvious move never draws on the bank
        if (ease < 1.f || won) m_Need = 0.f;
    }

    // drawn looking
    m_Flat = result.Traits.LateGame && result.Depth >= EasyMinDepth && m_StableIterations >= 2 &&
        std::abs(result.Score) <= FlatScore && drop < 0.25f;

    m_Easy = won || ease <= FreeMaterialEase;

    m_ScoreAverage = m_HasPrevious ? 0.5f * m_ScoreAverage + 0.5f * score : score;

    m_Scale = std::clamp(scale, MinScale, MaxScale);
    m_NextIterationMs = static_cast<float>(iterationMs) * growth;
    m_Depth = result.Depth;

    m_HasPrevious = true;
    m_PreviousMove = result.BestMove;
    m_LastElapsedMs = result.ElapsedMs;
    m_LastIterationMs = iterationMs;
}

int SoftLimit::Limit(const TimeBudget& budget) const noexcept {
    if (!budget.Clock) return budget.Hard;

    if (m_Flat) return std::min(budget.Hard, std::max(1, budget.Soft * 3 / 4));
    if (m_Easy) return std::min(budget.Hard, budget.Soft);

    return budget.Hard;
}

float SoftLimit::target(const TimeBudget& budget) const noexcept {
    const float soft = static_cast<float>(budget.Soft);

    // drawn on the clock: half the time, no extensions
    if (budget.Clock && m_Flat) return soft * std::min(0.5f, m_Scale);

    return soft * m_Scale * TargetCalibration + static_cast<float>(budget.Extra) * m_Need;
}

bool SoftLimit::ShouldStop(const TimeBudget& budget) const noexcept {
    if (m_Depth < 6) return false;

    // don't start an iteration that would mostly run past the target
    return static_cast<float>(m_LastElapsedMs) + 0.5f * m_NextIterationMs >= target(budget);
}

bool SoftLimit::Expired(const TimeBudget& budget, int64_t elapsedMs) const noexcept {
    return m_Depth >= 6 && static_cast<float>(elapsedMs) >= target(budget);
}

void ClockTracker::Reset() noexcept {
    m_Samples.clear();
    m_LastMove = -1;
    m_LastThinkMs = -1;
    m_Lag = 0;
}

void ClockTracker::Observe(const Board& board, TimeControl& timeControl) {
    const bool isBlack = board.GetSideToMove() == PieceColor::Black;
    const int move = static_cast<int>(board.GetFullMoveNumber());

    const int ours = isBlack ? timeControl.Btime : timeControl.Wtime;
    const int increment = std::max(0, isBlack ? timeControl.Binc : timeControl.Winc);

    if (ours < 0) return;

    // another game without ucinewgame
    if (move <= m_LastMove) Reset();

    // only between consecutive moves, a time control adding time shows up as negative
    if (move == m_LastMove + 1 && m_LastThinkMs >= 0) {
        // clock lost beyond the time we spent thinking
        const int sample = m_LastClock + increment - ours - m_LastThinkMs;

        if (sample >= 0) {
            m_Samples.push_back(std::min(sample, 1000));
            if (m_Samples.size() > LagWindow) m_Samples.pop_front();

            // second worst of the latest ones: a single spike is ignored, lag that repeats is not
            std::deque<int> sorted = m_Samples;
            std::sort(sorted.begin(), sorted.end());

            m_Lag = sorted.size() > 1 ? sorted[sorted.size() - 2] : sorted.front() / 2;
        }
    }

    timeControl.Lag = m_Lag;

    m_LastMove = move;
    m_LastClock = ours;
    m_LastThinkMs = -1;
}

TimeBudget TimeManager::FromClock(const Board& board, const TimeControl& timeControl, const TimeSettings& settings) {
    // fixed move time
    if (timeControl.Movetime > 0) {
        const int think = std::max(1, timeControl.Movetime - settings.MoveOverhead);
        return {think, think};
    }

    const bool isBlack = board.GetSideToMove() == PieceColor::Black;

    const int remaining = isBlack ? timeControl.Btime : timeControl.Wtime;
    const int increment = std::max(0, isBlack ? timeControl.Binc : timeControl.Winc);
    const int opponent = isBlack ? timeControl.Wtime : timeControl.Btime;

    // no clock given
    if (remaining < 0) {
        const int fixed = std::max(settings.MinimumThinkingTime, 1000);
        return {fixed, fixed};
    }

    // reserve
    const int lag = std::max(settings.MoveOverhead, timeControl.Lag);

    // lag of the next moves is paid up front, at most half the clock
    const int reserve = std::max(std::clamp(remaining / 20, 10, 1000), std::min(remaining / 2, 40 * lag));
    const int usable = remaining - reserve;

    if (usable <= 0) {
        const int panic = std::clamp(remaining / 4, 1, 10);
        return {panic, panic};
    }

    const int movestogo = timeControl.Movestogo;

    // flag race: a small fixed share, the opponent and the position don't matter
    if (movestogo <= 0 && remaining < 5000 + 40 * lag) {
        const int soft = std::max(1, static_cast<int>(usable / 80 + increment * 0.7));
        const int hard = std::max(soft, std::min(usable, static_cast<int>(usable / 50 + increment * 0.7)));

        return {std::min(soft, hard), hard};
    }

    // split what's usable over the moves expected to be left
    // soft is what we aim for, hard is how far a difficult position can stretch
    double ideal;

    if (movestogo > 0) {
        ideal = static_cast<double>(usable) / (movestogo + std::min(movestogo, 5));
    } else {
        // expect fewer moves as the game goes on, never under 30
        const int movesPlayed = static_cast<int>(board.GetFullMoveNumber()) - 1;
        const double movesLeft = std::max(30.0, 20.0 + 30.0 * std::exp(-movesPlayed / 40.0));

        ideal = usable / (movesLeft + 5.0);
    }

    ideal = (ideal + increment * IncrementShare) * PhaseFactor(board);

    const double soft = ideal;
    const double hard = ideal * HardLimitFactor;
    double extra = 0.0;

    // well ahead on the clock: critical moves may also draw on the lead
    if (opponent >= 0) {
        const double spare = remaining - opponent - std::max(1000.0, opponent / 10.0);

        if (spare > 0.0) extra = spare * BankShare;
    }

    // one move never takes much of the clock
    const double cap = movestogo > 0 && movestogo <= 3 ? usable * 0.5 : usable / 10.0 + increment * 0.7;

    const int hardMs = std::max(1, static_cast<int>(std::min({hard + extra, cap, static_cast<double>(usable)})));

    const int minimum = std::min({settings.MinimumThinkingTime, usable / 40, hardMs});
    const int softMs = std::clamp(static_cast<int>(soft), std::max(1, minimum), hardMs);
    const int extraMs = std::clamp(static_cast<int>(extra), 0, hardMs - softMs);

    return {softMs, hardMs, extraMs, true};
}

TimeBudget TimeManager::FromThinkTime(const Board& board, int baseTimeMs, const TimeSettings& settings) {
    // play without a clock
    const int base = std::max(1, baseTimeMs);

    const double ceilingMs = std::min(base * HardLimitFactor, static_cast<double>(std::numeric_limits<int>::max()));
    const int ceiling = static_cast<int>(ceilingMs);

    const int floorMs = std::min(settings.MinimumThinkingTime, base / 4);

    return Finalize(base * PhaseFactor(board), ceiling, floorMs);
}
