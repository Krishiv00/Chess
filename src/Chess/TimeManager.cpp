#include "Chess/TimeManager.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "Chess/Eval.hpp"

using namespace Chess;

namespace {
    constexpr double HardLimitFactor = 3.0;
    constexpr float TargetCalibration = 1.2f;
    constexpr double IncrementShare = 0.9;

    [[nodiscard]]
    double PhaseFactor(const Board& board) noexcept {
        const double material = 1.0 - Eval::EndgameWeight(board);
        return 0.85 + 0.45 * 4.0 * material * (1.0 - material);
    }

    [[nodiscard]]
    TimeBudget Finalize(double idealMs, int ceiling, int floorMs) noexcept {
        const double cap = static_cast<double>(ceiling);

        const int soft = std::clamp(static_cast<int>(std::min(idealMs, cap)), std::max(1, floorMs), ceiling);
        const int hard = std::clamp(static_cast<int>(std::min(idealMs * HardLimitFactor, cap)), soft, ceiling);

        return {soft, hard};
    }
}

bool SoftLimit::ShouldStop(const IterationResult& result) noexcept {
    const int64_t iterationMs = result.ElapsedMs - m_LastElapsedMs;

    m_StableIterations = (m_HasPrevious && result.BestMove == m_PreviousMove) ? m_StableIterations + 1 : 0;

    static constexpr float StabilityScale[] = {1.5f, 1.3f, 1.15f, 1.f, 0.9f, 0.8f, 0.75f, 0.7f};
    float scale = StabilityScale[std::min(m_StableIterations, 7)];

    if (m_HasPrevious && result.Depth >= 5) {
        scale *= 1.f + std::clamp(static_cast<float>(m_PreviousScore - result.Score) / 100.f, 0.f, 1.f) * 0.5f;
    }

    scale *= std::clamp(1.6f - result.RootEffort, 0.7f, 1.3f);

    const float growth = m_LastIterationMs > 0
        ? std::clamp(static_cast<float>(iterationMs) / static_cast<float>(m_LastIterationMs), 1.3f, 3.f)
        : 2.f;

    const float nextIterationMs = static_cast<float>(iterationMs) * growth;

    m_HasPrevious = true;
    m_PreviousMove = result.BestMove;
    m_PreviousScore = result.Score;
    m_LastElapsedMs = result.ElapsedMs;
    m_LastIterationMs = iterationMs;

    if (result.Depth < 6) return false;

    const float target = static_cast<float>(m_SoftMs) * scale * TargetCalibration;

    return static_cast<float>(result.ElapsedMs) + 0.5f * nextIterationMs >= target;
}

TimeBudget TimeManager::FromClock(const Board& board, const TimeControl& timeControl, const TimeSettings& settings) {
    if (timeControl.Movetime > 0) {
        return {timeControl.Movetime, timeControl.Movetime};
    }

    const bool isBlack = board.GetSideToMove() == PieceColor::Black;

    const int rawRemaining = isBlack ? timeControl.Btime : timeControl.Wtime;
    const int increment = std::max(0, isBlack ? timeControl.Binc : timeControl.Winc);

    if (rawRemaining < 0) {
        const int fixed = std::max(settings.MinimumThinkingTime, 1000);
        return {fixed, fixed};
    }

    const int safetyReserve = std::clamp(rawRemaining / 20, 10, 1000);
    const int remaining = std::max(0, rawRemaining - settings.MoveOverhead - safetyReserve);

    if (remaining <= 0) {
        const int panic = std::clamp(rawRemaining / 2, 1, 50);
        return {panic, panic};
    }

    int movesToGo;

    if (timeControl.Movestogo > 0) {
        movesToGo = timeControl.Movestogo;
    } else {
        const int movesPlayed = board.GetFullMoveNumber() - 1;
        movesToGo = static_cast<int>(20.0 + 30.0 * std::exp(-movesPlayed / 40.0));
    }

    movesToGo = std::max(movesToGo, 1);
    const bool nearingControl = timeControl.Movestogo > 0 && movesToGo <= 3;

    double idealMs = static_cast<double>(remaining) / (movesToGo + std::min(movesToGo, 5)) + increment * IncrementShare;

    idealMs *= PhaseFactor(board);

    const int opponentRaw = isBlack ? timeControl.Wtime : timeControl.Btime;
    const int opponentIncrement = std::max(0, isBlack ? timeControl.Winc : timeControl.Binc);

    if (opponentRaw > 0) {
        const double ours = rawRemaining + 30.0 * increment;
        const double theirs = opponentRaw + 30.0 * opponentIncrement;

        idealMs *= std::clamp(1.0 + 0.2 * std::log2(ours / theirs), 0.8, 1.25);
    }

    const double maxMs = remaining * (nearingControl ? 0.5 : 0.33) + increment * 0.5;
    const int ceiling = std::max(1, static_cast<int>(std::min<double>(maxMs, remaining)));

    const int floorMs = std::min(settings.MinimumThinkingTime, remaining / 4);

    return Finalize(idealMs, ceiling, floorMs);
}

TimeBudget TimeManager::FromThinkTime(const Board& board, int baseTimeMs, const TimeSettings& settings) {
    const int base = std::max(1, baseTimeMs);

    const double ceilingMs = std::min(base * HardLimitFactor, static_cast<double>(std::numeric_limits<int>::max()));
    const int ceiling = static_cast<int>(ceilingMs);

    const int floorMs = std::min(settings.MinimumThinkingTime, base / 4);

    return Finalize(base * PhaseFactor(board), ceiling, floorMs);
}
