#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <limits>
#include <mutex>
#include <span>
#include <thread>
#include <utility>
#include <vector>

#include "Chess/Search.hpp"
#include "Chess/Book.hpp"
#include "Chess/Eval.hpp"
#include "Chess/MoveGen.hpp"
#include "Chess/Tables.hpp"

using namespace Chess;
using namespace Chess::Tables::Search;

#pragma region Transposition Table

// lock free hash table keyed by zobrist hash
// an entry is packed into 64 bits: score, eval, move, depth, bound, pv, age
class TranspositionTable {
public:
    enum class Flag : uint8_t {
        Exact,
        LowerBound,
        UpperBound
    };

    struct Entry {
        int32_t Score{0};
        int32_t Eval{NoEval};
        int8_t Depth{-1};
        Flag NodeFlag{Flag::Exact};
        bool Pv{false};
        uint8_t Age{0};
        Move BestMove;
    };

private:
    // xor with data, torn writes won't match
    struct alignas(16) Slot {
        std::atomic<uint64_t> Check{0};
        std::atomic<uint64_t> Data{0};
    };

    // slots per bucket, all probed
    static constexpr inline const std::size_t Ways = 4;

    // one cache line, so a probe costs one memory access and the prefetch covers all of it
    struct alignas(64) Bucket {
        Slot Slots[Ways];
    };

    static_assert(sizeof(Bucket) == 64);

    std::unique_ptr<Bucket[]> m_Buckets;
    std::size_t m_Count{0}; // buckets
    uint8_t m_Age{0};

    // 6 bits per square + 3 for promotion, no move = from == to
    [[nodiscard]]
    static constexpr uint64_t PackMove(Move move) noexcept {
        if (!move) return 0ull;

        const uint64_t promotion = IsPromotion(move.Flag) ? (static_cast<uint64_t>(move.Flag) >> 4) & 7u : 0ull;
        return (move.StartingSquare & 63u) | (static_cast<uint64_t>(move.TargetSquare & 63u) << 6) | (promotion << 12);
    }

    [[nodiscard]]
    static constexpr Move UnpackMove(uint64_t bits) noexcept {
        const uint8_t from = static_cast<uint8_t>(bits & 63u);
        const uint8_t to = static_cast<uint8_t>((bits >> 6) & 63u);

        if (from == to) return Move();

        return Move(from, to, static_cast<MoveFlag>(((bits >> 12) & 7u) << 4));
    }

    // mate scores don't fit 16 bits, remapped to just under 32000
    static constexpr inline const int MateBase = 32000;
    static constexpr inline const int ScoreLimit = 31400;

    [[nodiscard]]
    static constexpr uint64_t PackScore(int score) noexcept {
        int v;
        if (score > MateThreshold) v = MateBase - (Inf - score);
        else if (score < -MateThreshold) v = -(MateBase - (Inf + score));
        else v = std::clamp(score, -ScoreLimit, ScoreLimit);

        return static_cast<uint16_t>(static_cast<int16_t>(v));
    }

    [[nodiscard]]
    static constexpr int UnpackScore(uint64_t bits) noexcept {
        const int v = static_cast<int16_t>(static_cast<uint16_t>(bits));

        if (v > ScoreLimit) return Inf - (MateBase - v);
        if (v < -ScoreLimit) return -Inf + (MateBase + v);
        return v;
    }

    [[nodiscard]]
    static constexpr uint64_t PackEval(int eval) noexcept {
        return static_cast<uint16_t>(eval == NoEval ? int16_t(-32768) : static_cast<int16_t>(std::clamp(eval, -30000, 30000)));
    }

    [[nodiscard]]
    static constexpr int UnpackEval(uint64_t bits) noexcept {
        const int16_t v = static_cast<int16_t>(static_cast<uint16_t>(bits));
        return v == -32768 ? NoEval : v;
    }

    [[nodiscard]]
    static constexpr uint64_t Pack(const Entry& e) noexcept {
        return PackScore(e.Score) |
            (PackEval(e.Eval) << 16) |
            (PackMove(e.BestMove) << 32) |
            (static_cast<uint64_t>(static_cast<uint8_t>(e.Depth)) << 48) |
            (static_cast<uint64_t>(static_cast<uint8_t>(e.NodeFlag) & 3u) << 56) |
            (static_cast<uint64_t>(e.Pv ? 1u : 0u) << 58) |
            (static_cast<uint64_t>(e.Age & 31u) << 59);
    }

    [[nodiscard]]
    static constexpr Entry Unpack(uint64_t d) noexcept {
        Entry e;
        e.Score = UnpackScore(d);
        e.Eval = UnpackEval(d >> 16);
        e.BestMove = UnpackMove((d >> 32) & 0x7FFFull);
        e.Depth = static_cast<int8_t>((d >> 48) & 0xFF);
        e.NodeFlag = static_cast<Flag>((d >> 56) & 3u);
        e.Pv = ((d >> 58) & 1u) != 0u;
        e.Age = static_cast<uint8_t>((d >> 59) & 31u);
        return e;
    }

    [[nodiscard]]
    inline Bucket& bucketOf(uint64_t key) const noexcept {
        return m_Buckets[FastRange(key, m_Count)];
    }

public:
    void Clear() {
        for (std::size_t i = 0; i < m_Count; ++i) {
            for (Slot& slot : m_Buckets[i].Slots) {
                slot.Check.store(0, std::memory_order_relaxed);
                slot.Data.store(0, std::memory_order_relaxed);
            }
        }
    }

    void NewSearch() noexcept {
        // old entries become replaceable
        m_Age = static_cast<uint8_t>((m_Age + 1) & 31u);
    }

    inline void Prefetch(uint64_t key) const noexcept {
        if (!m_Count) return;
        PrefetchAddress(&bucketOf(key));
    }

    bool Peek(uint64_t key, Entry& out) const noexcept {
        if (!m_Count) return false;

        for (const Slot& slot : bucketOf(key).Slots) {
            const uint64_t data = slot.Data.load(std::memory_order_relaxed);
            const uint64_t check = slot.Check.load(std::memory_order_relaxed);

            if ((check ^ data) != key) continue;

            out = Unpack(data);
            return true;
        }

        return false;
    }

    void Store(uint64_t key, int depth, int score, Flag flag, Move bestMove, int eval, bool pv) {
        if (!m_Count) return;

        Slot* target = nullptr;
        Entry targetEntry;
        bool samePosition = false;
        int worst = 1 << 30;

        for (Slot& slot : bucketOf(key).Slots) {
            const uint64_t data = slot.Data.load(std::memory_order_relaxed);
            const uint64_t check = slot.Check.load(std::memory_order_relaxed);
            const Entry e = Unpack(data);

            if ((check ^ data) == key) {
                // same position: keep the deeper entry unless the new one is exact or close in depth
                if (flag != Flag::Exact && depth < e.Depth - 3 && e.Age == m_Age) return;

                target = &slot;
                targetEntry = e;
                samePosition = true;
                break;
            }

            // else replace the shallowest / oldest, empty slots first
            const int age = (m_Age - e.Age) & 31;
            const int value = data == 0 ? -1000 : e.Depth - 4 * age;

            if (value < worst) {
                worst = value;
                target = &slot;
            }
        }

        Entry e;
        e.Score = score;
        e.Depth = static_cast<int8_t>(depth);
        e.NodeFlag = flag;
        e.Age = m_Age;
        e.Eval = eval;
        e.Pv = pv;
        // don't lose a known eval or move
        if (eval == NoEval && samePosition) e.Eval = targetEntry.Eval;
        e.BestMove = (!bestMove && samePosition) ? targetEntry.BestMove : bestMove;

        const uint64_t data = Pack(e);
        target->Data.store(data, std::memory_order_relaxed);
        target->Check.store(key ^ data, std::memory_order_relaxed);
    }

    void SetSize(unsigned int sizeMb) {
        m_Count = std::max<std::size_t>(1, (static_cast<std::size_t>(sizeMb) * 1024 * 1024) / sizeof(Bucket));
        m_Buckets.reset(new Bucket[m_Count]);
    }
};

#pragma region Search State

static constexpr inline const int ContKeys = 12 * Ranks * Files;
static constexpr inline const int CorrSize = 16384;
static constexpr inline const int CorrGrain = 256;
static constexpr inline const int CorrMax = 100 * CorrGrain;

struct ScoredMove {
    Chess::Move Move;
    int Score;
};

// lmr reductions by depth and move number, filled by Engine::Init
static int Reduction[MaxPly][MaxMoves];

// what a thread learns while searching, mostly for move ordering
struct ThreadData {
    // per ply, touched every node
    uint64_t PositionHistory[MaxPly]{};
    // older evals, to tell if we're improving
    int StaticEval[MaxPly];
    int ContKey[MaxPly];
    // plies since last null move or root, repetitions can't cross one
    int PliesFromNull[MaxPly];
    Move KillerMoves[MaxPly][2]; // quiets that cut off at this ply
    Move ExcludedMove[MaxPly];
    // no null move right after a null move
    bool SkipNull[MaxPly];

    // how well a quiet followed an earlier move
    std::unique_ptr<int16_t[]> ContHist = std::make_unique<int16_t[]>(static_cast<std::size_t>(ContKeys) * ContKeys);
    Eval::PawnTable PawnTT;

    // how often a from-to quiet was good
    int32_t HistoryTable[2 * Ranks * Files * Ranks * Files]{};
    // how far off the static eval was in similar positions
    int16_t PawnCorr[2][CorrSize]{};
    int16_t NonPawnCorr[2][2][CorrSize]{};
    int16_t MinorCorr[2][CorrSize]{};
    int16_t ContCorr[ContKeys][ContKeys]{};

    ThreadData() {
        resetStacks();
    }

    void resetStacks() {
        for (int i = 0; i < MaxPly; ++i) {
            StaticEval[i] = NoEval;
            ContKey[i] = -1;
            SkipNull[i] = false;
        }
    }

    void Forget() {
        std::memset(HistoryTable, 0, sizeof(HistoryTable));
        std::memset(ContHist.get(), 0, sizeof(int16_t) * static_cast<std::size_t>(ContKeys) * ContKeys);
        std::memset(PawnCorr, 0, sizeof(PawnCorr));
        std::memset(NonPawnCorr, 0, sizeof(NonPawnCorr));
        std::memset(MinorCorr, 0, sizeof(MinorCorr));
        std::memset(ContCorr, 0, sizeof(ContCorr));
    }

    // move of the game the history last faded at
    int FadedAt{-1};

    void BeginSearch(const Board& root) {
        // from the board, a position set up from a FEN has no move history
        const int gamePly = root.GetFullMoveNumber() * 2 + (root.GetSideToMove() == PieceColor::Black);
        const uint64_t rootHash = root.GetHash();

        // history fades once per move of the game: a missed ponder and the search
        // after it are the same move, fading twice would cost ordering
        if (gamePly != FadedAt) {
            FadedAt = gamePly;

            for (int32_t& h : HistoryTable) h /= 2;

            int16_t* ch = ContHist.get();
            const std::size_t n = static_cast<std::size_t>(ContKeys) * ContKeys;
            for (std::size_t i = 0; i < n; ++i) ch[i] = static_cast<int16_t>(ch[i] / 2);
        }

        for (auto& killers : KillerMoves) killers[0] = killers[1] = Move();
        for (Move& move : ExcludedMove) move = Move();

        std::memset(PositionHistory, 0, sizeof(PositionHistory));

        resetStacks();

        PositionHistory[0] = rootHash;
    }
};

// what all threads of one search share: table, deadline, stop flag
struct SearchState {
    SearchState(
        TranspositionTable& tt, std::span<const uint64_t> gameHistory,
        PieceColor engineColor, bool catchAll
    ) : TT(tt), GameHistory(gameHistory), EngineColor(engineColor), CatchAll(catchAll) {
        for (std::size_t i = 0; i < gameHistory.size(); ++i) {
            for (std::size_t j = i + 1; j < gameHistory.size(); ++j) {
                if (gameHistory[i] == gameHistory[j]) HistoryRepeats = true;
            }
        }
    }

    TranspositionTable& TT;
    // hashes of the game so far, for repetitions
    std::span<const uint64_t> GameHistory;
    // some position was already seen twice, tt scores may miss a draw
    bool HistoryRepeats{false};
    // max means none. atomic: a ponder hit sets it from another thread
    std::atomic<std::chrono::steady_clock::time_point> Deadline{std::chrono::steady_clock::time_point::max()};
    PieceColor EngineColor;
    bool CatchAll;
    std::atomic<bool> Cancelled{false};
    // most nodes all threads together may visit, 0 = no limit
    uint64_t NodeLimit{0};
    std::atomic<uint64_t> LimitedNodes{0};

    // set up before the threads start
    std::stop_token Stop;
    MoveTimer* Timer{nullptr};
    PonderControl* Ponder{nullptr};
    int PonderFactor{0};

