#include "Chess/Search.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

#include "Chess/Book.hpp"
#include "Chess/Eval.hpp"
#include "Chess/MoveGen.hpp"
#include "Chess/Tables.hpp"

using namespace Chess;
using namespace Chess::Tables::Search;

#pragma region Transposition Table

namespace {
    class TranspositionTable {
    public:
        enum class Flag : uint8_t {
            Exact,
            LowerBound,
            UpperBound
        };

        struct Entry {
            int32_t Score{0};
            int8_t Depth{-1};
            Flag NodeFlag{Flag::Exact};
            uint8_t Age{0};
            uint8_t BestFrom{NullPos};
            uint8_t BestTo{NullPos};
        };

    private:
        // the key is stored xored with the data, so a half written slot from another thread never matches
        struct alignas(16) Slot {
            std::atomic<uint64_t> Check{0};
            std::atomic<uint64_t> Data{0};
        };

        std::unique_ptr<Slot[]> m_Slots;
        std::size_t m_Count{0};
        uint8_t m_Age{0};

        [[nodiscard]]
        static constexpr uint64_t Pack(const Entry& e) noexcept {
            return static_cast<uint64_t>(static_cast<uint32_t>(e.Score)) |
                (static_cast<uint64_t>(e.BestFrom) << 32) |
                (static_cast<uint64_t>(e.BestTo) << 40) |
                (static_cast<uint64_t>(static_cast<uint8_t>(e.Depth)) << 48) |
                (static_cast<uint64_t>(static_cast<uint8_t>(e.NodeFlag) & 3u) << 56) |
                (static_cast<uint64_t>(e.Age & 63u) << 58);
        }

        [[nodiscard]]
        static constexpr Entry Unpack(uint64_t d) noexcept {
            Entry e;
            e.Score = static_cast<int32_t>(static_cast<uint32_t>(d & 0xFFFFFFFFull));
            e.BestFrom = static_cast<uint8_t>((d >> 32) & 0xFF);
            e.BestTo = static_cast<uint8_t>((d >> 40) & 0xFF);
            e.Depth = static_cast<int8_t>((d >> 48) & 0xFF);
            e.NodeFlag = static_cast<Flag>((d >> 56) & 3u);
            e.Age = static_cast<uint8_t>((d >> 58) & 63u);
            return e;
        }

    public:
        void Clear() {
            for (std::size_t i = 0; i < m_Count; ++i) {
                m_Slots[i].Check.store(0, std::memory_order_relaxed);
                m_Slots[i].Data.store(0, std::memory_order_relaxed);
            }
        }

        // called once per new search so that entries from earlier searches can be replaced
        void NewSearch() noexcept {
            m_Age = static_cast<uint8_t>((m_Age + 1) & 63u);
        }

        inline void Prefetch(uint64_t key) const noexcept {
            if (!m_Count) return;
            PrefetchAddress(&m_Slots[FastRange(key, m_Count)]);
        }

        bool Peek(uint64_t key, Entry& out) const noexcept {
            if (!m_Count) return false;

            const Slot& slot = m_Slots[FastRange(key, m_Count)];
            const uint64_t data = slot.Data.load(std::memory_order_relaxed);
            const uint64_t check = slot.Check.load(std::memory_order_relaxed);

            if ((check ^ data) != key) return false;

            out = Unpack(data);
            return true;
        }

        void Store(uint64_t key, int depth, int score, Flag flag, Move bestMove) {
            if (!m_Count) return;

            Slot& slot = m_Slots[FastRange(key, m_Count)];
            const Entry existing = Unpack(slot.Data.load(std::memory_order_relaxed));

            // replace if the slot is from an older search, or if the new result is at least as deep
            if (existing.Age != m_Age || existing.Depth <= depth) {
                Entry e;
                e.Score = score;
                e.Depth = static_cast<int8_t>(depth);
                e.NodeFlag = flag;
                e.Age = m_Age;
                e.BestFrom = bestMove.StartingSquare;
                e.BestTo = bestMove.TargetSquare;

                const uint64_t data = Pack(e);
                slot.Data.store(data, std::memory_order_relaxed);
                slot.Check.store(key ^ data, std::memory_order_relaxed);
            }
        }

        void SetSize(unsigned int sizeMb) {
            m_Count = std::max<std::size_t>(1, (static_cast<std::size_t>(sizeMb) * 1024 * 1024) / sizeof(Slot));
            m_Slots.reset(new Slot[m_Count]);
        }
    };
}

#pragma region Search State

namespace {
    constexpr int ContKeys = 12 * Ranks * Files;

    struct ScoredMove {
        Chess::Move Move;
        int Score;
    };

    // reduction by depth and move number, filled once by Engine::Init
    int Reduction[MaxPly][MaxMoves];

    struct ThreadData {
        int32_t HistoryTable[2 * Ranks * Files * Ranks * Files]{};
        uint64_t PositionHistory[MaxPly]{};
        Move KillerMoves[MaxPly][2];
        Move ExcludedMove[MaxPly];
        Eval::PawnTable PawnTT;

        // store older evaluations to see if position is improving or not
        int StaticEval[MaxPly];
        int ContKey[MaxPly];
        // if a position came from a null move, it can't do a null move again
        bool SkipNull[MaxPly];
        // how well a move followed another
        std::unique_ptr<int16_t[]> ContHist = std::make_unique<int16_t[]>(static_cast<std::size_t>(ContKeys) * ContKeys);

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
        }

