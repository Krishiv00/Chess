#include "Chess/TimeManager.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "Chess/Eval.hpp"

using namespace Chess;

// time shares and factors
static constexpr inline const double HardLimitFactor = 3.0;
static constexpr inline const float TargetCalibration = 1.2f;
// cp, the game is as good as over
static constexpr inline const int DecidedScore = 700;
static constexpr inline const float WonScale = 0.5f;
static constexpr inline const float FreeMaterialEase = 0.25f;
static constexpr inline const int EasyMinDepth = 8;
// bounds on how far one position can shrink or stretch its time
static constexpr inline const float MinScale = 0.3f;
static constexpr inline const float MaxScale = 2.5f;
// clock budgets and factors follow stockfish
// moves the remaining clock is spread over
static constexpr inline const double MoveHorizon = 50.51;
// stockfish score units per centipawn, roughly
static constexpr inline const double ScoreUnit = 3.5;
// share of stockfish's base budget to aim for, lower keeps more clock in reserve
static constexpr inline const double SoftShare = 0.5;
// share the hard limit is a multiple of, apart so the longest think doesn't grow with the target
static constexpr inline const double StretchShare = 0.35;
// low on the clock one move gets at most this share of it, plus most of the increment
static constexpr inline const double LowClockShare = 0.05;
static constexpr inline const double LowClockIncrement = 0.75;
// ms, the cap is full below this and gone at twice this
static constexpr inline const int LowClockMs = 60000;
// lag samples kept
static constexpr inline const std::size_t LagWindow = 5;

// least share of its normal time a ponder hit still searches
static constexpr inline const float ClockHitShare = 0.25f;
static constexpr inline const float ThinkTimeHitShare = 0.75f;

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

void SoftLimit::observeClock(const IterationResult& result) noexcept {
    const int previous = m_LastMoveScore.value_or(result.Score);

    if (!m_HasPrevious) std::fill(std::begin(m_Scores), std::end(m_Scores), previous);
    if (!m_HasPrevious || !(result.BestMove == m_PreviousMove)) m_ChangeDepth = result.Depth;

    // score going down, since our last move or over the last iterations
    const double falling = std::clamp(
        (11.48 + 2.30 * ScoreUnit * (previous - result.Score) + 1.1 * ScoreUnit * (m_Scores[m_ScoreSlot] - result.Score)) / 100.0,
        0.576, 1.728
    );

    // the longer the best move has held, the less there is to find
    const double stable = result.Depth - m_ChangeDepth;
    m_TimeReduction = static_cast<float>(std::clamp(0.639 + (stable - 4.96) * (1.712 - 0.639) / (18.79 - 4.96), 0.629, 1.544));
    const double reduction = (1.468 + m_LastTimeReduction) / (2.284 * m_TimeReduction);

    // recent changes of mind, older ones fade
    m_RootChanges = m_RootChanges / 2.f + static_cast<float>(result.BestMoveChanges);
    const double instability = 1.077 + 2.229 * m_RootChanges;

    // nearly all nodes under one move, the rest were easy to refute
    const double effort = std::clamp(0.969 + (result.RootEffort - 0.758) * (0.714 - 0.969) / (1.0451 - 0.758), 0.693, 0.838);

    m_ClockScale = static_cast<float>(falling * reduction * instability * effort);

    m_Scores[m_ScoreSlot] = result.Score;
    m_ScoreSlot = (m_ScoreSlot + 1) % static_cast<int>(std::size(m_Scores));
}

void SoftLimit::Observe(const IterationResult& result) noexcept {
    observeClock(result);

    // without a clock: the budget is set before the search, this bends it as the picture changes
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

    m_ScoreAverage = m_HasPrevious ? 0.5f * m_ScoreAverage + 0.5f * score : score;

    m_Scale = std::clamp(scale, MinScale, MaxScale);
    m_NextIterationMs = static_cast<float>(iterationMs) * growth;
    m_Depth = result.Depth;

    m_HasPrevious = true;
    m_PreviousMove = result.BestMove;
    m_LastElapsedMs = result.ElapsedMs;
    m_LastIterationMs = iterationMs;
}

float SoftLimit::target(const TimeBudget& budget) const noexcept {
    const float soft = static_cast<float>(budget.Soft);

    if (budget.Clock) return std::min(soft * m_ClockScale, static_cast<float>(budget.Hard));

    return soft * m_Scale * TargetCalibration;
}

bool SoftLimit::ShouldStop(const TimeBudget& budget, int64_t floor) const noexcept {
    const float goal = std::max(target(budget), static_cast<float>(floor));

    if (budget.Clock) return m_Depth > 0 && static_cast<float>(m_LastElapsedMs) >= goal;

    if (m_Depth < 6) return false;

    // don't start an iteration that would mostly run past the target
    return static_cast<float>(m_LastElapsedMs) + 0.5f * m_NextIterationMs >= goal;
}

int64_t SoftLimit::Allowance(const TimeBudget& budget) const noexcept {
    // a plain move time has nothing to judge
    if (budget.Hard <= budget.Soft) return budget.Hard;
    // too shallow to judge the move yet
    if (m_Depth < 6) return budget.Soft;

    return std::min(static_cast<int64_t>(target(budget)), static_cast<int64_t>(budget.Hard));
}