    // the ponder has used up its limit, everyone sleeps until the hit
    std::atomic<bool> PonderPaused{false};
    std::chrono::steady_clock::duration PausedFor{};

    void WaitForHit() {
        Ponder->waitForHit(Stop);
        if (Stop.stop_requested()) Cancel();
    }

    [[nodiscard]]
    inline bool IsCancelled() const noexcept {
        return Cancelled.load(std::memory_order_relaxed);
    }

    void Cancel() noexcept {
        Cancelled.store(true, std::memory_order_relaxed);
    }

    // only the main search thread calls this
    void CheckDeadline() {
        if (Ponder && Timer->Pondering()) pollPonder();

        const auto deadline = Deadline.load(std::memory_order_relaxed);

        if (deadline != std::chrono::steady_clock::time_point::max() && std::chrono::steady_clock::now() >= deadline) Cancel();
    }

private:
    void pollPonder() {
        if (!Ponder->m_Hit.load(std::memory_order_acquire)) {
            if (!Timer->PonderLimitReached(PonderFactor)) return;

            // sleep in place, the hit carries on exactly where this stopped
            const auto from = std::chrono::steady_clock::now();

            PonderPaused = true;
            WaitForHit();
            PonderPaused = false;

            const auto paused = std::chrono::steady_clock::now() - from;
            PausedFor += paused;
            Timer->Exclude(paused);

            if (!Ponder->m_Hit.load(std::memory_order_acquire)) return;
        }

        // a depth limited ponder ends by itself
        if (!Ponder->m_Budget) return;

        const TimeBudget& budget = *Ponder->m_Budget;

        Timer->Hit(budget, Ponder->m_HitTime);
        Deadline = Ponder->m_HitTime + std::chrono::milliseconds(std::max(budget.Soft, budget.Hard));
    }
};

[[nodiscard]]
static constexpr inline int HistoryIndex(PieceColor color, int from, int to) noexcept {
    return (static_cast<int>(color) * (Ranks * Files) + from) * (Ranks * Files) + to;
}

[[nodiscard]]
static inline int ContinuationKey(Piece piece, int to) noexcept {
    return PieceIndex(piece.Type, piece.Color) * (Ranks * Files) + to;
}

[[nodiscard]]
static inline int DepthReduction(int depth, int moveNumber) noexcept {
    return Reduction[std::min(depth, MaxPly - 1)][std::min(moveNumber, MaxMoves - 1)];
}

static inline void PickBestMove(ScoredMove* moves, unsigned int count, unsigned int start) noexcept {
    // score in the high half, position counted down in the low half so the earliest of equals wins
    const auto key = [&](unsigned int j) {
        return (static_cast<int64_t>(moves[j].Score) << 32) | (MaxLegalMoves - j);
        };

    int64_t bestKey = key(start);
    for (unsigned int j = start + 1u; j < count; ++j) {
        bestKey = std::max(bestKey, key(j));
#if defined(__GNUC__)
        // keeps the loop scalar, vectorising it costs more than it saves on lists this short
        __asm__("" : "+r"(bestKey));
#endif
    }

    const unsigned int best = MaxLegalMoves - static_cast<uint32_t>(bestKey);

    if (best != start) std::swap(moves[start], moves[best]);
}

// cuckoo tables of reversible moves
// the xor of two positions one move apart is that move's key,
// so a repetition one move away is found without generating moves
static uint64_t CuckooKey[8192];
static uint16_t CuckooMove[8192];

static inline int CuckooH1(uint64_t h) noexcept {
    return static_cast<int>(h & 0x1fff);
}
static inline int CuckooH2(uint64_t h) noexcept {
    return static_cast<int>((h >> 16) & 0x1fff);
}

static void InitCuckoo() {
    std::memset(CuckooKey, 0, sizeof(CuckooKey));
    std::memset(CuckooMove, 0, sizeof(CuckooMove));

    const PieceType types[] = {PieceType::Bishop, PieceType::Knight, PieceType::Rook, PieceType::Queen, PieceType::King};

    for (const PieceColor color : {PieceColor::White, PieceColor::Black}) {
        for (const PieceType type : types) {
            const int idx = PieceIndex(type, color);

            for (int s1 = 0; s1 < 64; ++s1) {
                for (int s2 = s1 + 1; s2 < 64; ++s2) {
                    const int df = std::abs(ToFile(s1) - ToFile(s2));
                    const int dr = std::abs(ToRank(s1) - ToRank(s2));

                    bool reach = false;
                    switch (type) {
                    case PieceType::Knight: reach = (df == 1 && dr == 2) || (df == 2 && dr == 1); break;
                    case PieceType::King: reach = df <= 1 && dr <= 1; break;
                    case PieceType::Bishop: reach = df == dr; break;
                    case PieceType::Rook: reach = df == 0 || dr == 0; break;
                    case PieceType::Queen: reach = df == 0 || dr == 0 || df == dr; break;
                    default: break;
                    }

                    if (!reach) continue;

                    // the hash change this move makes
                    uint64_t key = Board::ZobristPieceKey(idx, s1) ^ Board::ZobristPieceKey(idx, s2) ^ Board::ZobristSideKey();
                    uint16_t mv = static_cast<uint16_t>(s1 | (s2 << 6));

                    int i = CuckooH1(key);

                    // cuckoo insert: kick the occupant to its other slot until one is empty
                    while (true) {
                        std::swap(CuckooKey[i], key);
                        std::swap(CuckooMove[i], mv);

                        if (mv == 0) break;

                        i = (i == CuckooH1(key)) ? CuckooH2(key) : CuckooH1(key);
                    }
                }
            }
        }
    }
}

void Engine::Init() {
    InitCuckoo();

    // late move reductions
    for (int p = 1; p < MaxPly; ++p) {
        for (int m = 1; m < MaxMoves; ++m) {
            Reduction[p][m] = std::max(0, int(LmrBase + std::log(p) * std::log(m) / LmrDivisor));
        }
    }
}

#pragma region Worker

// mate scores are stored counted from the node, this counts them from the root again
[[nodiscard]]
static constexpr inline int ScoreFromTT(int score, int ply) noexcept {
    if (score > MateThreshold) return score - ply;
    if (score < -MateThreshold) return score + ply;
    return score;
}

// one thread searching the tree
class Worker {
private:
    SearchState& m_State;
    ThreadData& m_Data;
    const bool m_IsMain;

    // nodes this thread visited
    std::atomic<uint64_t> m_Nodes{0};
    std::atomic<int> m_SelDepth{0};

    // root side's trouble 0..1, loosens pruning
    float m_Desperation{0.f};

    // share of last iteration's nodes spent on the best root move
    float m_RootEffort{0.f};
    Move m_Reply;
    Move m_PlyOneBest;
    int m_BestMoveChanges{0};

    // false = the node limit is used up, this node may not be searched
    [[nodiscard]]
    inline bool countNode(int ply) noexcept {
        // a counter shared by all threads, only touched when there is a limit
        if (m_State.NodeLimit && m_State.LimitedNodes.fetch_add(1, std::memory_order_relaxed) >= m_State.NodeLimit) {
            m_State.Cancel();
            return false;
        }

        const uint64_t nodes = m_Nodes.load(std::memory_order_relaxed) + 1;
        m_Nodes.store(nodes, std::memory_order_relaxed);

        if (ply > m_SelDepth.load(std::memory_order_relaxed)) m_SelDepth.store(ply, std::memory_order_relaxed);
        // only the main thread watches the clock, helpers just rest with it
        if ((nodes & 2047u) != 0u) return true;

        if (m_IsMain) m_State.CheckDeadline();
        else if (m_State.PonderPaused.load(std::memory_order_relaxed)) m_State.WaitForHit();

        return true;
    }

#pragma region History

    inline void updateHistory(PieceColor color, int from, int to, int bonus) noexcept {
        int32_t& h = m_Data.HistoryTable[HistoryIndex(color, from, to)];
        // gravity: the closer to max, the less a bonus adds
        h += bonus - h * std::abs(bonus) / MaxHistory;
    }

    inline void updateContHistory(int prevKey, int key, int bonus) noexcept {
        if (prevKey < 0) return;

        int16_t& h = m_Data.ContHist[static_cast<std::size_t>(prevKey) * ContKeys + key];
        h = static_cast<int16_t>(h + bonus - h * std::abs(bonus) / MaxHistory);
    }

    [[nodiscard]]
    static inline unsigned int materialKey(uint64_t a, uint64_t b, uint64_t c) noexcept {
        const uint64_t mix = a * 0x9E3779B97F4A7C15ull ^ b * 0xC2B2AE3D27D4EB4Full ^ c * 0x165667B19E3779F9ull;

        return static_cast<unsigned int>((mix ^ (mix >> 29)) >> 32) & (CorrSize - 1);
    }

    inline unsigned int correctionEntries(const Board& b, int ply, int16_t** out) const noexcept {
        const int side = static_cast<int>(b.GetSideToMove());
        // correction history
        // static eval tends to be wrong the same way in similar positions,
        // so remember the error under a few different features and add it back
        unsigned int count = 0u;

        // pawn structure
        out[count++] = &m_Data.PawnCorr[side][b.GetPawnAndKingHash() & (CorrSize - 1)];

        // each side's pieces
        for (int c = 0; c < 2; ++c) {
            const int off = c * Idx::Black;
            const unsigned int key = materialKey(
                b.GetPieceMask(off + Idx::Bishop) | b.GetPieceMask(off + Idx::Knight),
                b.GetPieceMask(off + Idx::Rook) | (b.GetPieceMask(off + Idx::King) << 1),
                b.GetPieceMask(off + Idx::Queen) ^ b.GetPieceMask(off + Idx::Knight)
            );

            out[count++] = &m_Data.NonPawnCorr[side][c][key];
        }

        // minor pieces
        out[count++] = &m_Data.MinorCorr[side][materialKey(
            b.GetPieceMask(Idx::Bishop) | b.GetPieceMask(Idx::Knight), b.GetPieceMask(Idx::Black + Idx::Bishop) | b.GetPieceMask(Idx::Black + Idx::Knight),
            b.GetPieceMask(Idx::King) | b.GetPieceMask(Idx::Black + Idx::King)
        )];

        // last two moves
        const int last = m_Data.ContKey[ply];
        const int before = ply >= 1 ? m_Data.ContKey[ply - 1] : -1;

        if (last >= 0 && before >= 0) out[count++] = &m_Data.ContCorr[last][before];

        return count;
    }

    [[nodiscard]]
    inline int correction(const Board& b, int ply) const noexcept {
        int16_t* entries[5];
        const unsigned int count = correctionEntries(b, ply, entries);
        // pawn entry counts double
        int sum = *entries[0] * 2;

        for (unsigned int i = 1u; i < count; ++i) sum += *entries[i];

        return sum / CorrectionDivisor;
    }

    [[nodiscard]]
    inline int contHistoryScore(int prevKey, int key) const noexcept {
        if (prevKey < 0) return 0;
        return m_Data.ContHist[static_cast<std::size_t>(prevKey) * ContKeys + key];
    }

#pragma region Rules

    // the side to move is checkmated
    [[nodiscard]]
        int matedScore(const Board& b, int ply) const noexcept {
        // catch all: mating while they still have pieces scores badly for the engine
        if (m_State.CatchAll && b.GetSideToMove() != m_State.EngineColor) {
            if (const int piecesLeft = NumBitsOn(b.GetOccupancyMap(b.GetSideToMove())) - 1) {
                return CatchAllBase + (piecesLeft * CatchAllPerPiece);
            }
        }

        return ply - Inf;
    }

    [[nodiscard]]
    bool isRepetition(const Board& b, int ply) const noexcept {
        const int reach = std::min(static_cast<int>(b.GetHalfMoveClock()), m_Data.PliesFromNull[ply]);
        const int lowest = std::max(0, ply - reach);

        // once on the search path is enough, prunes repetitive lines early
        for (int i = ply - 2; i >= lowest; i -= 2) {
            if (m_Data.PositionHistory[i] == b.GetHash()) return true;
        }

        // in the game itself it takes threefold
        return b.IsThreefoldRepetition(m_State.GameHistory);
    }

    [[nodiscard]]
    bool upcomingRepetition(const Board& b, int ply) const noexcept {
        const int end = std::min({static_cast<int>(b.GetHalfMoveClock()), m_Data.PliesFromNull[ply], ply});

        if (end < 3) return false;

        const uint64_t occupied = b.GetOccupancyMap();
        const uint64_t key = b.GetHash();

        // odd plies back, one reversible move could return there
        for (int i = 3; i <= end; i += 2) {
            const uint64_t moveKey = key ^ m_Data.PositionHistory[ply - i];

            int j = CuckooH1(moveKey);
            if (CuckooKey[j] != moveKey) {
                j = CuckooH2(moveKey);
                if (CuckooKey[j] != moveKey) continue;
            }

            const int s1 = CuckooMove[j] & 63;
            const int s2 = CuckooMove[j] >> 6;

            // path must be clear
            if (MoveGen::LUTs::RayBetween[s1][s2] & occupied) continue;

            // mover must belong to the side to move
            const int from = (occupied >> s1 & 1) ? s1 : s2;
            if (b.GetPieceAt(from).Color != b.GetSideToMove()) continue;

            return true;
        }

        return false;
    }

#pragma region Move Ranking