        // history fades with every search
        void BeginSearch(uint64_t rootHash) {
            for (int32_t& h : HistoryTable) h /= 2;

            int16_t* ch = ContHist.get();
            const std::size_t n = static_cast<std::size_t>(ContKeys) * ContKeys;
            for (std::size_t i = 0; i < n; ++i) ch[i] = static_cast<int16_t>(ch[i] / 2);

            for (auto& killers : KillerMoves) killers[0] = killers[1] = Move();
            for (Move& move : ExcludedMove) move = Move();

            std::memset(PositionHistory, 0, sizeof(PositionHistory));

            resetStacks();

            PositionHistory[0] = rootHash;
        }
    };

    struct SearchState {
        SearchState(
            TranspositionTable& tt, std::span<const uint64_t> gameHistory,
            PieceColor rootSide, PieceColor engineColor, bool catchAll, int contempt
        ) : TT(tt), GameHistory(gameHistory), RootSide(rootSide), EngineColor(engineColor), CatchAll(catchAll), Contempt(contempt) {}

        TranspositionTable& TT;

        // hashes of the game so far, for repetitions
        std::span<const uint64_t> GameHistory;

        PieceColor RootSide;
        PieceColor EngineColor;
        bool CatchAll;
        int Contempt;

        bool HasDeadline{false};
        std::chrono::steady_clock::time_point Deadline;

        std::atomic<bool> Cancelled{false};

        [[nodiscard]]
        inline bool IsCancelled() const noexcept {
            return Cancelled.load(std::memory_order_relaxed);
        }

        void Cancel() noexcept {
            Cancelled.store(true, std::memory_order_relaxed);
        }

        void CheckDeadline() noexcept {
            if (HasDeadline && std::chrono::steady_clock::now() >= Deadline) Cancel();
        }
    };

    [[nodiscard]]
    constexpr inline int HistoryIndex(PieceColor color, int from, int to) noexcept {
        return (static_cast<int>(color) * (Ranks * Files) + from) * (Ranks * Files) + to;
    }

    [[nodiscard]]
    inline int ContinuationKey(Piece piece, int to) noexcept {
        return PieceIndex(piece.Type, piece.Color) * (Ranks * Files) + to;
    }

    [[nodiscard]]
    inline int DepthReduction(int depth, int moveNumber) noexcept {
        return Reduction[std::min(depth, MaxPly - 1)][std::min(moveNumber, MaxMoves - 1)];
    }

    inline void PickBestMove(ScoredMove* moves, unsigned int count, unsigned int start) noexcept {
        unsigned int best = start;

        for (unsigned int j = start + 1u; j < count; ++j) {
            if (moves[j].Score > moves[best].Score) best = j;
        }

        if (best != start) std::swap(moves[start], moves[best]);
    }
}

void Engine::Init() {
    for (int p = 1; p < MaxPly; ++p) {
        for (int m = 1; m < MaxMoves; ++m) {
            Reduction[p][m] = std::max(0, int(0.5f + std::log(p) * std::log(m) * 0.5f));
        }
    }
}

#pragma region Worker

namespace {
    class Worker {
    private:
        SearchState& m_State;
        ThreadData& m_Data;
        const bool m_IsMain;

        // nodes that THIS thread visited separately
        std::atomic<uint64_t> m_Nodes{0};
        std::atomic<int> m_SelDepth{0};

        inline void countNode(int ply) noexcept {
            const uint64_t nodes = m_Nodes.load(std::memory_order_relaxed) + 1;
            m_Nodes.store(nodes, std::memory_order_relaxed);

            if (ply > m_SelDepth.load(std::memory_order_relaxed)) m_SelDepth.store(ply, std::memory_order_relaxed);
            if (m_IsMain && (nodes & 2047u) == 0u) m_State.CheckDeadline();
        }

    #pragma region History

        inline void updateHistory(PieceColor color, int from, int to, int bonus) noexcept {
            int32_t& h = m_Data.HistoryTable[HistoryIndex(color, from, to)];
            h += bonus - h * std::abs(bonus) / MaxHistory;
        }

        inline void updateContHistory(int prevKey, int key, int bonus) noexcept {
            if (prevKey < 0) return;

            int16_t& h = m_Data.ContHist[static_cast<std::size_t>(prevKey) * ContKeys + key];
            h = static_cast<int16_t>(h + bonus - h * std::abs(bonus) / MaxHistory);
        }

        [[nodiscard]]
        inline int contHistoryScore(int prevKey, int key) const noexcept {
            if (prevKey < 0) return 0;
            return m_Data.ContHist[static_cast<std::size_t>(prevKey) * ContKeys + key];
        }

    #pragma region Rules

        // draw by repetitions is by 3 matches. But 2 are used here
        // for earlier pruning of repetitive positions
        [[nodiscard]]
            bool isRepetition(const Board& b, int ply) const noexcept {
            for (int i = ply - 2; i >= 0; i -= 2) {
                if (m_Data.PositionHistory[i] == b.GetHash()) return true;
            }

            return b.IsThreefoldRepetition(m_State.GameHistory);
        }

    #pragma region Move Ranking

        [[nodiscard]]
            int see(const Board& b, Move move) const;

        [[nodiscard]]
        int scoreMove(const Board& b, Move move) const noexcept;

    #pragma region Search

        [[nodiscard]]
            int quiescence(const Board& b, int alpha, int beta, int ply);

        [[nodiscard]]
        int negamax(const Board& b, int depth, int alpha, int beta, int ply = 1, int ext = 0);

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
        unsigned int OrderedRootMoves(const Board& root, Move* out) const;

        [[nodiscard]]
        bool SearchDepth(
            const Board& root, Move* moves, unsigned int numMoves, int depth,
            Move& bestMove, int& bestScore
        ) {
            return searchRoot(root, moves, numMoves, depth, bestMove, bestScore, true);
        }

        void RunHelper(const Board& root, int helperId);

        [[nodiscard]]
        int DeepenUntilCancelled(const Board& root);
    };
}

#pragma region SEE

namespace {
    [[nodiscard]]
    uint64_t SeeAttackers(
        const Board& b, int pos, uint64_t knights, uint64_t diagSliders,
        uint64_t orthSliders, uint64_t kings, uint64_t occupancy
    ) noexcept {
        return occupancy & (
            // white pawns that attack `pos` stand where a *black* pawn on `pos` would attack
            (MoveGen::LUTs::PawnAttacks[1][pos] & b.GetPieceMask(0)) |
            // black pawns that attack `pos` stand where a *white* pawn on `pos` would attack
            (MoveGen::LUTs::PawnAttacks[0][pos] & b.GetPieceMask(6)) |
            // knights
            (MoveGen::LUTs::KnightAttacks[pos] & knights) |
            // bishops / queens
            (MoveGen::MagicBitboard::DiagonalAttacks(pos, occupancy) & diagSliders) |
            // rooks / queens
            (MoveGen::MagicBitboard::OrthogonalAttacks(pos, occupancy) & orthSliders) |
            // king
            (MoveGen::LUTs::KingAttacks[pos] & kings)
        );
    }
}