MoveTimer::MoveTimer(TimeBudget budget, std::chrono::steady_clock::time_point start, bool pondering) noexcept
    : m_Budget(budget), m_Anchor(start), m_Pondering(pondering) {}

int64_t MoveTimer::Elapsed() const noexcept {
    return m_Credit + std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - m_Anchor).count();
}

void MoveTimer::Hit(const TimeBudget& budget, std::chrono::steady_clock::time_point when) noexcept {
    // the work done while pondering
    m_Credit = std::max<int64_t>(0, std::chrono::duration_cast<std::chrono::milliseconds>(when - m_Anchor).count());

    m_Budget = budget;
    m_Anchor = when;
    m_Pondering = false;
    m_Hit = true;
}

int64_t MoveTimer::floor() const noexcept {
    if (!m_Hit) return 0;

    const float share = m_Budget.Clock ? ClockHitShare : ThinkTimeHitShare;

    return m_Credit + static_cast<int64_t>(share * static_cast<float>(m_Limit.Allowance(m_Budget)));
}

bool MoveTimer::ShouldStop() const noexcept {
    return !m_Pondering && m_Limit.ShouldStop(m_Budget, floor());
}

bool MoveTimer::PonderLimitReached(int factor) const noexcept {
    // the factor is a multiple of a think time, a game on the clock has none
    return m_Pondering && !m_Budget.Clock && factor > 0 && Elapsed() >= static_cast<int64_t>(m_Budget.Soft) * factor;
}

void ClockTracker::Reset() noexcept {
    m_Samples.clear();
    m_LastMove = -1;
    m_LastThinkMs = -1;
    m_Lag = 0;
    m_StartClock = -1;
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

    if (m_StartClock < 0) m_StartClock = ours;

    timeControl.Lag = m_Lag;
    timeControl.StartClock = m_StartClock;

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

    // no clock given
    if (remaining < 0) {
        const int fixed = std::max(settings.MinimumThinkingTime, 1000);
        return {fixed, fixed};
    }

    const int overhead = std::max(settings.MoveOverhead, timeControl.Lag);
    const int movestogo = timeControl.Movestogo;
    const int ply = 2 * (static_cast<int>(board.GetFullMoveNumber()) - 1) + (isBlack ? 1 : 0);

    // under a second the horizon shrinks with the clock
    double horizon = movestogo > 0 ? std::min(movestogo, 50) : MoveHorizon;
    if (remaining < 1000) horizon = std::min(horizon, remaining * MoveHorizon / 1000.0);

    // what we expect to have over the whole horizon, increments in, overhead out
    const auto timeLeft = [&](int clock) {
        const double paid = std::min(overhead * (2.0 + horizon), clock / 2.0);
        return std::max(1.0, clock + increment * std::max(0.0, horizon - 1.0) - paid);
        };

    const double left = timeLeft(remaining);

    double optScale;
    double maxScale;

    if (movestogo <= 0) {
        // longer games can afford a bigger share, fixed for the whole game
        const int start = timeControl.StartClock > 0 ? timeControl.StartClock : remaining;
        const double adjust = std::max(0.2, 0.3128 * std::log10(timeLeft(start)) - 0.4354);

        const double seconds = std::log10(std::max(1, remaining) / 1000.0);
        const double optConstant = std::min(0.0032116 + 0.000321123 * seconds, 0.00508017);
        const double maxConstant = std::max(3.3977 + 3.03950 * seconds, 2.94761);

        optScale = std::min(0.0121431 + std::pow(ply + 2.94693, 0.461073) * optConstant, 0.213035 * remaining / left) * adjust;
        maxScale = std::min(6.67704, maxConstant + ply / 11.9847);
    } else {
        optScale = std::min((0.88 + ply / 116.4) / std::max(1.0, horizon), 0.88 * remaining / left);
        maxScale = 1.3 + 0.11 * horizon;
    }

    // soft is what we aim for, hard is how far a difficult position can stretch
    double soft = optScale * left * SoftShare;
    double hard = std::min(0.825 * remaining - overhead, maxScale * optScale * left * StretchShare) - 10.0;

    // sudden death and running low: no long thinks, fades in from twice the threshold
    if (movestogo <= 0) {
        const double cap = remaining * LowClockShare + increment * LowClockIncrement;
        const double blend = std::clamp(static_cast<double>(remaining - LowClockMs) / LowClockMs, 0.0, 1.0);

        if (hard > cap) hard = cap + (hard - cap) * blend;
    }

    // ponder hits give time back, so spend a bit more
    if (timeControl.Ponder) soft += soft / 4.0;

    // never so little that the search can't see anything
    const int minimum = std::max(1, std::min(settings.MinimumThinkingTime, remaining / 100));
    const int hardMs = std::max(minimum, static_cast<int>(hard));
    const int softMs = std::clamp(static_cast<int>(soft), minimum, hardMs);

    return {softMs, hardMs, true};
}

TimeBudget TimeManager::FromThinkTime(const Board& board, int baseTimeMs, const TimeSettings& settings) {
    // play without a clock
    const int base = std::max(1, baseTimeMs);

    const double ceilingMs = std::min(base * HardLimitFactor, static_cast<double>(std::numeric_limits<int>::max()));
    const int ceiling = static_cast<int>(ceilingMs);

    const int floorMs = std::min(settings.MinimumThinkingTime, base / 4);

    return Finalize(base * PhaseFactor(board), ceiling, floorMs);
}