    [[nodiscard]]
        bool see(const Board& b, Move move, int threshold) const;

    [[nodiscard]]
    int scoreMove(const Board& b, Move move) const noexcept;

#pragma region Search

    [[nodiscard]]
        int quiescence(const Board& b, int alpha, int beta, int ply);

    [[nodiscard]]
    int negamax(const Board& b, int depth, int alpha, int beta, int ply = 1, int ext = 0, bool cutNode = false);

    [[nodiscard]]
    int evaluateMove(const Board& root, Move move, int depth, int alpha, int beta);

    [[nodiscard]]
    bool searchRoot(
        const Board& root, Move* moves, unsigned int numMoves, int depth,
        Move& bestMove, int& bestScore, bool allowPartial
    );

public:
    Worker(SearchState& state, ThreadData& data, bool isMain) : m_State(state), m_Data(data), m_IsMain(isMain) {}

    [[nodiscard]]
    inline uint64_t GetNodes() const noexcept {
        return m_Nodes.load(std::memory_order_relaxed);
    }

    [[nodiscard]]
    inline int GetSelDepth() const noexcept {
        return m_SelDepth.load(std::memory_order_relaxed);
    }

    [[nodiscard]]
    inline bool Wins(const Board& board, Move move, int material) const {
        return see(board, move, material);
    }

    [[nodiscard]]
    bool OthersBelow(const Board& root, const Move* moves, unsigned int numMoves, Move best, int depth, int threshold) {
        for (unsigned int i = 0u; i < numMoves; ++i) {
            if (moves[i] == best) continue;

            // null window, only which side of the threshold matters
            const int score = evaluateMove(root, moves[i], depth, threshold - 1, threshold);

            if (m_State.IsCancelled() || score >= threshold) return false;
        }

        return true;
    }

    [[nodiscard]]
    inline Move GetReply() const noexcept {
        return m_Reply;
    }

    [[nodiscard]]
    inline int TakeBestMoveChanges() noexcept {
        return std::exchange(m_BestMoveChanges, 0);
    }

    [[nodiscard]]
    inline float GetRootEffort() const noexcept {
        return m_RootEffort;
    }

    [[nodiscard]]
    unsigned int OrderedRootMoves(const Board& root, Move* out) const;

    [[nodiscard]]
    bool SearchDepth(
        const Board& root, Move* moves, unsigned int numMoves, int depth,
        Move& bestMove, int& bestScore
    ) {
        return searchRoot(root, moves, numMoves, depth, bestMove, bestScore, true);
    }

    // a line below the best one. leaves what time management and pondering read untouched
    bool SearchLine(const Board& root, Move* moves, unsigned int numMoves, int depth, Move& bestMove, int& bestScore) {
        const Move reply = m_Reply;
        const float effort = m_RootEffort;
        const int changes = m_BestMoveChanges;

        const bool done = searchRoot(root, moves, numMoves, depth, bestMove, bestScore, false);

        m_Reply = reply;
        m_RootEffort = effort;
        m_BestMoveChanges = changes;

        return done;
    }

    void RunHelper(const Board& root, int helperId);

    [[nodiscard]]
    int DeepenUntilCancelled(const Board& root);
};

#pragma region Helpers

[[nodiscard]]
static constexpr inline bool IsUnderPromotion(MoveFlag flag) noexcept {
    return IsPromotion(flag) && PromotionPiece(flag) != PieceType::Queen;
}

#pragma region SEE

// static exchange evaluation: does the capture sequence on the target square net at least
// threshold? both sides capture with their cheapest piece and may stop when it suits them.
// answered without playing out more of the exchange than it takes
bool Worker::see(const Board& b, Move move, int threshold) const {
    const bool isEnPassant = HasFlag(move.Flag, MoveFlag::EnPassant);
    const int toSq = move.TargetSquare;
    const int fromSq = move.StartingSquare;

    const PieceType capturedType = isEnPassant ? PieceType::Pawn : b.GetPieceAt(toSq).Type;

    const auto value = [](PieceType type) {
        return type == PieceType::King ? SeeKingValue : PieceValue[static_cast<int>(type)];
        };

    // short even if the piece is never taken back
    int swap = (capturedType == PieceType::None ? 0 : value(capturedType)) - threshold;
    if (swap < 0) return false;

    // enough even if it is lost for nothing
    const Piece mover = b.GetPieceAt(fromSq);
    swap = value(mover.Type) - swap;
    if (swap <= 0) return true;

    // occupancy with attacker and ep victim
    uint64_t occ = b.GetOccupancyMap() & ~IndexToMask(fromSq);
    if (isEnPassant) occ &= ~IndexToMask(EnPassantVictim(move));

    const auto both = [&](int type) { return b.GetPieceMask(type) | b.GetPieceMask(Idx::Black + type); };

    const uint64_t diagSliders = both(Idx::Bishop) | both(Idx::Queen);
    const uint64_t orthSliders = both(Idx::Rook) | both(Idx::Queen);

    uint64_t attackers = occ & (
        // white pawn attackers sit where a black pawn on toSq would attack, and the other way round
        (MoveGen::LUTs::PawnAttacks[1][toSq] & b.GetPieceMask(Idx::Pawn)) |
        (MoveGen::LUTs::PawnAttacks[0][toSq] & b.GetPieceMask(Idx::Black + Idx::Pawn)) |
        (MoveGen::LUTs::KnightAttacks[toSq] & both(Idx::Knight)) |
        (MoveGen::LUTs::KingAttacks[toSq] & both(Idx::King)) |
        (MoveGen::MagicBitboard::DiagonalAttacks(toSq, occ) & diagSliders) |
        (MoveGen::MagicBitboard::OrthogonalAttacks(toSq, occ) & orthSliders)
    );

    static constexpr PieceType Order[] = {
        PieceType::Pawn, PieceType::Knight, PieceType::Bishop,
        PieceType::Rook, PieceType::Queen, PieceType::King
    };

    PieceColor side = mover.Color;
    bool result = true;

    while (true) {
        side = InvertColor(side);
        const int colorOff = side == PieceColor::Black ? Idx::Black : 0;

        // least valuable attacker of side
        uint64_t attacker = 0ull;
        PieceType type = PieceType::None;

        for (const PieceType pt : Order) {
            if (const uint64_t candidates = attackers & b.GetPieceMask(static_cast<int>(pt) + colorOff)) {
                // lowest set bit
                attacker = candidates & ~(candidates - 1);
                type = pt;
                break;
            }
        }

        if (!attacker) break;

        result = !result;

        // the king can only take if nothing takes it back
        if (type == PieceType::King) {
            const uint64_t theirs = b.GetOccupancyMap(InvertColor(side));
            return (attackers & theirs) ? !result : result;
        }

        swap = value(type) - swap;
        if (swap < static_cast<int>(result)) break;

        occ &= ~attacker;

        // a slider behind the piece that just captured may now reach the square
        if (type == PieceType::Pawn || type == PieceType::Bishop || type == PieceType::Queen) {
            attackers |= MoveGen::MagicBitboard::DiagonalAttacks(toSq, occ) & diagSliders;
        }
        if (type == PieceType::Rook || type == PieceType::Queen) {
            attackers |= MoveGen::MagicBitboard::OrthogonalAttacks(toSq, occ) & orthSliders;
        }

        attackers &= occ;
    }

    return result;
}

#pragma region Move Ranking

int Worker::scoreMove(const Board& b, Move move) const noexcept {
    // ordering guess from the move itself, tt move and killers are added by the caller
    const bool isCapture = HasFlag(move.Flag, MoveFlag::Capture);

    // history is for quiet moves only
    int score = (
        (isCapture || IsPromotion(move.Flag)) ? 0
        : m_Data.HistoryTable[HistoryIndex(b.GetSideToMove(), move.StartingSquare, move.TargetSquare)] / QuietOrderDiv
    );

    // promotions, non queen almost never best
    if (IsPromotion(move.Flag)) {
        score += IsUnderPromotion(move.Flag) ? UnderPromotion : PieceValue[static_cast<int>(PieceType::Queen)] * PromotionMult;
    }

    // captures, by victim minus attacker
    if (isCapture) {
        const PieceType victimType = HasFlag(move.Flag, MoveFlag::EnPassant)
            ? PieceType::Pawn : b.GetPieceAt(move.TargetSquare).Type;

        const int victimValue = PieceValue[static_cast<int>(victimType)];
        const int attackerValue = PieceValue[static_cast<int>(b.GetPieceAt(move.StartingSquare).Type)];
        const int gain = victimValue - attackerValue;

        if (gain > 0) {
            // winning capture
            score += WinningCapture + gain + victimValue;
        } else if (gain == 0) {
            // equal capture
            score += EqualCapture + victimValue;
        } else {
            // losing capture
            score += LosingCapture + gain;
        }
    }

    if (HasFlag(move.Flag, MoveFlag::Check)) {
        score += CheckBonus;
    }

    if (IsCastle(move.Flag)) {
        score += CastleBonus;
    }

    return score;
}

#pragma region Quiescence

int Worker::quiescence(const Board& b, int alpha, int beta, int ply) {
    if (!countNode(ply)) return CancelScore;

    // only captures and queen promotions, all moves in check,
    // so eval is never taken in the middle of an exchange
    const int originalAlpha = alpha;
    const bool pvNode = beta - alpha > 1;

    Move ttMove;
    int ttEval = NoEval;
    int ttBound = NoEval;
    TranspositionTable::Flag ttBoundFlag{};

    // tt cutoff
    if (TranspositionTable::Entry tte; m_State.TT.Peek(b.GetHash(), tte)) {
        const int score = ScoreFromTT(tte.Score, ply);

        ttBound = tte.Score;
        ttBoundFlag = tte.NodeFlag;
        ttMove = tte.BestMove;
        ttEval = tte.Eval;

        const bool usable =
            tte.NodeFlag == TranspositionTable::Flag::Exact ||
            (tte.NodeFlag == TranspositionTable::Flag::LowerBound && score >= beta) ||
            (tte.NodeFlag == TranspositionTable::Flag::UpperBound && score <= alpha);

        if (usable && b.GetHalfMoveClock() < TTCutoffMaxHalfMove && (!pvNode || tte.NodeFlag == TranspositionTable::Flag::Exact)) {
            return score;
        }
    }

    const uint64_t checkMask = MoveGen::CheckMask(b);

    // no standing pat in check
    const bool inCheck = checkMask != ~0ull;

    int standPat = -Inf;
    int rawStandPat = NoEval;
    int bestScore = -Inf;
    Move bestMove;
    int deltaMargin = DeltaMargin;

    // stand pat: not capturing is usually an option
    if (!inCheck) {
        standPat = ttEval != NoEval ? ttEval : Eval::Evaluate(b, m_Data.PawnTT);
        rawStandPat = standPat;
        standPat += correction(b, ply);

        // a stored search result is a better bound than the static eval
        if (ttBound != NoEval && std::abs(ttBound) < MateThreshold) {
            if (ttBoundFlag == TranspositionTable::Flag::LowerBound ? ttBound > standPat : ttBound < standPat) {
                standPat = ttBound;
            }
        }

        if (standPat >= beta) return standPat;
        if (standPat > alpha) alpha = standPat;

        bestScore = standPat;

        deltaMargin = static_cast<int>(DeltaMargin * (1.f + m_Desperation * EaseMarginScale));
    }

    UninitArray<Move, MaxLegalMoves> captureMoves;
    unsigned int numCaptures = 0u;

    if (inCheck) {
        MoveGen::Legal(b, checkMask, captureMoves, numCaptures);
    } else {
        MoveGen::Captures(b, checkMask, captureMoves, numCaptures);
        MoveGen::QueenPromotions(b, checkMask, captureMoves, numCaptures);
    }

    if (inCheck && numCaptures == 0u) return matedScore(b, ply);

    UninitArray<ScoredMove, MaxLegalMoves> moves;
    unsigned int numMoves = 0u;

    for (unsigned int i = 0u; i < numCaptures; ++i) {
        const Move move = captureMoves[i];

        if (!inCheck) {
            if (IsUnderPromotion(move.Flag)) continue;

            int gain = 0;

            if (HasFlag(move.Flag, MoveFlag::Capture)) {
                const PieceType victimType = HasFlag(move.Flag, MoveFlag::EnPassant)
                    ? PieceType::Pawn : b.GetPieceAt(move.TargetSquare).Type;

                gain = PieceValue[static_cast<int>(victimType)];
            }

            if (IsPromotion(move.Flag)) {
                gain += PieceValue[static_cast<int>(PromotionPiece(move.Flag))] - PieceValue[0];
            }

            // delta pruning: even a perfect capture can't raise alpha
            if (standPat + gain + deltaMargin < alpha) continue;

            // skip captures that lose by SEE
            if (!IsPromotion(move.Flag) && !see(b, move, 0)) continue;
        }

        int moveScore = scoreMove(b, move);
        if (move == ttMove) moveScore += Inf;

        moves[numMoves++] = ScoredMove(move, moveScore);
    }

    if (numMoves == 0u) return bestScore;

    for (unsigned int i = 0u; i < numMoves; ++i) {
        PickBestMove(moves, numMoves, i);

        Board copy = b;
        copy.DoMove(moves[i].Move);

        m_State.TT.Prefetch(copy.GetHash());

        // for the child's correction history
        if (ply + 1 < MaxPly) {
            m_Data.ContKey[ply + 1] = ContinuationKey(b.GetPieceAt(moves[i].Move.StartingSquare), moves[i].Move.TargetSquare);
        }

        const int score = -quiescence(copy, -beta, -alpha, ply + 1);

        // out of nodes, this score is from an unfinished search
        if (m_State.NodeLimit && m_State.IsCancelled()) return CancelScore;

        if (score > bestScore) {
            bestScore = score;
            bestMove = moves[i].Move;
        }

        if (score > alpha) alpha = score;
        if (alpha >= beta) break;
    }

    if (!m_State.IsCancelled()) {
        TranspositionTable::Flag flag;
        if (bestScore >= beta) flag = TranspositionTable::Flag::LowerBound;
        else if (bestScore > originalAlpha) flag = TranspositionTable::Flag::Exact;
        else flag = TranspositionTable::Flag::UpperBound;

        // mate scores are stored relative to this node, not the root
        int ttStoreScore = bestScore;
        if (bestScore > MateThreshold) ttStoreScore = bestScore + ply;
        if (bestScore < -MateThreshold) ttStoreScore = bestScore - ply;

        m_State.TT.Store(b.GetHash(), 0, ttStoreScore, flag, flag == TranspositionTable::Flag::UpperBound ? Move() : bestMove, inCheck ? NoEval : rawStandPat, false);
    }

    return bestScore;
}