int Worker::see(const Board& b, Move move) const {
    if (!HasFlag(move.Flag, MoveFlag::Capture)) return 0;

    const bool isEnPassant = HasFlag(move.Flag, MoveFlag::EnPassant);

    const int toSq = move.TargetSquare;
    const int fromSq = move.StartingSquare;

    const PieceType capturedType = isEnPassant ? PieceType::Pawn : b.GetPieceAt(toSq).Type;

    int gain[32];
    int depth = 0;
    gain[0] = PieceValue[static_cast<int>(capturedType)];

    // full occupancy - attacker and en-passant victim
    uint64_t occ = b.GetOccupancyMap() & ~IndexToMask(fromSq);
    if (isEnPassant) occ &= ~IndexToMask(EnPassantVictim(move));

    const uint64_t bishopsMask = b.GetPieceMask(1) | b.GetPieceMask(7);
    const uint64_t knightsMask = b.GetPieceMask(2) | b.GetPieceMask(8);
    const uint64_t rooksMask = b.GetPieceMask(3) | b.GetPieceMask(9);
    const uint64_t queensMask = b.GetPieceMask(4) | b.GetPieceMask(10);
    const uint64_t kingsMask = b.GetPieceMask(5) | b.GetPieceMask(11);

    const uint64_t diagSliders = bishopsMask | queensMask;
    const uint64_t orthSliders = rooksMask | queensMask;

    static constexpr PieceType Order[] = {
        PieceType::Pawn, PieceType::Knight, PieceType::Bishop,
        PieceType::Rook, PieceType::Queen, PieceType::King
    };

    uint64_t attackers = SeeAttackers(b, toSq, knightsMask, diagSliders, orthSliders, kingsMask, occ);
    PieceType lastMoved = b.GetPieceAt(fromSq).Type;
    PieceColor side = InvertColor(b.GetPieceAt(fromSq).Color);

    while (true) {
        const int colorOff = side == PieceColor::Black ? 6 : 0;

        // find least valuable attacker for `side`
        uint64_t attacker = 0ull;
        PieceType attackerType = PieceType::None;

        for (const PieceType pt : Order) {
            if (uint64_t candidates = attackers & b.GetPieceMask(static_cast<int>(pt) + colorOff)) {
                attacker = candidates & ~(candidates - 1);
                attackerType = pt;

                break;
            }
        }

        if (!attacker) break;

        gain[depth + 1] = (lastMoved == PieceType::King ? SeeKingValue : PieceValue[static_cast<int>(lastMoved)]) - gain[depth];
        ++depth;

        // remove the attacker from occupancy
        occ &= ~attacker;
        lastMoved = attackerType;
        attackers = SeeAttackers(b, toSq, knightsMask, diagSliders, orthSliders, kingsMask, occ);

        side = InvertColor(side);
    }

    // rollback
    while (depth > 0) {
        gain[depth - 1] = -std::max(-gain[depth - 1], gain[depth]);
        --depth;
    }

    return gain[0];
}

#pragma region Move Ranking

int Worker::scoreMove(const Board& b, Move move) const noexcept {
    const bool isCapture = HasFlag(move.Flag, MoveFlag::Capture);

    // history is only meaningful for quiet moves, keep it out of capture / promotion ordering
    int score = (
        (isCapture || isPromotion(move.Flag)) ? 0
        : m_Data.HistoryTable[HistoryIndex(b.GetSideToMove(), move.StartingSquare, move.TargetSquare)]
    );

    // 1. promotions (highest priority)
    if (isPromotion(move.Flag)) {
        score += PieceValue[static_cast<int>(PromotionPiece(move.Flag))] * PromotionMult;
    }

    // 2. captures (most valuable victim - least valuable attacker)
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

    // 3. checks
    if (HasFlag(move.Flag, MoveFlag::Check)) {
        score += CheckBonus;
    }

    // 4. castling
    if (isCastle(move.Flag)) {
        score += CastleBonus;
    }

    return score;
}

#pragma region Quiescence

int Worker::quiescence(const Board& b, int alpha, int beta, int ply) {
    countNode(ply);

    const uint64_t checkMask = MoveGen::CheckMask(b);

    // when in check standing pat is not allowed
    const bool inCheck = checkMask != ~0ull;

    int standPat = -Inf;

    if (!inCheck) {
        standPat = Eval::Evaluate(b, m_Data.PawnTT);

        if (standPat >= beta) return beta;
        if (standPat > alpha) alpha = standPat;
    }

    UninitArray<Move, MaxLegalMoves> captureMoves;
    unsigned int numCaptures = 0u;

    if (inCheck) MoveGen::Legal(b, checkMask, captureMoves, numCaptures);
    else MoveGen::Captures(b, checkMask, captureMoves, numCaptures);

    if (inCheck && numCaptures == 0u) return ply - Inf; // checkmate

    UninitArray<ScoredMove, MaxLegalMoves> moves;
    unsigned int numMoves = 0u;

    for (unsigned int i = 0u; i < numCaptures; ++i) {
        const Move move = captureMoves[i];

        if (!inCheck) {
            const PieceType victimType = HasFlag(move.Flag, MoveFlag::EnPassant)
                ? PieceType::Pawn : b.GetPieceAt(move.TargetSquare).Type;

            int gain = PieceValue[static_cast<int>(victimType)];

            if (isPromotion(move.Flag)) {
                gain += PieceValue[static_cast<int>(PromotionPiece(move.Flag))] - PieceValue[0];
            }

            // delta pruning: skip if even a perfect capture can't raise alpha
            if (standPat + gain + DeltaMargin < alpha) continue;

            // captures that lose material by static exchange are almost never worth searching
            if (!isPromotion(move.Flag) && see(b, move) < 0) continue;
        }

        moves[numMoves++] = ScoredMove(move, scoreMove(b, move));
    }

    if (numMoves == 0u) return alpha;

    for (unsigned int i = 0u; i < numMoves; ++i) {
        PickBestMove(moves, numMoves, i);

        Board copy = b;
        copy.DoMove(moves[i].Move);

        const int score = -quiescence(copy, -beta, -alpha, ply + 1);

        if (score > alpha) alpha = score;
        if (alpha >= beta) break;
    }

    return alpha;
}

#pragma region Negamax

int Worker::negamax(const Board& b, int depth, int alpha, int beta, int ply, int ext) {
    if (m_State.IsCancelled()) return CancelScore;

    countNode(ply);

    ThreadData& td = m_Data;

    const PieceColor sideToMove = b.GetSideToMove();

    const bool pvNode = beta - alpha > 1;
    const bool excluded = static_cast<bool>(td.ExcludedMove[ply]);

    // draw by game design
    {
        const bool fifty = b.FiftyMoveRule();

        if (fifty || isRepetition(b, ply) || b.HasInsufficientMaterial()) {
            // checkmate on the move that reaches the fifty move limit is still checkmate
            const bool mated = fifty && b.IsUnderCheck() && !b.HasAnyLegalMoves();

            if (!mated) {
                // penalize draws more when we have an advantage
                const int stmEval = Eval::Evaluate(b, td.PawnTT);
                const bool engineToMove = sideToMove == m_State.RootSide;
                const int engineEval = engineToMove ? stmEval : -stmEval;
                const int drawForEngine = -std::clamp(m_State.Contempt + engineEval / ContemptEvalDiv, -ContemptMax, ContemptMax);

                return engineToMove ? drawForEngine : -drawForEngine;
            }
        }
    }

    if (depth <= 0) {
        return quiescence(b, alpha, beta, ply + 1);
    }

    if (ply >= MaxPly - 2) {
        return Eval::Evaluate(b, td.PawnTT);
    }

    // used for the cutoff, move ordering and singular extension
    TranspositionTable::Entry tte;
    const bool ttHit = m_State.TT.Peek(b.GetHash(), tte);

    Move ttMove;
    if (ttHit) {
        ttMove = Move(tte.BestFrom, tte.BestTo);

        const bool ttCutoffAllowed = !excluded && !(ply <= TTCutoffMaxPly && b.GetHalfMoveClock() >= TTCutoffMinHalfMove);

        if (ttCutoffAllowed && tte.Depth >= depth) {
            const bool usable =
                tte.NodeFlag == TranspositionTable::Flag::Exact ||
                (tte.NodeFlag == TranspositionTable::Flag::LowerBound && tte.Score >= beta) ||
                (tte.NodeFlag == TranspositionTable::Flag::UpperBound && tte.Score <= alpha);

            if (usable) {
                if (tte.Score > MateThreshold) return tte.Score - ply;
                if (tte.Score < -MateThreshold) return tte.Score + ply;
                return tte.Score;
            }
        }
    }

    // (~0 = not in check, 0 = double check, otherwise the squares that capture / block the single checker)
    const uint64_t checkMask = MoveGen::CheckMask(b);
    const bool inCheck = checkMask != ~0ull;
    const float endgameWeight = Eval::EndgameWeight(b);

    const int staticEval = inCheck ? NoEval : Eval::Evaluate(b, td.PawnTT, endgameWeight);
    td.StaticEval[ply] = staticEval;

    bool improving = false;
    if (!inCheck) {
        if (ply >= 2 && td.StaticEval[ply - 2] != NoEval) {
            improving = staticEval > td.StaticEval[ply - 2];
        } else if (ply >= 4 && td.StaticEval[ply - 4] != NoEval) {
            improving = staticEval > td.StaticEval[ply - 4];
        }
    }

    // moves that lead into this node, for continuation history
    const int contKey1 = td.ContKey[ply];
    const int contKey2 = ply >= 1 ? td.ContKey[ply - 1] : -1;

    // reverse futility pruning
    if (
        !pvNode && !inCheck && !excluded &&
        depth <= RfpMaxDepth &&
        std::abs(beta) < MateThreshold
    ) {
        if (staticEval - (RfpMargin * depth - (improving ? RfpImprovingBonus : 0)) >= beta) {
            return staticEval;
        }
    }

    // null move pruning
    const int myOff = sideToMove == PieceColor::Black ? 6 : 0;

    if (
        !pvNode && !inCheck && !excluded &&
        !td.SkipNull[ply] &&
        depth >= NullMinDepth &&
        staticEval >= beta &&
        endgameWeight < NullMaxEndgameWeight &&
        // zugzwang is only a real danger when the side to move has nothing but pawns and a king
        (b.GetPieceMask(myOff + 1) | b.GetPieceMask(myOff + 2) | b.GetPieceMask(myOff + 3) | b.GetPieceMask(myOff + 4))
    ) {
        Board copy = b;
        copy.DoNullMove();

        td.PositionHistory[ply + 1] = copy.GetHash();
        td.ContKey[ply + 1] = -1;
        td.SkipNull[ply + 1] = true; // no two null moves in a row

        const int reduction = NullBaseReduction + depth / NullDepthDiv + std::min((staticEval - beta) / NullEvalDiv, NullEvalMaxBonus);
        const int score = -negamax(copy, depth - 1 - reduction, -beta, -beta + 1, ply + 1, ext);

        td.SkipNull[ply + 1] = false;

        if (m_State.IsCancelled()) return CancelScore;

        // never trust a mate score that came out of a null move
        if (score >= beta) return score >= MateThreshold ? beta : score;
    }

    // probcut
    if (
        !pvNode && !inCheck && !excluded &&
        depth >= ProbcutMinDepth &&
        std::abs(beta) < MateThreshold
    ) {
        const int probcutBeta = beta + ProbcutMargin;

        // only captures are ever tried here
        UninitArray<Move, MaxLegalMoves> captureMoves;
        unsigned int numCaptures = 0u;
        MoveGen::Captures(b, checkMask, captureMoves, numCaptures);

        for (unsigned int i = 0; i < numCaptures; ++i) {
            const Move move = captureMoves[i];

            if (see(b, move) < probcutBeta - staticEval) {
                continue;
            }

            Board copy = b;
            copy.DoMove(move);

            td.PositionHistory[ply + 1] = copy.GetHash();
            td.ContKey[ply + 1] = ContinuationKey(b.GetPieceAt(move.StartingSquare), move.TargetSquare);

            const int score = -negamax(copy, depth - ProbcutDepthReduction, -probcutBeta, -probcutBeta + 1, ply + 1, ext);

            if (m_State.IsCancelled()) return CancelScore;

            if (score >= probcutBeta) return score;
        }
    }

    // internal iterative reduction:
    // without a TT move this node is poorly ordered, don't spend full depth on it
    if (!inCheck && depth >= IirMinDepth && !ttMove) {
        --depth;
    }

    // singular extension:
    // if the TT move is much better than everything else it deserves more depth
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

        const int singularScore = negamax(b, (depth - 1) / 2, singularBeta - 1, singularBeta, ply, ext + 1);

        td.ExcludedMove[ply] = Move();

        if (m_State.IsCancelled()) return CancelScore;

        if (singularScore < singularBeta) {
            singularExtension = 1;

            // far below the bar, in a non PV node: extend twice
            if (!pvNode && singularScore < singularBeta - SingularDoubleMargin) singularExtension = 2;
        } else if (singularBeta >= beta) {
            // multi-cut: even without the TT move this node fails high
            return singularBeta;
        } else if (tte.Score >= beta) {
            // the TT move is probably good enough on its own, but nothing singular about it: search less
            singularExtension = -1;
        }
    }

    UninitArray<ScoredMove, MaxLegalMoves> moves;
    unsigned int numMoves = 0u;

    {
        UninitArray<Move, MaxLegalMoves> legalMoves;
        unsigned int numLegal = 0u;

        MoveGen::Legal(b, checkMask, legalMoves, numLegal);

        for (unsigned int i = 0u; i < numLegal; ++i) {
            const Move move = legalMoves[i];

            if (move == td.ExcludedMove[ply]) continue;

            int moveScore = scoreMove(b, move);

            const bool isCapture = HasFlag(move.Flag, MoveFlag::Capture);

            // give massive boost to best move from TT
            if (move == ttMove) {
                moveScore += Inf;
            } else if (isCapture) {
                // a capture that looks losing by piece values may still be fine (e.g. the victim is undefended)
                const int victimValue = (
                    HasFlag(move.Flag, MoveFlag::EnPassant) ? PieceValue[0]
                    : PieceValue[static_cast<int>(b.GetPieceAt(move.TargetSquare).Type)]
                );

                if (victimValue < PieceValue[static_cast<int>(b.GetPieceAt(move.StartingSquare).Type)] && see(b, move) >= 0) {
                    moveScore += SeeSafeCapture;
                }
            } else if (!isPromotion(move.Flag)) {
                const int key = ContinuationKey(b.GetPieceAt(move.StartingSquare), move.TargetSquare);
                moveScore += contHistoryScore(contKey1, key) + contHistoryScore(contKey2, key);

                // quiet moves which are actually killer
                if (!HasFlag(move.Flag, MoveFlag::Check)) {
                    if (move == td.KillerMoves[ply][0]) moveScore += KillerBonus[0];
                    if (move == td.KillerMoves[ply][1]) moveScore += KillerBonus[1];
                }
            }

            moves[numMoves++] = ScoredMove(move, moveScore);
        }
    }

    if (numMoves == 0u) {
        if (excluded) {
            return alpha;
        }

        if (inCheck) {
            if (
                m_State.CatchAll &&
                sideToMove != m_State.EngineColor
            ) {
                // If the engine is delivering checkmate
                if (const int oppPiecesRemaining = NumBitsOn(b.GetOccupancyMap(sideToMove)) - 1) {
                    return CatchAllBase + (oppPiecesRemaining * CatchAllPerPiece);
                }
            }

            return ply - Inf;
        }

        return 0; // stalemate
    }

    int bestScore = -Inf;
    const int originalAlpha = alpha;
    Move bestMove;

    UninitArray<Move, MaxLegalMoves> quietsTried;
    unsigned int numQuietsTried = 0u;

    for (unsigned int i = 0u; i < numMoves; ++i) {
        // only the moves that are actually reached get ordered
        PickBestMove(moves, numMoves, i);

        const Move move = moves[i].Move;

        const bool isCapture = HasFlag(move.Flag, MoveFlag::Capture);
        const bool isCheckMove = HasFlag(move.Flag, MoveFlag::Check);
        const bool isPromo = isPromotion(move.Flag);
        const bool isQuiet = !isCapture && !isCheckMove && !isPromo;

        const Piece mover = b.GetPieceAt(move.StartingSquare);
        const int contKey = ContinuationKey(mover, move.TargetSquare);

        // combined history score of this move, used for pruning and reductions
        int histScore = 0;
        if (isQuiet) {
            histScore = (
                td.HistoryTable[HistoryIndex(sideToMove, move.StartingSquare, move.TargetSquare)] +
                contHistoryScore(contKey1, contKey) +
                contHistoryScore(contKey2, contKey)
            );
        }

        if (!inCheck && bestScore > -MateThreshold) {
            // late move pruning
            if (isQuiet && depth <= LmpMaxDepth && i >= static_cast<unsigned>(LmpTable[depth] >> (improving ? 0 : 1))) {
                continue;
            }

            // futility pruning:
            // the static eval is so far below alpha that a quiet move can't realistically recover
            if (isQuiet && depth <= FutilityMaxDepth && staticEval + FutilityBase + FutilityPerDepth * depth <= alpha) {
                continue;
            }

            // moves that lose a lot of material by exchange, at low depth
            if (!pvNode && isCapture && depth <= SeePruneMaxDepth && see(b, move) < -SeePrunePerDepth * depth) {
                continue;
            }
        }

        Board copy = b;
        copy.DoMove(move);

        m_State.TT.Prefetch(copy.GetHash());

        td.PositionHistory[ply + 1] = copy.GetHash();
        td.ContKey[ply + 1] = contKey;

        int extension = 0;
        if (ext < MaxExt) extension += HasFlag(move.Flag, MoveFlag::Check);
        if (move == ttMove && !(singularExtension > 0 && ext >= MaxExt)) extension += singularExtension;
        extension = std::min(extension, MaxExtensionPerMove);

        const int newExt = ext + std::max(extension, 0);
        const int nextDepth = depth - 1 + extension;

        int score;

        if (i == 0) {
            // first move: full window
            score = -negamax(copy, nextDepth, -beta, -alpha, ply + 1, newExt);
        } else {
            bool searchFull = true;

            // late move reduction
            if (depth >= LmrMinDepth && i > LmrMinMoveIndex && !isCapture && !isCheckMove) {
                int reduction = DepthReduction(depth, i + 1);

                if (pvNode) --reduction;
                if (!improving) ++reduction;
                if (move == td.KillerMoves[ply][0] || move == td.KillerMoves[ply][1]) --reduction;

                // good history -> reduce less, bad history -> reduce more
                reduction -= std::clamp(histScore / LmrHistoryDiv, -LmrHistoryClamp, LmrHistoryClamp);

                if (reduction > 0) {
                    const int reducedDepth = std::max(1, nextDepth - reduction);

                    score = -negamax(copy, reducedDepth, -alpha - 1, -alpha, ply + 1, newExt);

                    if (m_State.IsCancelled()) return CancelScore;

                    // only look at it again at full depth if the reduced search surprised us
                    searchFull = score > alpha && reducedDepth < nextDepth;
                } else {
                    score = alpha + 1; // forces the scout below
                }
            } else {
                score = alpha + 1;
            }

            // scout with a null window at full depth
            if (searchFull) {
                score = -negamax(copy, nextDepth, -alpha - 1, -alpha, ply + 1, newExt);

                if (m_State.IsCancelled()) return CancelScore;
            }

            // re-search with the full window if the scout landed inside it
            if (score > alpha && score < beta) {
                score = -negamax(copy, nextDepth, -beta, -alpha, ply + 1, newExt);
            }
        }

        if (m_State.IsCancelled()) return CancelScore;

        if (score > bestScore) {
            bestScore = score;
            bestMove = move;
        }

        if (score > alpha) {
            alpha = score;
        }

        if (alpha >= beta) {
            // what seemed like a quiet move, is actually killer
            if (isQuiet) {
                const int bonus = std::min(depth * depth * HistoryBonusMult, HistoryBonusMax);

                updateHistory(sideToMove, move.StartingSquare, move.TargetSquare, bonus);
                updateContHistory(contKey1, contKey, bonus);
                updateContHistory(contKey2, contKey, bonus);

                // quiet moves that were tried earlier and failed to cut get penalised
                for (unsigned int q = 0u; q < numQuietsTried; ++q) {
                    const Move failed = quietsTried[q];
                    const int failedKey = ContinuationKey(b.GetPieceAt(failed.StartingSquare), failed.TargetSquare);

                    updateHistory(sideToMove, failed.StartingSquare, failed.TargetSquare, -bonus);
                    updateContHistory(contKey1, failedKey, -bonus);
                    updateContHistory(contKey2, failedKey, -bonus);
                }

                // add to the shift register
                td.KillerMoves[ply][1] = td.KillerMoves[ply][0];
                td.KillerMoves[ply][0] = move;
            }

            break;
        }

        if (isQuiet && numQuietsTried < MaxLegalMoves) {
            quietsTried[numQuietsTried++] = move;
        }
    }

    TranspositionTable::Flag flag;
    if (bestScore <= originalAlpha) flag = TranspositionTable::Flag::UpperBound;
    else if (bestScore >= beta) flag = TranspositionTable::Flag::LowerBound;
    else flag = TranspositionTable::Flag::Exact;

    int ttStoreScore = bestScore;
    if (bestScore > MateThreshold) ttStoreScore = bestScore + ply;
    if (bestScore < -MateThreshold) ttStoreScore = bestScore - ply;

    if (!excluded) {
        // a fail low node has no real best move, don't let it pollute move ordering
        m_State.TT.Store(
            b.GetHash(), depth, ttStoreScore, flag,
            flag == TranspositionTable::Flag::UpperBound ? Move() : bestMove
        );
    }

    return bestScore;
}