#pragma region Negamax

int Worker::negamax(const Board& b, int depth, int alpha, int beta, int ply, int ext, bool cutNode) {
    if (m_State.IsCancelled()) return CancelScore;

    // qsearch counts its own nodes
    if (depth > 0 && !countNode(ply)) return CancelScore;

    ThreadData& td = m_Data;

    const PieceColor sideToMove = b.GetSideToMove();

    const bool pvNode = beta - alpha > 1;
    const bool excluded = static_cast<bool>(td.ExcludedMove[ply]);

    // mate distance pruning
    alpha = std::max(alpha, ply - Inf);
    beta = std::min(beta, Inf - ply - 1);

    if (alpha >= beta) return alpha;

    // draws
    {
        const bool fifty = b.FiftyMoveRule();

        if (fifty || isRepetition(b, ply) || b.HasInsufficientMaterial()) {
            // mate on the 50 move limit move still counts
            const bool mated = fifty && b.IsUnderCheck() && !b.HasAnyLegalMoves();

            if (!mated) return DrawScore;
        }
    }

    // can repeat next move so at least a draw
    if (b.GetHalfMoveClock() >= 3 && upcomingRepetition(b, ply)) {
        if (alpha < DrawScore) {
            alpha = DrawScore;
            if (alpha >= beta) return alpha;
        }
    }

    if (depth <= 0) {
        return quiescence(b, alpha, beta, ply);
    }

    if (ply >= MaxPly - 2) {
        return Eval::Evaluate(b, td.PawnTT);
    }

    // used for cutoff, ordering and singular ext
    TranspositionTable::Entry tte;
    const bool ttHit = m_State.TT.Peek(b.GetHash(), tte);

    Move ttMove;
    const bool ttPv = pvNode || (ttHit && tte.Pv);

    // tt cutoff
    if (ttHit) {
        ttMove = tte.BestMove;

        // near the root, search on so a repetition from the game is seen
        const bool repetitionRisk = m_State.HistoryRepeats && ply <= 3;
        const bool ttCutoffAllowed = !excluded && !repetitionRisk && b.GetHalfMoveClock() < TTCutoffMaxHalfMove;
        if (ttCutoffAllowed && tte.Depth >= depth) {
            const int score = ScoreFromTT(tte.Score, ply);

            const bool usable =
                tte.NodeFlag == TranspositionTable::Flag::Exact ||
                (tte.NodeFlag == TranspositionTable::Flag::LowerBound && score >= beta) ||
                (tte.NodeFlag == TranspositionTable::Flag::UpperBound && score <= alpha);

            if (usable) return score;
        }
    }

    // static eval
    const uint64_t checkMask = MoveGen::CheckMask(b);
    const bool inCheck = checkMask != ~0ull;
    const float endgameWeight = Eval::EndgameWeight(b);

    // loosens pruning when root side is losing
    const float ease = m_Desperation;

    const int rawEval = inCheck ? NoEval : (ttHit && tte.Eval != NoEval ? tte.Eval : Eval::Evaluate(b, td.PawnTT, endgameWeight));
    const int staticEval = inCheck ? NoEval : rawEval + correction(b, ply);
    td.StaticEval[ply] = staticEval;

    // tt score beats static eval as a guess when its bound agrees
    int pruneEval = staticEval;
    if (ttHit && !inCheck && std::abs(tte.Score) < MateThreshold) {
        if (
            tte.NodeFlag == TranspositionTable::Flag::Exact ||
            (tte.NodeFlag == TranspositionTable::Flag::LowerBound && tte.Score > staticEval) ||
            (tte.NodeFlag == TranspositionTable::Flag::UpperBound && tte.Score < staticEval)
        ) {
            pruneEval = tte.Score;
        }
    }

    // improving: eval is better than on our last turn
    // no earlier eval to compare = not punished
    bool improving = true;
    if (!inCheck) {
        if (ply >= 2 && td.StaticEval[ply - 2] != NoEval) {
            improving = staticEval > td.StaticEval[ply - 2];
        } else if (ply >= 4 && td.StaticEval[ply - 4] != NoEval) {
            improving = staticEval > td.StaticEval[ply - 4];
        }
    }

    // moves into this node, for cont history
    const int contKey1 = td.ContKey[ply];
    const int contKey2 = ply >= 1 ? td.ContKey[ply - 1] : -1;

    const auto contSum = [&](int key) noexcept {
        return contHistoryScore(contKey1, key) + contHistoryScore(contKey2, key);
        };

    // whole node pruning
    // reverse futility pruning
    // so far above beta that a shallow search won't drop below
    if (
        !pvNode && !inCheck && !excluded &&
        depth <= RfpMaxDepth &&
        std::abs(beta) < MateThreshold
    ) {
        const int margin = static_cast<int>(RfpMargin * depth * (1.f + ease * EaseMarginScale)) - (improving ? RfpImprovingBonus : 0);

        if (pruneEval - margin >= beta) {
            return pruneEval;
        }
    }

    // razoring: far below alpha, only tactics can help
    if (
        !pvNode && !inCheck && !excluded &&
        depth <= RazorMaxDepth &&
        std::abs(alpha) < MateThreshold &&
        pruneEval + RazorPerDepth * depth <= alpha
    ) {
        const int score = quiescence(b, alpha, alpha + 1, ply);
        if (score <= alpha) return score;
    }

    const int myOff = sideToMove == PieceColor::Black ? Idx::Black : 0;

    // null move pruning
    // give them a free move, if we still beat beta a real move will too
    if (
        !pvNode && !inCheck && !excluded &&
        !td.SkipNull[ply] &&
        depth >= NullMinDepth &&
        std::abs(beta) < MateThreshold &&
        pruneEval >= beta &&
        // not with only pawns + king, zugzwang
        (b.GetPieceMask(myOff + Idx::Bishop) | b.GetPieceMask(myOff + Idx::Knight) | b.GetPieceMask(myOff + Idx::Rook) | b.GetPieceMask(myOff + Idx::Queen))
    ) {
        Board copy = b;
        copy.DoNullMove();

        m_State.TT.Prefetch(copy.GetHash());

        td.PositionHistory[ply + 1] = copy.GetHash();
        td.PliesFromNull[ply + 1] = 0;
        td.ContKey[ply + 1] = -1;
        td.SkipNull[ply + 1] = true; // no two null moves in a row

        const int reduction = NullBaseReduction + depth / NullDepthDiv + std::min((pruneEval - beta) / NullEvalDiv, NullEvalMaxBonus);
        const int score = -negamax(copy, depth - 1 - reduction, -beta, -beta + 1, ply + 1, ext, !cutNode);

        td.SkipNull[ply + 1] = false;

        if (m_State.IsCancelled()) return CancelScore;

        // no mate scores from null move
        if (score >= beta) return score >= MateThreshold ? beta : score;
    }

    // probcut
    // a capture that beats beta by a margin at low depth likely holds at full depth
    if (
        !pvNode && !inCheck && !excluded &&
        depth >= ProbcutMinDepth &&
        std::abs(beta) < MateThreshold
    ) {
        const int probcutBeta = beta + ProbcutMargin;

        UninitArray<Move, MaxLegalMoves> captureMoves;
        unsigned int numCaptures = 0u;
        MoveGen::Captures(b, checkMask, captureMoves, numCaptures);

        for (unsigned int i = 0; i < numCaptures; ++i) {
            const Move move = captureMoves[i];

            if (IsUnderPromotion(move.Flag) || !see(b, move, probcutBeta - pruneEval)) {
                continue;
            }

            Board copy = b;
            copy.DoMove(move);

            m_State.TT.Prefetch(copy.GetHash());

            td.PositionHistory[ply + 1] = copy.GetHash();
            td.PliesFromNull[ply + 1] = td.PliesFromNull[ply] + 1;
            td.ContKey[ply + 1] = ContinuationKey(b.GetPieceAt(move.StartingSquare), move.TargetSquare);

            const int score = -negamax(copy, depth - ProbcutDepthReduction, -probcutBeta, -probcutBeta + 1, ply + 1, ext, !cutNode);

            if (m_State.IsCancelled()) return CancelScore;

            if (score >= probcutBeta) return score;
        }
    }

    const bool ttMoveIsCapture = ttMove && b.GetPieceAt(ttMove.TargetSquare).Type != PieceType::None;

    // reduced search can't see the mate, would look like a fail low.
    // only close to the end of it: full width over a long mate never finishes
    const bool mateHunt = alpha >= MateThreshold && Inf - alpha - ply <= MateHuntMaxPly;

    // internal iterative reduction: no tt move, bad ordering, not worth full depth
    if (!inCheck && !mateHunt && depth >= IirMinDepth && !ttMove) {
        --depth;
    }

    // singular extension
    // search again without the tt move, at lower depth
    // if nothing else comes close, this move is carrying the position
    // so it's worth looking deeper
    int singularExtension = 0;

    if (
        !excluded && !inCheck &&
        depth >= SingularMinDepth &&
        ext < MaxExt &&
        ttMove && ttHit &&
        tte.Depth >= depth - SingularTTDepthMargin &&
        tte.NodeFlag != TranspositionTable::Flag::UpperBound &&
        std::abs(tte.Score) < MateThreshold
    ) {
        const int singularBeta = tte.Score - SingularBetaPerDepth * depth;

        td.ExcludedMove[ply] = ttMove;

        const int singularScore = negamax(b, (depth - 1) / 2, singularBeta - 1, singularBeta, ply, ext + 1, cutNode);

        td.ExcludedMove[ply] = Move();

        if (m_State.IsCancelled()) return CancelScore;

        if (singularScore < singularBeta) {
            singularExtension = 1;

            // far below the bar, in a non PV node: extend twice
            if (!pvNode && singularScore < singularBeta - SingularDoubleMargin) singularExtension = 2;
        } else if (singularBeta >= beta) {
            // multicut: fails high even without the tt move
            return singularBeta;
        } else if (tte.Score >= beta) {
            // tt move is fine but not singular: search less
            singularExtension = -1;
        }
    }

    UninitArray<Move, MaxLegalMoves> legalMoves;
    unsigned int numLegal = 0u;
    MoveGen::LegalUnflagged(b, checkMask, legalMoves, numLegal);

    UninitArray<ScoredMove, MaxLegalMoves> moves;
    unsigned int numMoves = 0u;

    // orders the moves from index first on, appending them to the ones already in the list
    const auto scoreRest = [&](unsigned int first) noexcept {
        MoveGen::FlagChecks(b, legalMoves + first, numLegal - first);

        // squares where a piece would be hit by something cheaper, per piece type
        uint64_t cheaper[6]{};
        {
            const int them = static_cast<int>(sideToMove) ^ 1;
            const int off = them * Idx::Black;
            const uint64_t occ = b.GetOccupancyMap();
            const uint64_t pawns = b.GetPieceMask(off + Idx::Pawn);

            uint64_t attacked = them
                ? (((pawns & ~FileMask(0)) << 7) | ((pawns & ~FileMask(7)) << 9))
                : (((pawns & ~FileMask(0)) >> 9) | ((pawns & ~FileMask(7)) >> 7));
            cheaper[Idx::Knight] = cheaper[Idx::Bishop] = attacked;

            for (uint64_t m = b.GetPieceMask(off + Idx::Knight); m; m &= m - 1) attacked |= MoveGen::LUTs::KnightAttacks[MaskToIndex(m)];
            for (uint64_t m = b.GetPieceMask(off + Idx::Bishop); m; m &= m - 1) attacked |= MoveGen::MagicBitboard::DiagonalAttacks(MaskToIndex(m), occ);
            cheaper[Idx::Rook] = attacked;

            for (uint64_t m = b.GetPieceMask(off + Idx::Rook); m; m &= m - 1) attacked |= MoveGen::MagicBitboard::OrthogonalAttacks(MaskToIndex(m), occ);
            cheaper[Idx::Queen] = attacked;
        }

        for (unsigned int i = first; i < numLegal; ++i) {
            const Move move = legalMoves[i];
            if (move == td.ExcludedMove[ply]) continue;

            int moveScore = scoreMove(b, move);
            const bool isCapture = HasFlag(move.Flag, MoveFlag::Capture);

            // tt move first
            if (move == ttMove) {
                moveScore += Inf;
            } else if (isCapture) {
                // capture can look losing by values but be fine (undefended victim)
                const int victimValue = (
                    HasFlag(move.Flag, MoveFlag::EnPassant) ? PieceValue[0]
                    : PieceValue[static_cast<int>(b.GetPieceAt(move.TargetSquare).Type)]
                );

                if (victimValue < PieceValue[static_cast<int>(b.GetPieceAt(move.StartingSquare).Type)]) {
                    // really losing captures go after quiets
                    moveScore += see(b, move, 0) ? SeeSafeCapture : BadCapture;
                }
            } else if (!IsPromotion(move.Flag)) {
                const int key = ContinuationKey(b.GetPieceAt(move.StartingSquare), move.TargetSquare);
                moveScore += contSum(key) / QuietOrderDiv;

                // rescue attacked pieces first, don't walk into cheap attacks
                const int type = static_cast<int>(b.GetPieceAt(move.StartingSquare).Type);
                moveScore += ThreatOrderBonus[type] * (static_cast<int>((cheaper[type] >> move.StartingSquare) & 1ull)
                    - static_cast<int>((cheaper[type] >> move.TargetSquare) & 1ull));

                // quiet killers
                if (!HasFlag(move.Flag, MoveFlag::Check)) {
                    if (move == td.KillerMoves[ply][0]) moveScore += KillerBonus[0];
                    if (move == td.KillerMoves[ply][1]) moveScore += KillerBonus[1];
                }
            }

            moves[numMoves++] = ScoredMove(move, moveScore);
        }
        };

    // the table move usually cuts off on its own, so it goes first and the rest wait
    bool unscored = false;

    if (ttMove && !excluded) {
        for (unsigned int i = 0u; i < numLegal; ++i) {
            if (!(legalMoves[i] == ttMove)) continue;

            std::swap(legalMoves[0], legalMoves[i]);
            MoveGen::FlagChecks(b, legalMoves, 1u);
            moves[numMoves++] = ScoredMove(legalMoves[0], Inf);
            unscored = true;
            break;
        }
    }

    if (!unscored) scoreRest(0u);

    // mate or stalemate
    if (numMoves == 0u) {
        if (excluded) {
            return alpha;
        }

        return inCheck ? matedScore(b, ply) : DrawScore; // else stalemate
    }

    int bestScore = -Inf;
    const int originalAlpha = alpha;
    Move bestMove;

    UninitArray<Move, 64> quietsTried;
    unsigned int numQuietsTried = 0u;

    bool bestIsCapture = false;

    // lmp counts quiets only
    unsigned int quietsSeen = 0u;

    // main loop
    for (unsigned int i = 0u; i < numMoves || unscored; ++i) {
        if (unscored && i == 1u) {
            unscored = false;
            scoreRest(1u);
            if (i >= numMoves) break;
        }

        // order lazily, only reached moves
        PickBestMove(moves, numMoves, i);

        const Move move = moves[i].Move;

        const bool isCapture = HasFlag(move.Flag, MoveFlag::Capture);
        const bool isCheckMove = HasFlag(move.Flag, MoveFlag::Check);
        const bool isPromo = IsPromotion(move.Flag);
        const bool isQuiet = !isCapture && !isCheckMove && !isPromo;

        // underpromotions are pruned like quiet moves
        const bool isPrunable = isQuiet || (isPromo && !isCapture && !isCheckMove && IsUnderPromotion(move.Flag));
        const unsigned int quietIndex = isPrunable ? quietsSeen++ : 0u;

        const Piece mover = b.GetPieceAt(move.StartingSquare);
        const int contKey = ContinuationKey(mover, move.TargetSquare);

        // combined history score, for pruning + reductions
        int histScore = 0;
        if (isQuiet) {
            histScore = td.HistoryTable[HistoryIndex(sideToMove, move.StartingSquare, move.TargetSquare)] + contSum(contKey);
        }

        // no pruning while every move so far loses to mate, or hunting a faster mate
        if (!inCheck && bestScore > -MateThreshold && std::abs(alpha) < MateThreshold) {
            // late move pruning
            if (isPrunable && depth <= LmpMaxDepth) {
                const int limit = static_cast<int>((LmpTable[depth] >> (improving ? 0 : 1)) * (1.f + ease * EaseLmpScale));

                if (quietIndex >= static_cast<unsigned>(limit)) continue;
            }

            // history pruning: quiets that kept failing
            if (!pvNode && isQuiet && depth <= HistoryPruneMaxDepth && histScore < -HistoryPrunePerDepth * depth) continue;

            // futility: static eval far below alpha, a quiet move cant recover
            if (isPrunable && depth <= FutilityMaxDepth) {
                const int margin = static_cast<int>((FutilityBase + FutilityPerDepth * depth) * (1.f + ease * EaseMarginScale));

                if (pruneEval + margin <= alpha) continue;
            }

            // quiets that drop material
            if (isQuiet && !IsCastle(move.Flag) && depth <= SeeQuietMaxDepth && !see(b, move, -SeeQuietPerDepth * depth)) continue;

            // low depth: skip moves that lose a lot by SEE
            if (!pvNode && isCapture && depth <= SeePruneMaxDepth) {
                const int threshold = static_cast<int>(SeePrunePerDepth * depth * (1.f + ease * EaseMarginScale));

                if (!see(b, move, -threshold)) continue;
            }
        }

        // survived pruning, make it
        Board copy = b;
        copy.DoMove(move);

        m_State.TT.Prefetch(copy.GetHash());

        td.PositionHistory[ply + 1] = copy.GetHash();
        td.PliesFromNull[ply + 1] = td.PliesFromNull[ply] + 1;
        td.ContKey[ply + 1] = contKey;

        // extensions: safe checks and a singular tt move
        int extension = 0;
        if (ext < MaxExt && HasFlag(move.Flag, MoveFlag::Check)) extension += see(b, move, 0);
        if (move == ttMove) extension += singularExtension;
        extension = std::min(extension, MaxExtensionPerMove);

        const int newExt = ext + std::max(extension, 0);
        const int nextDepth = depth - 1 + extension;

        // pvs: the first move is assumed best, the rest only have to be proven worse
        int score;

        if (i == 0) {
            // first move: full window
            score = -negamax(copy, nextDepth, -beta, -alpha, ply + 1, newExt, pvNode ? false : !cutNode);
        } else {
            bool searchFull = true;

            // late move reduction
            if (
                !mateHunt && depth >= LmrMinDepth && i > LmrMinMoveIndex &&
                !isCapture && !isCheckMove &&
                !(isPromo && !IsUnderPromotion(move.Flag))
            ) {
                // base from depth and move number, then nudged
                int reduction = DepthReduction(depth, i + 1);

                if (pvNode) --reduction;
                if (!improving) ++reduction;
                if (cutNode) ++reduction;
                if (ttPv && !pvNode) --reduction;
                if (ttMoveIsCapture && move != ttMove) ++reduction;
                if (move == td.KillerMoves[ply][0] || move == td.KillerMoves[ply][1]) --reduction;

                // good history -> reduce less, bad history -> reduce more
                reduction -= std::clamp(histScore / LmrHistoryDiv, -LmrHistoryClamp, LmrHistoryClamp);

                if (reduction > 0) {
                    const int reducedDepth = std::max(1, nextDepth - reduction);

                    score = -negamax(copy, reducedDepth, -alpha - 1, -alpha, ply + 1, newExt, true);

                    if (m_State.IsCancelled()) return CancelScore;

                    // re-search at full depth only if the reduced search surprised us
                    searchFull = score > alpha && reducedDepth < nextDepth;

                    // how far it beat alpha decides how deep the re-search goes
                    if (searchFull) {
                        const int deeper = score > bestScore + LmrDeeperMargin;
                        const int shallower = score < bestScore + LmrShallowerMargin;
                        const int researchDepth = nextDepth + deeper - shallower;

                        searchFull = false;

                        if (researchDepth > reducedDepth) {
                            score = -negamax(copy, researchDepth, -alpha - 1, -alpha, ply + 1, newExt, !cutNode);
                            if (m_State.IsCancelled()) return CancelScore;
                        }
                    }
                } else {
                    score = alpha + 1; // forces the scout below
                }
            } else {
                score = alpha + 1;
            }

            // scout with a null window at full depth
            if (searchFull) {
                score = -negamax(copy, nextDepth, -alpha - 1, -alpha, ply + 1, newExt, !cutNode);

                if (m_State.IsCancelled()) return CancelScore;
            }

            // re-search with the full window if the scout landed inside it
            if (score > alpha && score < beta) {
                score = -negamax(copy, nextDepth, -beta, -alpha, ply + 1, newExt, false);
            }
        }

        if (m_State.IsCancelled()) return CancelScore;

        if (score > bestScore) {
            bestScore = score;
            bestMove = move;
            bestIsCapture = isCapture;
        }

        if (score > alpha) {
            alpha = score;
        }

        if (alpha >= beta) {
            // beta cutoff
            const int bonus = std::min(depth * depth * HistoryBonusMult, HistoryBonusMax);

            // a quiet move cut off, remember it
            if (isQuiet) {
                updateHistory(sideToMove, move.StartingSquare, move.TargetSquare, bonus);
                updateContHistory(contKey1, contKey, bonus);
                updateContHistory(contKey2, contKey, bonus);

                // earlier quiets that didn't cut get penalised
                for (unsigned int q = 0u; q < numQuietsTried; ++q) {
                    const Move failed = quietsTried[q];
                    const int failedKey = ContinuationKey(b.GetPieceAt(failed.StartingSquare), failed.TargetSquare);

                    updateHistory(sideToMove, failed.StartingSquare, failed.TargetSquare, -bonus);
                    updateContHistory(contKey1, failedKey, -bonus);
                    updateContHistory(contKey2, failedKey, -bonus);
                }

                // shift register, same move twice would leave one killer
                if (move != td.KillerMoves[ply][0]) {
                    td.KillerMoves[ply][1] = td.KillerMoves[ply][0];
                    td.KillerMoves[ply][0] = move;
                }
            }

            break;
        }

        if (isQuiet && numQuietsTried < 64u) {
            quietsTried[numQuietsTried++] = move;
        }
    }

    // learn from the result

    TranspositionTable::Flag flag;
    if (bestScore <= originalAlpha) flag = TranspositionTable::Flag::UpperBound;
    else if (bestScore >= beta) flag = TranspositionTable::Flag::LowerBound;
    else flag = TranspositionTable::Flag::Exact;

    int ttStoreScore = bestScore;
    if (bestScore > MateThreshold) ttStoreScore = bestScore + ply;
    if (bestScore < -MateThreshold) ttStoreScore = bestScore - ply;

    // correction history: remember how wrong the static eval was
    // only where the score says something about the eval:
    // no best capture, and a bound on the useful side of it
    if (
        !excluded && !inCheck && !(bestMove && bestIsCapture) &&
        std::abs(bestScore) < MateThreshold &&
        !(flag == TranspositionTable::Flag::LowerBound && bestScore <= staticEval) &&
        !(flag == TranspositionTable::Flag::UpperBound && bestScore >= staticEval)
    ) {
        const int target = std::clamp((bestScore - rawEval) * CorrGrain, -CorrMax, CorrMax);
        const int weight = std::min(depth + 1, 16); // deeper results weigh more

        int16_t* entries[5];
        const unsigned int count = correctionEntries(b, ply, entries);

        for (unsigned int i = 0u; i < count; ++i) {
            *entries[i] = static_cast<int16_t>((*entries[i] * (256 - weight) + target * weight) / 256);
        }
    }

    // expected reply, for pondering
    if (ply == 1 && !excluded) m_PlyOneBest = bestMove;

    // a singular search is missing a move, don't store it
    if (!excluded) {
        // fail low has no real best move, keep it out of ordering
        m_State.TT.Store(
            b.GetHash(), depth, ttStoreScore, flag,
            flag == TranspositionTable::Flag::UpperBound ? Move() : bestMove, rawEval, ttPv
        );
    }

    return bestScore;
}