#pragma region Root Search

int Worker::evaluateMove(const Board& root, Move move, int depth, int alpha, int beta) {
    Board copy = root;
    copy.DoMove(move);

    m_Data.PositionHistory[1] = copy.GetHash();
    m_Data.ContKey[0] = -1;
    m_Data.ContKey[1] = ContinuationKey(root.GetPieceAt(move.StartingSquare), move.TargetSquare);

    return -negamax(copy, depth - 1, -beta, -alpha);
}

bool Worker::searchRoot(
    const Board& root, Move* moves, unsigned int numMoves, int depth,
    Move& bestMove, int& bestScore, bool allowPartial
) {
    int rootScores[MaxLegalMoves];

    int delta = AspirationDelta;
    int aspirationAlpha = (depth >= AspirationMinDepth && bestScore > -Inf) ? bestScore - delta : -Inf;
    int aspirationBeta = (depth >= AspirationMinDepth && bestScore < Inf) ? bestScore + delta : Inf;

    Move iterationBest = bestMove;
    int iterationScore = -Inf;

    while (true) {
        int alpha = aspirationAlpha;
        const int beta = aspirationBeta;

        iterationScore = -Inf;
        bool failedHigh = false;

        for (unsigned int i = 0u; i < numMoves; ++i) {
            rootScores[i] = -Inf;
        }

        for (unsigned int i = 0u; i < numMoves; ++i) {
            const Move move = moves[i];

            int score;

            if (i == 0u) {
                score = evaluateMove(root, move, depth, alpha, beta);
            } else {
                // principal variation search:
                // only the best move needs an exact score, so scout with a null window
                score = evaluateMove(root, move, depth, alpha, alpha + 1);

                if (!m_State.IsCancelled() && score > alpha && score < beta) {
                    score = evaluateMove(root, move, depth, alpha, beta);
                }
            }

            if (m_State.IsCancelled()) {
                if (allowPartial && score != CancelScore && score != -CancelScore && score > bestScore) {
                    bestMove = move;
                    bestScore = score;
                }

                return false;
            }

            rootScores[i] = score;

            if (score > iterationScore) {
                iterationScore = score;
                iterationBest = move;
            }

            if (score > alpha) alpha = score;

            // the true score is at least beta: stop here and search again with a wider window,
            // the remaining moves would only be searched with an empty window
            if (score >= beta) {
                failedHigh = true;
                break;
            }
        }

        if (failedHigh) {
            aspirationBeta = delta > AspirationMaxDelta ? Inf : std::min<int>(Inf, aspirationBeta + delta);
            delta *= 2;
            continue;
        }

        if (iterationScore <= aspirationAlpha && aspirationAlpha > -Inf) {
            aspirationAlpha = delta > AspirationMaxDelta ? -Inf : std::max<int>(-Inf, aspirationAlpha - delta);
            delta *= 2;
            continue;
        }

        break; // the score is inside the window, accept it
    }

    bestMove = iterationBest;
    bestScore = iterationScore;

    // best move first, then by the scores of this iteration
    unsigned int order[MaxLegalMoves];
    for (unsigned int i = 0u; i < numMoves; ++i) order[i] = i;

    std::stable_sort(order, order + numMoves, [&](unsigned int a, unsigned int c) {
        const bool aBest = moves[a] == bestMove;
        const bool cBest = moves[c] == bestMove;
        if (aBest != cBest) return aBest;
        return rootScores[a] > rootScores[c];
    });

    Move sorted[MaxLegalMoves];
    for (unsigned int i = 0u; i < numMoves; ++i) sorted[i] = moves[order[i]];
    for (unsigned int i = 0u; i < numMoves; ++i) moves[i] = sorted[i];

    return true;
}

unsigned int Worker::OrderedRootMoves(const Board& root, Move* out) const {
    UninitArray<ScoredMove, MaxLegalMoves> scored;
    unsigned int numMoves = 0u;

    {
        UninitArray<Move, MaxLegalMoves> legalMoves;

        MoveGen::Legal(root, legalMoves, numMoves);

        for (unsigned int i = 0u; i < numMoves; ++i) {
            scored[i] = ScoredMove(legalMoves[i], scoreMove(root, legalMoves[i]));
        }
    }

    std::sort(scored.data(), scored.data() + numMoves, [](const ScoredMove& a, const ScoredMove& b) {
        return a.Score > b.Score;
    });

    for (unsigned int i = 0u; i < numMoves; ++i) out[i] = scored[i].Move;

    return numMoves;
}

void Worker::RunHelper(const Board& root, int helperId) {
    UninitArray<Move, MaxLegalMoves> rootMoves;
    const unsigned int numMoves = OrderedRootMoves(root, rootMoves);

    if (numMoves <= 1u) return;

    // distribute work based on depth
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

    int deepestScore = 0;
    int depth = 0;

    do {
        const int score = negamax(root, ++depth, -Inf, Inf);

        if (score != CancelScore && score != -CancelScore) {
            deepestScore = score;
        }

        m_State.CheckDeadline();
    } while (!m_State.IsCancelled() && depth < MaxDepth);

    return deepestScore;
}