#pragma region Root Search

int Worker::evaluateMove(const Board& root, Move move, int depth, int alpha, int beta) {
    Board copy = root;
    copy.DoMove(move);

    m_Data.PositionHistory[1] = copy.GetHash();
    // no null move behind the root
    m_Data.PliesFromNull[1] = 100;
    m_Data.ContKey[0] = -1;
    m_Data.ContKey[1] = ContinuationKey(root.GetPieceAt(move.StartingSquare), move.TargetSquare);

    // root checks extend like any other
    const int extension = HasFlag(move.Flag, MoveFlag::Check) ? 1 : 0;

    m_PlyOneBest = Move();

    return -negamax(copy, depth - 1 + extension, -beta, -alpha, 1, extension);
}

bool Worker::searchRoot(
    const Board& root, Move* moves, unsigned int numMoves, int depth,
    Move& bestMove, int& bestScore, bool allowPartial
) {
    Move rootNodeMove[MaxLegalMoves];
    uint64_t rootNodeCount[MaxLegalMoves];
    const uint64_t nodesAtStart = m_Nodes.load(std::memory_order_relaxed);

    // compared against two plies down
    m_Data.StaticEval[0] = MoveGen::CheckMask(root) == ~0ull ? Eval::Evaluate(root, m_Data.PawnTT) : NoEval;

    // 0..1, how badly we're losing
    m_Desperation = bestScore > -Inf ? std::clamp((static_cast<float>(-bestScore) - DesperationStart) / DesperationRange, 0.f, 1.f) : 0.f;

    // aspiration window: narrow around the last score, widen and retry if outside
    int delta = AspirationDelta;
    int aspirationAlpha = (depth >= AspirationMinDepth && bestScore > -Inf) ? bestScore - delta : -Inf;
    int aspirationBeta = (depth >= AspirationMinDepth && bestScore < Inf) ? bestScore + delta : Inf;

    Move iterationBest = bestMove;
    Move iterationReply = m_Reply;
    int iterationScore = -Inf;

    // best move of an unfinished iteration, above the aspiration floor.
    // only full window searches count, a scout's "better" is often refuted
    Move partialBest;
    Move partialReply;
    int partialScore = -Inf;

    const auto note = [&](Move move, int score) {
        if (score == CancelScore || score == -CancelScore) return;

        if (score > aspirationAlpha && score > partialScore) {
            partialBest = move;
            partialReply = m_PlyOneBest;
            partialScore = score;
        }
        };

    const bool rootInCheck = MoveGen::CheckMask(root) != ~0ull;

    while (true) {
        int alpha = aspirationAlpha;
        const int beta = aspirationBeta;

        iterationScore = -Inf;
        bool failedHigh = false;
        unsigned int failedIndex = 0u;

        for (unsigned int i = 0u; i < numMoves; ++i) {
            const Move move = moves[i];
            const uint64_t nodesBefore = m_Nodes.load(std::memory_order_relaxed);

            int score;

            if (i == 0u) {
                score = evaluateMove(root, move, depth, alpha, beta);
                note(move, score);
            } else {
                // pvs: only the best move needs an exact score, scout the rest with a null window,
                // late quiets at reduced depth first
                int rootReduction = 0;

                if (
                    !rootInCheck && depth >= LmrMinDepth && i >= RootLmrMinMoveIndex &&
                    !HasFlag(move.Flag, MoveFlag::Capture) && !HasFlag(move.Flag, MoveFlag::Check) && !IsPromotion(move.Flag) &&
                    (std::abs(alpha) < MateThreshold || Inf - std::abs(alpha) > MateHuntMaxPly)
                ) {
                    rootReduction = std::clamp(DepthReduction(depth, static_cast<int>(i) + 1), 0, depth - 2);
                }

                score = evaluateMove(root, move, depth - rootReduction, alpha, alpha + 1);

                if (rootReduction > 0 && !m_State.IsCancelled() && score > alpha) {
                    score = evaluateMove(root, move, depth, alpha, alpha + 1);
                }

                if (!m_State.IsCancelled() && score > alpha && score < beta) {
                    score = evaluateMove(root, move, depth, alpha, beta);
                    note(move, score);
                }
            }

            // nodes per root move, for the effort share
            {
                const uint64_t spent = m_Nodes.load(std::memory_order_relaxed) - nodesBefore;
                unsigned int k = 0u;

                while (k < numMoves && rootNodeMove[k] && !(rootNodeMove[k] == move)) ++k;

                if (k < numMoves) {
                    if (!rootNodeMove[k]) {
                        rootNodeMove[k] = move;
                        rootNodeCount[k] = 0ull;
                    }

                    rootNodeCount[k] += spent;
                }
            }

            // out of time, keep the best of what finished
            if (m_State.IsCancelled()) {
                if (allowPartial && partialScore > -Inf) {
                    bestMove = partialBest;
                    m_Reply = partialReply;
                    bestScore = partialScore;
                }

                return false;
            }

            if (i > 0u && score > iterationScore && score > alpha) ++m_BestMoveChanges;

            if (score > iterationScore) {
                iterationScore = score;
                iterationBest = move;
                iterationReply = m_PlyOneBest;
            }

            if (score > alpha) alpha = score;

            // true score >= beta: stop, re-search wider,
            // the rest would only get an empty window
            if (score >= beta) {
                failedHigh = true;
                failedIndex = i;
                break;
            }
        }

        if (failedHigh) {
            // verify the move that failed high first
            std::rotate(moves, moves + failedIndex, moves + failedIndex + 1);

            aspirationBeta = delta > AspirationMaxDelta ? Inf : std::min<int>(Inf, aspirationBeta + delta);
            delta *= 2;
            continue;
        }

        // fail low
        if (iterationScore <= aspirationAlpha && aspirationAlpha > -Inf) {
            aspirationAlpha = delta > AspirationMaxDelta ? -Inf : std::max<int>(-Inf, aspirationAlpha - delta);
            delta *= 2;
            continue;
        }

        break; // inside the window, accept
    }

    bestMove = iterationBest;
    bestScore = iterationScore;
    m_Reply = iterationReply;

    {
        const uint64_t total = m_Nodes.load(std::memory_order_relaxed) - nodesAtStart;
        uint64_t mine = 0ull;

        for (unsigned int k = 0u; k < numMoves && rootNodeMove[k]; ++k) {
            if (rootNodeMove[k] == bestMove) mine = rootNodeCount[k];
        }

        m_RootEffort = total ? static_cast<float>(mine) / static_cast<float>(total) : 0.f;
    }

    // best move first, then by the nodes each move took this iteration.
    // not by score: a move that failed low only has a rough upper bound, often
    // from a single pruned node, and sorting it late reduces it more next time
    const auto nodesFor = [&](Move move) {
        for (unsigned int k = 0u; k < numMoves && rootNodeMove[k]; ++k) {
            if (rootNodeMove[k] == move) return rootNodeCount[k];
        }

        return uint64_t{0};
        };

    unsigned int order[MaxLegalMoves];
    uint64_t effort[MaxLegalMoves];

    for (unsigned int i = 0u; i < numMoves; ++i) {
        order[i] = i;
        effort[i] = nodesFor(moves[i]);
    }

    std::stable_sort(order, order + numMoves, [&](unsigned int a, unsigned int c) {
        const bool aBest = moves[a] == bestMove;
        const bool cBest = moves[c] == bestMove;
        if (aBest != cBest) return aBest;
        return effort[a] > effort[c];
    });

    Move sorted[MaxLegalMoves];
    for (unsigned int i = 0u; i < numMoves; ++i) sorted[i] = moves[order[i]];
    for (unsigned int i = 0u; i < numMoves; ++i) moves[i] = sorted[i];

    return true;
}