#pragma region Engine

struct Engine::Impl {
    // settings, any thread may change them and a search picks them up when it begins
    std::atomic<int> Contempt{DefaultContempt};
    std::atomic<unsigned int> Threads{1u};
    std::atomic<unsigned int> HashSizeMb;
    std::atomic<bool> CatchAll{false};
    std::atomic<PieceColor> EngineColor{PieceColor::White};

    // work that can only be done while no search is running, so it waits for the next one
    std::atomic<bool> ClearRequested{false};
    std::atomic<bool> ForgetRequested{false};

    std::mutex CallbackMutex;
    std::function<void(const SearchInfo&)> OnInfo;

    // everything below belongs to the search that holds the mutex
    std::mutex SearchMutex;
    TranspositionTable TT;
    std::unique_ptr<ThreadData> MainData = std::make_unique<ThreadData>();
    unsigned int AppliedHashMb;

    explicit Impl(unsigned int hashSizeMb) : HashSizeMb(hashSizeMb), AppliedHashMb(hashSizeMb) {
        TT.SetSize(hashSizeMb);
        MainData->PawnTT.SetSize(pawnTableSize(hashSizeMb));
    }

    [[nodiscard]]
    static unsigned int pawnTableSize(unsigned int hashSizeMb) noexcept {
        return std::max(1u, hashSizeMb / 64u);
    }

    void applyPendingChanges() {
        const unsigned int wanted = HashSizeMb.load();

        if (wanted != AppliedHashMb) {
            TT.SetSize(wanted);
            MainData->PawnTT.SetSize(pawnTableSize(wanted));

            AppliedHashMb = wanted;
            ClearRequested = false;
        }

        if (ClearRequested.exchange(false)) {
            TT.Clear();
            MainData->PawnTT.Clear();
        }

        if (ForgetRequested.exchange(false)) {
            TT.Clear();
            MainData->PawnTT.Clear();
            MainData->Forget();
        }
    }

    [[nodiscard]]
    SearchState makeState(const Game& game) {
        return SearchState(
            TT, game.GetHistory(), game.GetBoard().GetSideToMove(),
            EngineColor.load(), CatchAll.load(), Contempt.load()
        );
    }

    static void setDeadline(SearchState& state, int thinkTimeMs) {
        state.HasDeadline = true;
        state.Deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(thinkTimeMs);
    }

    void beginSearch(const Board& root) {
        MainData->BeginSearch(root.GetHash());
        TT.NewSearch();
    }

    [[nodiscard]]
    Move search(const Game& game, bool timed, int limit, bool useOpeningBook, std::stop_token stop);
};