unsigned int Worker::OrderedRootMoves(const Board& root, Move* out) const {
    UninitArray<ScoredMove, MaxLegalMoves> scored;
    unsigned int numMoves = 0u;

    // from an earlier search of this position
    Move ttMove;
    if (TranspositionTable::Entry tte; m_State.TT.Peek(root.GetHash(), tte)) ttMove = tte.BestMove;

    {
        UninitArray<Move, MaxLegalMoves> legalMoves;

        MoveGen::Legal(root, legalMoves, numMoves);

        for (unsigned int i = 0u; i < numMoves; ++i) {
            scored[i] = ScoredMove(legalMoves[i], scoreMove(root, legalMoves[i]) + (legalMoves[i] == ttMove ? Inf : 0));
        }
    }

    std::sort(scored.data(), scored.data() + numMoves,
        [](const ScoredMove& a, const ScoredMove& b) -> bool {
            return a.Score > b.Score;
        }
    );

    for (unsigned int i = 0u; i < numMoves; ++i) out[i] = scored[i].Move;

    return numMoves;
}

void Worker::RunHelper(const Board& root, int helperId) {
    UninitArray<Move, MaxLegalMoves> rootMoves;
    const unsigned int numMoves = OrderedRootMoves(root, rootMoves);

    if (numMoves <= 1u) return;

    // extra threads skip some depths to spread out, they help through the shared table
    // spread work by depth
    const int idx = (helperId - 1) % 20;

    Move bestMove = rootMoves[0];
    int bestScore = -Inf;

    for (int depth = 1; depth <= MaxDepth && !m_State.IsCancelled(); ++depth) {
        if (((depth + SkipPhase[idx]) / SkipSize[idx]) % 2) continue;

        if (!searchRoot(root, rootMoves, numMoves, depth, bestMove, bestScore, false)) break;
    }
}

int Worker::DeepenUntilCancelled(const Board& root) {
    m_Data.PositionHistory[1] = root.GetHash();
    m_Data.PliesFromNull[1] = 100;

    int deepestScore = 0;
    int depth = 0;

    do {
        const int score = negamax(root, ++depth, -Inf, Inf);

        if (score != CancelScore && score != -CancelScore) {
            deepestScore = score;

            // fully searched mate won't change with depth
            if (std::abs(score) > MateThreshold && depth >= Inf - std::abs(score)) break;
        }

        m_State.CheckDeadline();
    } while (!m_State.IsCancelled() && depth < MaxDepth);

    return deepestScore;
}

#pragma region Engine

static constexpr inline const int OnlyMoveMinDepth = 8;

static constexpr inline const int OnlyMoveMargin = 150;
static constexpr inline const int SacrificeMargin = 50;
static constexpr inline const int FreeMaterialMargin = 300;
// the quick look for a reply once the book runs out
static constexpr inline const int ReplyDepth = 8;
static constexpr inline const int ReplyTimeMs = 50;

// settings and everything that lives between searches
struct Engine::Impl {
    // settings, any thread can change them, a search reads them at start
    std::atomic<unsigned int> Threads{1u};
    std::atomic<unsigned int> MultiPV{1u};
    std::atomic<unsigned int> HashSizeMb;
    std::atomic<bool> CatchAll{false};
    std::atomic<PieceColor> EngineColor{PieceColor::White};
    std::atomic<int> MoveOverhead{DefaultMoveOverhead};
    std::atomic<int> MinimumThinkingTime{DefaultMinimumThinkingTime};
    std::atomic<int> PonderFactor{DefaultPonderFactor};

    // waits for the next search start, can't run mid search
    std::atomic<bool> ClearRequested{false};
    std::atomic<bool> ForgetRequested{false};

    std::mutex CallbackMutex;
    std::function<void(const SearchInfo&)> OnInfo;

    // score of the last real move and the position it was for
    std::atomic<int> LastScore{0};
    std::atomic<uint64_t> LastRoot{0};
    std::atomic<float> LastTimeReduction{1.f};

    // mate announced by the last move, in moves (0 = none), and the position it was for.
    // each move after it has to get closer, so a won game can't be shuffled away
    std::atomic<int> MateDue{0};
    std::atomic<uint64_t> MateRoot{0};

    // below: owned by the search holding the mutex
    std::mutex SearchMutex;
    TranspositionTable TT;
    std::unique_ptr<ThreadData> MainData = std::make_unique<ThreadData>();
    std::vector<std::unique_ptr<ThreadData>> HelperData;
    unsigned int AppliedHashMb;

    explicit Impl(unsigned int hashSizeMb) : HashSizeMb(hashSizeMb), AppliedHashMb(hashSizeMb) {
        TT.SetSize(hashSizeMb);
        MainData->PawnTT.SetSize(PawnTableSize(hashSizeMb));
    }

    [[nodiscard]]
    static unsigned int PawnTableSize(unsigned int hashSizeMb) noexcept {
        return std::max(1u, hashSizeMb / 64u);
    }

    void applyPendingChanges() {
        const unsigned int wanted = HashSizeMb.load();

        if (wanted != AppliedHashMb) {
            TT.SetSize(wanted);
            MainData->PawnTT.SetSize(PawnTableSize(wanted));
            HelperData.clear();

            AppliedHashMb = wanted;
            ClearRequested = false;
        }

        if (ClearRequested.exchange(false)) {
            TT.Clear();
            MainData->PawnTT.Clear();
        }

        if (ForgetRequested.exchange(false)) {
            LastRoot = 0;
            MateDue = 0;
            TT.Clear();
            MainData->PawnTT.Clear();
            MainData->Forget();
            HelperData.clear();
        }
    }

    [[nodiscard]]
    SearchState makeState(const Game& game) {
        return SearchState(
            TT, game.GetHistory(), EngineColor.load(), CatchAll.load()
        );
    }

    [[nodiscard]]
    TimeSettings timeSettings() const noexcept {
        return TimeSettings{MoveOverhead.load(), MinimumThinkingTime.load()};
    }

    static void SetDeadline(SearchState& state, std::chrono::steady_clock::time_point from, int thinkTimeMs) {
        state.Deadline = from + std::chrono::milliseconds(thinkTimeMs);
    }

    [[nodiscard]]
    Move replyTo(const Game& game, Move best, Move found) const {
        Game next = game;
        next.DoMove(best);

        if (next.GetOutcome() != Outcome::Ongoing) return Move();

        const std::vector<Move> legal = next.GetBoard().GetLegalMoves();
        Move reply;

        // the reply the search saw, else whatever the table has
        if (std::find(legal.begin(), legal.end(), found) != legal.end()) {
            reply = found;
        } else if (TranspositionTable::Entry entry; TT.Peek(next.GetBoard().GetHash(), entry)) {
            for (const Move move : legal) {
                if (move.StartingSquare != entry.BestMove.StartingSquare || move.TargetSquare != entry.BestMove.TargetSquare) continue;
                if (IsPromotion(move.Flag) && PromotionPiece(move.Flag) != PromotionPiece(entry.BestMove.Flag)) continue;

                reply = move;
                break;
            }
        }

        if (!reply) return Move();

        // nothing to ponder if the reply ends the game
        next.DoMove(reply);

        return next.GetOutcome() == Outcome::Ongoing ? reply : Move();
    }

    void beginSearch(const Game& game) {
        MainData->BeginSearch(game.GetBoard());
        TT.NewSearch();
    }

    // past the end of the book there is still a reply to ponder on, found with a quick look
    [[nodiscard]]
    Move predictReply(const Game& game, Move best);

    [[nodiscard]]
    SearchResult search(
        const Game& game, bool timed, TimeBudget budget, bool useOpeningBook, std::stop_token stop,
        PonderControl* ponder = nullptr, bool analysis = false, uint64_t nodeLimit = 0, unsigned int lines = 1u
    );
};

// starts the helper threads, stops and joins them when destroyed
class HelperPool {
private:
    SearchState& m_State;

    std::vector<std::unique_ptr<Worker>> m_Workers;
    std::vector<std::thread> m_Threads;

public:
    HelperPool(
        SearchState& state, const Board& root, std::vector<std::unique_ptr<ThreadData>>& data,
        unsigned int threads, unsigned int pawnTableMb
    ) : m_State(state) {
        const unsigned int count = std::clamp(threads, 1u, 128u) - 1u;

        while (data.size() < count) {
            data.push_back(std::make_unique<ThreadData>());
            data.back()->PawnTT.SetSize(pawnTableMb);
        }

        for (unsigned int i = 0u; i < count; ++i) {
            data[i]->BeginSearch(root);

            m_Workers.push_back(std::make_unique<Worker>(state, *data[i], false));
        }

        for (unsigned int i = 0u; i < count; ++i) {
            m_Threads.emplace_back([worker = m_Workers[i].get(), &root, id = static_cast<int>(i) + 1]() {
                worker->RunHelper(root, id);
            });
        }
    }

    ~HelperPool() {
        m_State.Cancel();

        for (std::thread& thread : m_Threads) thread.join();
    }

    HelperPool(const HelperPool&) = delete;
    HelperPool& operator=(const HelperPool&) = delete;

    [[nodiscard]]
    uint64_t GetNodes() const noexcept {
        uint64_t nodes = 0ull;
        for (const auto& worker : m_Workers) nodes += worker->GetNodes();
        return nodes;
    }

    [[nodiscard]]
    int GetSelDepth() const noexcept {
        int selDepth = 0;
        for (const auto& worker : m_Workers) selDepth = std::max(selDepth, worker->GetSelDepth());
        return selDepth;
    }
};

[[nodiscard]]
static std::optional<int> MateDistance(int score) noexcept {
    if (score > MateThreshold) return (Inf - score) / 2 + 1;
    if (score < -MateThreshold) return -((Inf + score) / 2);

    return std::nullopt;
}

[[nodiscard]]
static float CentripawnToUniform(int value) noexcept {
    return std::clamp(1.f / (1.f + std::exp(-value * ConfidenceScale)), 0.f, 1.f); // sigmoid
}

Move Engine::Impl::predictReply(const Game& game, Move best) {
    std::lock_guard lock(SearchMutex);

    applyPendingChanges();

    // the table may know already
    if (const Move known = replyTo(game, best, Move())) return known;

    Game next = game;
    next.DoMove(best);

    if (next.GetOutcome() != Outcome::Ongoing) return Move();

    SearchState state = makeState(next);
    SetDeadline(state, std::chrono::steady_clock::now(), ReplyTimeMs);

    beginSearch(next);

    Worker worker(state, *MainData, true);

    UninitArray<Move, MaxLegalMoves> moves;
    const unsigned int count = worker.OrderedRootMoves(next.GetBoard(), moves);

    Move reply = count ? moves[0] : Move();
    int score = -Inf;

    for (int depth = 1; depth <= ReplyDepth && count > 1u; ++depth) {
        if (!worker.SearchDepth(next.GetBoard(), moves, count, depth, reply, score)) break;
    }

    if (!reply) return Move();

    next.DoMove(reply);

    return next.GetOutcome() == Outcome::Ongoing ? reply : Move();
}

SearchResult Engine::Impl::search(
    const Game& game, bool timed, TimeBudget budget, bool useOpeningBook, std::stop_token stop,
    PonderControl* ponder, bool analysis, uint64_t nodeLimit, unsigned int lines
) {
    // budget.Soft is the depth limit when not timed
    const int limit = budget.Soft;
    const auto requestStart = std::chrono::steady_clock::now();

    const Board& root = game.GetBoard();

    std::function<void(const SearchInfo&)> onInfo;

    {
        std::lock_guard lock(CallbackMutex);
        onInfo = OnInfo;
    }

    // book first
    if (useOpeningBook && game.GetHistory().size() <= Book::MaxLinePly() + 1u) {
        Move bookMove;

        if (Book::Probe(root, bookMove)) {
            if (onInfo) {
                onInfo(SearchInfo{
                    .Nodes = 1ull,
                    .TimeMs = 1,
                    .Mate = std::nullopt,
                    .Depth = 1,
                    .SelDepth = 1,
                    .Score = 0,
                    .BestMove = bookMove
                });
            }

            // book reply to ponder on
            Game next = game;
            next.DoMove(bookMove);

            Move reply;

            if (next.GetOutcome() != Outcome::Ongoing || !Book::Probe(next.GetBoard(), reply)) reply = predictReply(game, bookMove);

            return {bookMove, reply};
        }
    }

    // one search at a time, others wait here
    std::lock_guard lock(SearchMutex);

    applyPendingChanges();

    SearchState state = makeState(game);
    state.NodeLimit = nodeLimit;
    if (timed && !ponder) SetDeadline(state, requestStart, std::max(budget.Soft, budget.Hard));

    MoveTimer timer(budget, requestStart, ponder != nullptr);

    if (timed) state.Timer = &timer;

    // a depth limited ponder has nothing to time
    if (timed) state.Ponder = ponder;
    state.PonderFactor = PonderFactor.load();
    state.Stop = stop;

    // stop requested earlier is seen immediately
    std::stop_callback cancelOnStop(stop, [&state]() { state.Cancel(); });

    beginSearch(game);

    Worker main(state, *MainData, true);

    UninitArray<Move, MaxLegalMoves> rootMoves;
    const unsigned int numMoves = main.OrderedRootMoves(root, rootMoves);

    const auto searchStart = std::chrono::steady_clock::now();

    HelperPool* helperPool = nullptr;

    const auto report = [&](int depth, int score, Move move, unsigned int line = 1u) {
        if (!onInfo) return;

        const int64_t elapsedMs = std::max<int64_t>(
            1, std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - searchStart - state.PausedFor).count()
        );

        onInfo(SearchInfo{
            .Nodes = main.GetNodes() + (helperPool ? helperPool->GetNodes() : 0ull),
            .TimeMs = elapsedMs,
            .Mate = MateDistance(score),
            .Depth = depth,
            .SelDepth = std::max(main.GetSelDepth(), helperPool ? helperPool->GetSelDepth() : 0),
            .Score = score,
            .BestMove = move,
            .Line = line
        });
        };

    // infinite search ends only when told
    const bool infinite = timed && limit == std::numeric_limits<int>::max();

    // only one move, the shallow search is just for the gui's score.
    // analysis and infinite searches want the real score, and infinite may not answer early
    if (numMoves == 0u || (numMoves == 1u && !infinite && !analysis)) {
        if (numMoves == 0u) return {};

        Move onlyMove = rootMoves[0];
        int onlyScore = 0;

        if (!main.SearchDepth(root, rootMoves, 1u, 1, onlyMove, onlyScore)) onlyScore = 0;

        report(1, onlyScore, rootMoves[0]);

        // a forced move on the way to mate still counts toward it
        if (!ponder && MateDue > 1) --MateDue;

        return {onlyMove, replyTo(game, onlyMove, main.GetReply())};
    }

    Move bestMove = rootMoves[0];
    int bestScore = -Inf;

    HelperPool helpers(state, root, HelperData, Threads.load(), MainData->PawnTT.GetSize());
    helperPool = &helpers;

    const int maxDepth = timed ? MaxDepth : limit;

    // known tt mate gets verified directly, not searched from depth 1
    int firstDepth = 1;
    int knownMate = 0;

    if (TranspositionTable::Entry known; TT.Peek(root.GetHash(), known)) {
        if (known.NodeFlag != TranspositionTable::Flag::UpperBound && known.Score > MateThreshold) {
            firstDepth = std::clamp(Inf - known.Score, 1, std::max(1, maxDepth));
            knownMate = known.Score;
        }
    }

    // last iteration's mate score, what a verified mate must match
    int lastMate = knownMate;

    // only if our previous move in this very game was searched
    std::optional<int> lastMoveScore;

    float lastTimeReduction = 1.f;

    if (const auto history = game.GetHistory(); history.size() >= 3u && history[history.size() - 3u] == LastRoot.load()) {
        lastMoveScore = LastScore.load();
        lastTimeReduction = LastTimeReduction.load();
    }

    timer.Limit().SetLastMove(lastMoveScore, lastTimeReduction);

    // hard limit above target: target stretches / shrinks with what the search finds.
    // a function: a ponder hit brings its own budget
    const auto adaptive = [&]() { return timed && !infinite && timer.Budget().Hard > timer.Budget().Soft; };

    // the "is there any other good move" test, kept while the best move stays the same
    Move testedMove;
    bool onlyGoodMove = false;
    int stableIterations = 0;

    const int recaptureSquare = game.GetRecaptureSquare();

    const auto takesBack = [recaptureSquare](Move move) {
        return move.TargetSquare == recaptureSquare && (HasFlag(move.Flag, MoveFlag::Capture) || HasFlag(move.Flag, MoveFlag::EnPassant));
        };

    int recaptures = 0;

    for (unsigned int i = 0u; i < numMoves; ++i) {
        if (takesBack(rootMoves[i])) ++recaptures;
    }

    // lines after the first: each has its own move and score, for its aspiration window
    lines = std::min(std::max(lines, MultiPV.load()), numMoves);
    std::vector<std::pair<Move, int>> extra;
    for (unsigned int k = 1u; k < lines; ++k) extra.emplace_back(rootMoves[k], -Inf);

    // longest mate that may be played without looking further. the same position again
    // keeps the mate it had, a later one needs a shorter mate
    const int mateDue = MateDue.load();
    const int mateAllowed = !mateDue ? MaxDepth : root.GetHash() == MateRoot.load() ? mateDue : mateDue - 1;

    // analysis wants the shortest mate, a move only needs one that makes progress
    const bool quickMate = !analysis && !infinite && lines == 1u;

    // iterative deepening
    for (int depth = firstDepth; depth <= maxDepth && !state.IsCancelled(); ++depth) {
        state.CheckDeadline();

        if (!main.SearchDepth(root, rootMoves, numMoves, depth, bestMove, bestScore)) break;

        // root info kept for the next search
        TT.Store(root.GetHash(), depth, bestScore, TranspositionTable::Flag::Exact, bestMove, NoEval, true);

        report(depth, bestScore, bestMove);

        // line k + 1 is the best of the moves not taken by the lines above, which sit in front.
        // same table and history, so most of the tree is already known
        for (unsigned int k = 1u; k < lines && !state.IsCancelled(); ++k) {
            auto& [move, score] = extra[k - 1u];
            move = rootMoves[k];

            if (!main.SearchLine(root, rootMoves + k, numMoves - k, depth, move, score)) break;

            report(depth, score, move, k + 1u);
        }

        MoveTraits traits;

        // how hard is this move, for time management
        if (adaptive()) {
            const float rootEffort = main.GetRootEffort();
            const int bestMoveChanges = main.TakeBestMoveChanges();

            // the traits below only shape fixed think times
            if (!(testedMove == bestMove)) onlyGoodMove = false;

            // worth testing once the move has settled, and early enough to still save time
            const bool winsMaterial = main.Wins(root, bestMove, FreeMaterialMargin);

            bool worthIt = !timer.Budget().Clock && !(testedMove == bestMove) && depth >= OnlyMoveMinDepth && stableIterations >= 2 &&
                std::abs(bestScore) < MateThreshold && !winsMaterial;

            if (worthIt && !timer.Pondering()) worthIt = timer.Elapsed() >= timer.Budget().Soft / 5;

            if (worthIt) {
                onlyGoodMove = main.OthersBelow(root, rootMoves, numMoves, bestMove, depth / 2 + 1, bestScore - OnlyMoveMargin);
                if (state.IsCancelled()) break;
                testedMove = bestMove;
            }

            traits.WinsMaterial = winsMaterial;
            traits.LegalMoves = static_cast<int>(numMoves);
            traits.Recapture = takesBack(bestMove) && main.Wins(root, bestMove, 0);
            traits.OnlyRecapture = traits.Recapture && recaptures == 1;
            traits.Sacrifice = !main.Wins(root, bestMove, -SacrificeMargin);
            traits.OnlyGoodMove = onlyGoodMove;

            // observed while pondering too, so a hit can judge right away
            timer.Limit().Observe({timer.Elapsed(), depth, bestScore, rootEffort, bestMoveChanges, bestMove, traits});
            stableIterations = timer.Limit().StableIterations();

            // never true while pondering
            if (timer.ShouldStop()) break;
        }

        // already winning by force and closer than before: no need to hunt for a shorter one
        if (quickMate && bestScore > MateThreshold && *MateDistance(bestScore) <= mateAllowed) break;

        // fully searched mate that held can't improve
        if (!infinite && bestScore > MateThreshold && depth >= Inf - bestScore) {
            if (Inf - bestScore <= 1 || bestScore == lastMate) break;
        }

        lastMate = bestScore > MateThreshold ? bestScore : 0;
    }

    if (quickMate && bestScore > -Inf) {
        const bool mating = bestScore > MateThreshold;
        const int found = mating ? *MateDistance(bestScore) : 0;

        int due = 0;

        if (mating && found <= mateAllowed) {
            due = found;
        } else if (mating || bestScore >= StillWinning) {
            // a longer mate, or one out of sight for a move, doesn't move the deadline back
            due = mateDue ? std::max(1, mateDue - 1) : 0;
        }

        if (ponder) {
            ponder->m_MateDue = due;
            ponder->m_MateRoot = root.GetHash();
        } else {
            MateDue = due;
            MateRoot = root.GetHash();
        }
    }

    // the next move notices if the score drops from this
    if (adaptive() && bestScore > -Inf) {
        if (ponder) {
            // counts only if it gets hit, see Engine::ponder
            ponder->m_Score = bestScore;
            ponder->m_TimeReduction = timer.Limit().TimeReduction();
        } else {
            LastScore = bestScore;
            LastRoot = root.GetHash();
            LastTimeReduction = timer.Limit().TimeReduction();
        }
    }

    return {bestMove, replyTo(game, bestMove, main.GetReply())};
}