namespace {
    class HelperPool {
    private:
        SearchState& m_State;

        std::vector<std::unique_ptr<ThreadData>> m_Data;
        std::vector<std::unique_ptr<Worker>> m_Workers;
        std::vector<std::thread> m_Threads;

    public:
        HelperPool(SearchState& state, const Board& root, unsigned int threads, unsigned int pawnTableMb) : m_State(state) {
            const unsigned int count = std::clamp(threads, 1u, 128u) - 1u;

            for (unsigned int i = 0u; i < count; ++i) {
                m_Data.push_back(std::make_unique<ThreadData>());
                m_Data.back()->PawnTT.SetSize(pawnTableMb);
                m_Data.back()->PositionHistory[0] = root.GetHash();

                m_Workers.push_back(std::make_unique<Worker>(state, *m_Data.back(), false));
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
    std::optional<int> MateDistance(int score) noexcept {
        if (score > MateThreshold) return (Inf - score) / 2 + 1;
        if (score < -MateThreshold) return -(Inf + score) / 2 - 1;

        return std::nullopt;
    }

    [[nodiscard]]
    float CentripawnToUniform(int value) noexcept {
        return std::clamp(1.f / (1.f + std::exp(-value * ConfidenceScale)), 0.f, 1.f); // sigmoid
    }
}

Move Engine::Impl::search(const Game& game, bool timed, int limit, bool useOpeningBook, std::stop_token stop) {
    const Board& root = game.GetBoard();

    // try opening book first
    if (useOpeningBook) {
        Move bookMove;

        if (Book::Probe(root, bookMove)) return bookMove;
    }

    std::function<void(const SearchInfo&)> onInfo;

    {
        std::lock_guard lock(CallbackMutex);
        onInfo = OnInfo;
    }

    // one search at a time, a second one waits here
    std::lock_guard lock(SearchMutex);

    applyPendingChanges();

    SearchState state = makeState(game);
    if (timed) setDeadline(state, limit);

    // a stop that was already requested is seen right away
    std::stop_callback cancelOnStop(stop, [&state]() { state.Cancel(); });

    beginSearch(root);

    Worker main(state, *MainData, true);

    UninitArray<Move, MaxLegalMoves> rootMoves;
    const unsigned int numMoves = main.OrderedRootMoves(root, rootMoves);

    // obviously, no point in wasting time
    if (numMoves <= 1u) return numMoves ? rootMoves[0] : Move();

    Move bestMove = rootMoves[0];
    int bestScore = -Inf;

    const auto searchStart = std::chrono::steady_clock::now();

    HelperPool helpers(state, root, Threads.load(), MainData->PawnTT.GetSize());

    const int maxDepth = timed ? MaxDepth : limit;

    // iterative deepening
    for (int depth = 1; depth <= maxDepth && !state.IsCancelled(); ++depth) {
        state.CheckDeadline();

        if (!main.SearchDepth(root, rootMoves, numMoves, depth, bestMove, bestScore)) break;

        if (onInfo) {
            const int64_t elapsedMs = std::max<int64_t>(
                1, std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - searchStart).count()
            );

            onInfo(SearchInfo{
                .Depth = depth,
                .SelDepth = std::max(main.GetSelDepth(), helpers.GetSelDepth()),
                .Score = bestScore,
                .Mate = MateDistance(bestScore),
                .Nodes = main.GetNodes() + helpers.GetNodes(),
                .TimeMs = elapsedMs,
                .BestMove = bestMove
            });
        }
    }

    return bestMove;
}

#pragma region Engine Interface

Engine::Engine(unsigned int hashSizeMb) : m_Impl(std::make_unique<Impl>(hashSizeMb)) {}

Engine::~Engine() = default;

void Engine::SetContempt(int contempt) {
    m_Impl->Contempt = contempt;
}

void Engine::SetThreads(unsigned int threads) {
    m_Impl->Threads = std::clamp(threads, 1u, 128u);
}

void Engine::SetHashSize(unsigned int sizeMb) {
    m_Impl->HashSizeMb = sizeMb;
}

void Engine::SetCatchAll(bool value) {
    m_Impl->CatchAll = value;
}

void Engine::SetEngineColor(PieceColor color) {
    m_Impl->EngineColor = color;
}

void Engine::NewGame() {
    m_Impl->ForgetRequested = true;
}

void Engine::ClearHash() {
    m_Impl->ClearRequested = true;
}

int Engine::GetContempt() const noexcept {
    return m_Impl->Contempt;
}

unsigned int Engine::GetThreads() const noexcept {
    return m_Impl->Threads;
}

unsigned int Engine::GetHashSize() const noexcept {
    return m_Impl->HashSizeMb;
}

bool Engine::GetCatchAll() const noexcept {
    return m_Impl->CatchAll;
}

void Engine::SetInfoCallback(std::function<void(const SearchInfo&)> callback) {
    std::lock_guard lock(m_Impl->CallbackMutex);
    m_Impl->OnInfo = std::move(callback);
}

Move Engine::FindBestMoveByTime(const Game& game, int thinkTimeMs, bool useOpeningBook, std::stop_token stop) {
    return m_Impl->search(game, true, thinkTimeMs, useOpeningBook, stop);
}

Move Engine::FindBestMoveByDepth(const Game& game, int depth, bool useOpeningBook, std::stop_token stop) {
    return m_Impl->search(game, false, depth, useOpeningBook, stop);
}

float Engine::GetConfidence(const Game& game, int thinkTimeMs, std::stop_token stop) {
    const Board& root = game.GetBoard();

    std::lock_guard lock(m_Impl->SearchMutex);

    m_Impl->applyPendingChanges();

    SearchState state = m_Impl->makeState(game);
    Impl::setDeadline(state, thinkTimeMs);

    std::stop_callback cancelOnStop(stop, [&state]() { state.Cancel(); });

    m_Impl->beginSearch(root);

    Worker worker(state, *m_Impl->MainData, true);
    const int score = worker.DeepenUntilCancelled(root);

    return CentripawnToUniform(root.GetSideToMove() == PieceColor::White ? score : -score);
}