#pragma region Engine Interface

Engine::Engine(unsigned int hashSizeMb) : m_Impl(std::make_unique<Impl>(hashSizeMb)) {}

Engine::~Engine() = default;

void Engine::SetThreads(unsigned int threads) {
    m_Impl->Threads = std::clamp(threads, 1u, 128u);
}

void Engine::SetMultiPV(unsigned int lines) {
    m_Impl->MultiPV = std::clamp(lines, 1u, static_cast<unsigned int>(MaxLegalMoves));
}

void Engine::SetHashSize(unsigned int sizeMb) {
    m_Impl->HashSizeMb = sizeMb;
}

void Engine::SetCatchAll(bool value) {
    if (m_Impl->CatchAll.exchange(value) != value) m_Impl->ClearRequested = true;
}

void Engine::SetEngineColor(PieceColor color) {
    if (m_Impl->EngineColor.exchange(color) != color && m_Impl->CatchAll) m_Impl->ClearRequested = true;
}

void Engine::SetMoveOverhead(int ms) {
    m_Impl->MoveOverhead = std::max(0, ms);
}

void Engine::SetPonderFactor(int factor) {
    m_Impl->PonderFactor = std::clamp(factor, 0, MaxPonderFactor);
}

void Engine::SetMinimumThinkingTime(int ms) {
    m_Impl->MinimumThinkingTime = std::max(0, ms);
}

void Engine::NewGame() {
    m_Impl->ForgetRequested = true;
}

void Engine::ClearHash() {
    m_Impl->ClearRequested = true;
}

void Engine::Prepare() {
    std::unique_lock lock(m_Impl->SearchMutex, std::try_to_lock);

    if (lock.owns_lock()) m_Impl->applyPendingChanges();
}

unsigned int Engine::GetThreads() const noexcept {
    return m_Impl->Threads;
}

unsigned int Engine::GetMultiPV() const noexcept {
    return m_Impl->MultiPV;
}

unsigned int Engine::GetHashSize() const noexcept {
    return m_Impl->HashSizeMb;
}

bool Engine::GetCatchAll() const noexcept {
    return m_Impl->CatchAll;
}

int Engine::GetMoveOverhead() const noexcept {
    return m_Impl->MoveOverhead;
}

int Engine::GetPonderFactor() const noexcept {
    return m_Impl->PonderFactor;
}

int Engine::GetMinimumThinkingTime() const noexcept {
    return m_Impl->MinimumThinkingTime;
}

void Engine::SetInfoCallback(std::function<void(const SearchInfo&)> callback) {
    std::lock_guard lock(m_Impl->CallbackMutex);
    m_Impl->OnInfo = std::move(callback);
}

SearchResult Engine::FindBestMoveByFixedTime(const Game& game, int thinkTimeMs, bool useOpeningBook, std::stop_token stop) {
    const SearchResult result = m_Impl->search(game, true, {thinkTimeMs, thinkTimeMs}, useOpeningBook, stop);

    // an infinite search that ran out of depth still answers only when told
    if (thinkTimeMs == std::numeric_limits<int>::max() && stop.stop_possible()) {
        std::mutex mutex;
        std::condition_variable_any never;
        std::unique_lock lock(mutex);
        never.wait(lock, stop, []() { return false; });
    }

    return result;
}

SearchResult Engine::FindBestMoveByNodes(const Game& game, uint64_t nodes, bool useOpeningBook, std::stop_token stop) {
    return m_Impl->search(game, false, {MaxDepth, MaxDepth}, useOpeningBook, stop, nullptr, false, nodes);
}

SearchResult Engine::FindBestMoveByClock(const Game& game, const TimeControl& timeControl, bool useOpeningBook, std::stop_token stop) {
    const TimeBudget budget = TimeManager::FromClock(game.GetBoard(), timeControl, m_Impl->timeSettings());

    return m_Impl->search(game, true, budget, useOpeningBook, stop);
}

SearchResult Engine::FindBestMoveByBaseTime(const Game& game, int baseTimeMs, bool useOpeningBook, std::stop_token stop) {
    const TimeBudget budget = TimeManager::FromThinkTime(game.GetBoard(), baseTimeMs, m_Impl->timeSettings());

    return m_Impl->search(game, true, budget, useOpeningBook, stop);
}

SearchResult Engine::FindBestMoveByDepth(const Game& game, int depth, bool useOpeningBook, std::stop_token stop) {
    return m_Impl->search(game, false, {depth, depth}, useOpeningBook, stop);
}

void PonderControl::hit(std::optional<TimeBudget> budget) noexcept {
    {
        std::lock_guard lock(m_Mutex);

        if (m_Hit) return;

        m_Budget = budget;
        m_HitTime = std::chrono::steady_clock::now();
        m_Hit.store(true, std::memory_order_release);
    }

    m_Changed.notify_all();
}

void PonderControl::waitForHit(std::stop_token stop) {
    std::unique_lock lock(m_Mutex);
    m_Changed.wait(lock, stop, [this]() { return m_Hit.load(); });
}

SearchResult Engine::ponder(const Game& game, PonderControl& control, bool timed, TimeBudget budget, bool useOpeningBook, std::stop_token stop) {
    const SearchResult result = m_Impl->search(game, timed, budget, useOpeningBook, stop, &control);

    // finished early (book, only move, mate, depth), hold the move until asked
    control.waitForHit(stop);

    // a ponder only counts once it is hit
    if (control.m_Hit && control.m_MateDue) {
        m_Impl->MateDue = *control.m_MateDue;
        m_Impl->MateRoot = control.m_MateRoot;
    }

    if (control.m_Hit && control.m_Score) {
        m_Impl->LastScore = *control.m_Score;
        m_Impl->LastTimeReduction = control.m_TimeReduction;
        m_Impl->LastRoot = game.GetBoard().GetHash();
    }

    return result;
}

SearchResult Engine::PonderByClock(const Game& game, PonderControl& control, const TimeControl& timeControl, bool useOpeningBook, std::stop_token stop) {
    const TimeBudget budget = TimeManager::FromClock(game.GetBoard(), timeControl, m_Impl->timeSettings());

    return ponder(game, control, true, budget, useOpeningBook, stop);
}

SearchResult Engine::PonderByBaseTime(const Game& game, PonderControl& control, int baseTimeMs, bool useOpeningBook, std::stop_token stop) {
    const TimeBudget budget = TimeManager::FromThinkTime(game.GetBoard(), baseTimeMs, m_Impl->timeSettings());

    return ponder(game, control, true, budget, useOpeningBook, stop);
}

SearchResult Engine::PonderByDepth(const Game& game, PonderControl& control, int depth, bool useOpeningBook, std::stop_token stop) {
    return ponder(game, control, false, {depth, depth}, useOpeningBook, stop);
}

void Engine::PonderHitByClock(PonderControl& control, const Game& game, const TimeControl& timeControl) const {
    control.hit(TimeManager::FromClock(game.GetBoard(), timeControl, m_Impl->timeSettings()));
}

void Engine::PonderHitByBaseTime(PonderControl& control, const Game& game, int baseTimeMs) const {
    control.hit(TimeManager::FromThinkTime(game.GetBoard(), baseTimeMs, m_Impl->timeSettings()));
}

void Engine::PonderHitByDepth(PonderControl& control) const {
    control.hit(std::nullopt);
}

Evaluation Engine::ToEvaluation(const SearchInfo& info, PieceColor sideToMove) noexcept {
    const bool white = sideToMove == PieceColor::White;
    const int score = white ? info.Score : -info.Score;

    std::optional<int> mate = info.Mate;
    if (mate && !white) mate = -*mate;

    return Evaluation{.Score = score, .Mate = mate, .Confidence = CentripawnToUniform(score)};
}

void Engine::AnalyseByDepth(const Game& game, int depth, std::stop_token stop, unsigned int lines) {
    (void)m_Impl->search(game, false, {depth, depth}, false, stop, nullptr, true, 0, lines);
}

Evaluation Engine::Evaluate(const Game& game, int thinkTimeMs, std::stop_token stop) {
    const Board& root = game.GetBoard();

    // analysis for the eval bar, not for choosing a move
    std::lock_guard lock(m_Impl->SearchMutex);

    m_Impl->applyPendingChanges();

    SearchState state = m_Impl->makeState(game);
    Impl::SetDeadline(state, std::chrono::steady_clock::now(), thinkTimeMs);

    std::stop_callback cancelOnStop(stop, [&state]() { state.Cancel(); });

    m_Impl->beginSearch(game);

    Worker worker(state, *m_Impl->MainData, true);
    const int score = worker.DeepenUntilCancelled(root);

    const bool white = root.GetSideToMove() == PieceColor::White;
    const int whiteScore = white ? score : -score;

    // negamax counted the root as ply 1
    const int rootScore = score > MateThreshold ? score + 1 : score < -MateThreshold ? score - 1 : score;

    // distance is from the side to move, flipped for white's pov
    std::optional<int> mate = MateDistance(rootScore);
    if (mate && !white) mate = -*mate;

    return Evaluation{.Score = whiteScore, .Mate = mate, .Confidence = CentripawnToUniform(whiteScore)};
}
