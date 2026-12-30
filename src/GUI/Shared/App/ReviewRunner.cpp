// classification rules inspired by WintrChess (github.com/WintrCat/wintrchess)
// rewritten for this engine

#include <algorithm>
#include <array>
#include <cmath>
#include <set>

#include "GUI/Shared/App/ReviewRunner.hpp"
#include "GUI/Shared/App/OpeningTracker.hpp"
#include "GUI/Shared/Tables.hpp"

using namespace Chess;
using enum MoveClass;

static int Value(PieceType t) {
    return t == PieceType::None ? 0 : t == PieceType::King ? 100 : PieceValues[static_cast<int>(t)];
}

static std::array<Piece, 64> Grid(const Board& b) {
    std::array<Piece, 64> g;
    for (int i = 0; i < 64; ++i) g[i] = b.GetPieceAt(i);
    return g;
}

static bool Reaches(const std::array<Piece, 64>& g, int from, int to) {
    const Piece p = g[from];
    const int dr = ToRank(to) - ToRank(from), df = ToFile(to) - ToFile(from);
    const int ar = std::abs(dr), af = std::abs(df);
    if (from == to || p.Type == PieceType::None) return false;
    if (p.Type == PieceType::Knight) return ar * af == 2;
    if (p.Type == PieceType::King) return ar <= 1 && af <= 1;
    // rank 0 is the top of the board, white moves up it
    if (p.Type == PieceType::Pawn) return af == 1 && dr == (p.Color == PieceColor::White ? -1 : 1);
    const bool straight = !dr || !df, diagonal = ar == af;
    if (!((straight && p.Type != PieceType::Bishop) || (diagonal && p.Type != PieceType::Rook))) return false;
    const int step = (dr > 0) * 8 - (dr < 0) * 8 + (df > 0) - (df < 0);
    for (int s = from + step; s != to; s += step) if (g[s].Type != PieceType::None) return false;
    return true;
}

static bool Attacked(const std::array<Piece, 64>& g, int sq, PieceColor by) {
    for (int i = 0; i < 64; ++i) if (g[i].Color == by && Reaches(g, i, sq)) return true;
    return false;
}

// pieces of one colour that attack sq; pinned ones don't count, kings always do
static std::vector<int> Direct(const std::array<Piece, 64>& g, int sq, PieceColor by) {
    std::vector<int> out;
    for (int i = 0; i < 64; ++i) {
        if (g[i].Color != by || !Reaches(g, i, sq)) continue;
        if (g[i].Type != PieceType::King) {
            std::array<Piece, 64> next = g;
            next[sq] = next[i];
            next[i] = Piece(PieceType::None, PieceColor::White);
            bool exposed = false;
            for (int k = 0; k < 64; ++k)
                if (next[k].Type == PieceType::King && next[k].Color == by) exposed = Attacked(next, k, InvertColor(by));
            if (exposed) continue;
        }
        out.push_back(i);
    }
    return out;
}

// with batteries: take the front pieces away and look again
static std::vector<Piece> Battery(std::array<Piece, 64> g, int sq, PieceColor by) {
    std::vector<Piece> out;
    uint64_t seen = 0;
    for (bool more = true; more;) {
        more = false;
        for (const int i : Direct(g, sq, by)) {
            if (seen & IndexToMask(i)) continue;
            seen |= IndexToMask(i);
            out.push_back(g[i]);
            if (g[i].Type != PieceType::King) {
                g[i] = Piece(PieceType::None, PieceColor::White); more = true;
            }
        }
    }
    return out;
}

static bool Safe(const Board& b, int sq, int captured) {
    const std::array<Piece, 64> g = Grid(b);
    const Piece piece = g[sq];
    const PieceColor enemy = InvertColor(piece.Color);
    const std::vector<int> direct = Direct(g, sq, enemy);
    const std::vector<Piece> attackers = Battery(g, sq, enemy);

    // fewest recapturers over every way of taking the piece
    std::optional<std::vector<Piece>> defenders;
    for (const int from : direct) {
        std::array<Piece, 64> next = g;
        next[sq] = next[from];
        next[from] = Piece(PieceType::None, PieceColor::White);
        auto set = Battery(next, sq, piece.Color);
        if (!defenders || set.size() < defenders->size()) defenders = std::move(set);
    }
    if (!defenders) {
        std::array<Piece, 64> next = g;
        next[sq] = Piece(piece.Type, enemy);
        defenders = Battery(next, sq, piece.Color);
    }

    // rook for two minor pieces worth of material is fine
    if (piece.Type == PieceType::Rook && captured == 3 && attackers.size() == 1 && !defenders->empty() && Value(attackers[0].Type) == 3) return true;

    int lowest = 1000;
    for (const int from : direct) lowest = std::min(lowest, Value(g[from].Type));
    if (lowest < Value(piece.Type)) return false;
    if (attackers.size() <= defenders->size()) return true;
    if (direct.empty()) return true;
    if (Value(piece.Type) < lowest && std::any_of(defenders->begin(), defenders->end(), [&](Piece d) { return Value(d.Type) < lowest; })) return true;
    return std::any_of(defenders->begin(), defenders->end(), [](Piece d) { return d.Type == PieceType::Pawn; });
}

static std::vector<int> Unsafe(const Board& b, PieceColor color, int captured) {
    std::vector<int> out;
    for (int i = 0; i < 64; ++i) {
        const Piece p = b.GetPieceAt(i);
        if (p.Type == PieceType::None || p.Type == PieceType::Pawn || p.Type == PieceType::King || p.Color != color) continue;
        if (Value(p.Type) > captured && !Safe(b, i, captured)) out.push_back(i);
    }
    return out;
}

static Board ToMove(Board b, PieceColor color) {
    if (b.GetSideToMove() != color) b.FlipSideToMove();
    return b;
}

// attacks on the acting side's loose pieces worth at least `value`
static std::set<std::pair<int, int>> Threats(const Board& b, PieceColor acting, int value, int skip, int captured) {
    std::set<std::pair<int, int>> out;
    const std::array<Piece, 64> g = Grid(b);
    for (const int sq : Unsafe(b, acting, captured)) {
        if (sq == skip || Value(g[sq].Type) < value) continue;
        for (const int from : Direct(g, sq, InvertColor(acting))) out.insert({from, sq});
    }
    return out;
}

static bool HasMate(const Board& b) {
    for (const Move m : b.GetLegalMoves()) {
        Board next = b;
        next.DoMove(m);
        if (next.IsUnderCheck() && !next.HasAnyLegalMoves()) return true;
    }
    return false;
}

// does `move` leave (or with onlyNew, create) a bigger threat than the one against sq?
static bool Counters(const Board& board, int sq, Move move, bool onlyNew) {
    const PieceColor acting = board.GetPieceAt(move.StartingSquare).Color;
    const Board before = ToMove(board, acting);
    const Piece target = before.GetPieceAt(move.TargetSquare);
    if (target.Type == PieceType::King) return false;
    const int value = Value(before.GetPieceAt(sq).Type);
    const int captured = Value(target.Type);
    Board after = before;
    after.DoMove(move);

    auto threats = Threats(after, acting, value, sq, onlyNew ? captured : 0);
    if (onlyNew) for (const auto& old : Threats(before, acting, value, sq, 0)) threats.erase(old);
    return !threats.empty() || (value < 9 && HasMate(after));
}

static bool Trapped(const Board& board, int sq) {
    const Board b = ToMove(board, board.GetPieceAt(sq).Color);
    if (Safe(b, sq, 0)) return false;
    for (const Move m : b.GetLegalMoves(sq)) {
        const Piece target = b.GetPieceAt(m.TargetSquare);
        if (target.Type == PieceType::King) return false;
        if (Counters(b, sq, m, true)) continue;
        Board next = b;
        next.DoMove(m);
        if (Safe(next, m.TargetSquare, Value(target.Type))) return false;
    }
    return true;
}

static bool Sacrifice(const Board& before, const Board& after, Move move) {
    const PieceColor mover = before.GetSideToMove();
    const int captured = Value(before.GetPieceAt(move.TargetSquare).Type);
    const std::vector<int> was = Unsafe(before, mover, 0), now = Unsafe(after, mover, captured);
    if (now.empty() || (!after.IsUnderCheck() && now.size() < was.size())) return false;

    // every way of taking every loose piece walks into something worse
    const std::array<Piece, 64> g = Grid(after);
    const bool covered = std::all_of(now.begin(), now.end(), [&](int sq) {
        for (const int from : Direct(g, sq, InvertColor(mover))) {
            const Board b = ToMove(after, InvertColor(mover));
            for (const Move m : b.GetLegalMoves(from))
                if (m.TargetSquare == sq && !Counters(after, sq, m, false)) return false;
        }
        return true;
    });
    if (covered) return false;

    std::size_t trappedWas = 0, trappedNow = 0;
    bool movedTrapped = false;
    for (const int sq : was) if (Trapped(before, sq)) {
        ++trappedWas; movedTrapped |= sq == move.StartingSquare;
    }
    for (const int sq : now) if (Trapped(after, sq)) ++trappedNow;
    return trappedNow != now.size() && !movedTrapped && trappedNow >= trappedWas;
}

// chance for white
static double Expected(int cp) {
    return 1.0 / (1.0 + std::exp(-0.0035 * cp));
}

ReviewRunner::ReviewRunner() : m_Engine(Tables::Analysis::HashMB) {
    m_Engine.SetInfoCallback([this](const SearchInfo& info) {
        const int sign = m_Side == PieceColor::White ? 1 : -1;
        const Evaluation e = Engine::ToEvaluation(info, m_Side);
        (info.Line == 1u ? m_Last.Top : m_Last.Second) = {info.BestMove, info.Score * sign, e.Mate, e.Confidence, true};
    });
}

ReviewRunner::Position ReviewRunner::search(const Game& game, std::stop_token stop) {
    const Board& board = game.GetBoard();
    const Outcome outcome = game.GetOutcome();
    m_Side = board.GetSideToMove();
    m_Last = {};

    if (outcome == Outcome::Ongoing) {
        m_Engine.NewGame(); // empty table and history: nothing carries over
        // the second line tells whether the next move was the only good one
        m_Engine.AnalyseByDepth(game, m_Depth, stop, board.GetLegalMoves().size() > 1 ? 2u : 1u);
    } else {
        const bool mate = outcome == Outcome::Checkmate;
        const float winner = m_Side == PieceColor::Black ? 1.f : 0.f;
        m_Last.Top = {Move(), 0, mate ? std::optional<int>(0) : std::nullopt, mate ? winner : 0.5f, true};
    }

    m_Last.Eval = evaluationOf(m_Last.Top);
    m_Last.Searched = true;
    return m_Last;
}

Evaluation ReviewRunner::evaluationOf(const Line& line) {
    return {.Score = line.Cp, .Mate = line.Mate, .Confidence = line.Valid ? line.Confidence : 0.5f};
}

std::optional<ReviewRunner::Position> ReviewRunner::reuse(const Game& before, const Game& after, const Position& was) {
    // a finished game has its own result
    if (after.GetOutcome() != Outcome::Ongoing) return std::nullopt;

    Board expected = before.GetBoard();
    expected.DoMove(was.Top.Best);
    if (expected.GetHash() != after.GetBoard().GetHash()) return std::nullopt;

    Position now;
    now.Top = was.Top;
    now.Top.Best = Move(); // the reply isn't known yet

    // mate is one move closer when the mover is the one giving it
    const int sign = before.GetBoard().GetSideToMove() == PieceColor::White ? 1 : -1;
    if (now.Top.Mate && *now.Top.Mate * sign > 0) *now.Top.Mate -= sign;

    now.Eval = evaluationOf(now.Top);
    return now;
}

std::optional<MoveClass> ReviewRunner::lookup(const Game& before, const Game& after) {
    if (before.GetBoard().GetLegalMoves().size() <= 1) return Forced;
    if (OpeningTracker::Listed(after.GetBoard().GetHash())) return Book;
    return std::nullopt;
}

MoveClass ReviewRunner::classify(const Game& before, const Game& after, const Position& was, const Position& now) {
    const Board& prev = before.GetBoard();
    const Board& board = after.GetBoard();
    const PieceColor mover = prev.GetSideToMove();
    const int sign = mover == PieceColor::White ? 1 : -1;

    Move played;
    for (const Move m : prev.GetLegalMoves()) {
        Board next = prev;
        next.DoMove(m);
        if (next.GetHash() == board.GetHash()) {
            played = m; break;
        }
    }

    const bool top = played == was.Top.Best;
    // mate values from the mover's side
    const int evalBefore = was.Top.Mate ? *was.Top.Mate * sign : was.Top.Cp * sign;
    const int evalAfter = now.Top.Mate ? *now.Top.Mate * sign : now.Top.Cp * sign;
    const bool mated = after.GetOutcome() == Outcome::Checkmate;

    const auto byLoss = [&]() {
        if (was.Top.Mate && now.Top.Mate) {
            if (evalBefore > 0 && evalAfter < 0) return evalAfter < -3 ? Mistake : Blunder;
            const int lost = (*now.Top.Mate - *was.Top.Mate) * sign;
            if (lost < 0 || (lost == 0 && evalAfter < 0)) return Best;
            return lost < 2 ? Excellent : lost < 7 ? Okay : Inaccuracy;
        }
        if (was.Top.Mate)
            return evalAfter >= 800 ? Excellent : evalAfter >= 400 ? Okay : evalAfter >= 200 ? Inaccuracy : evalAfter >= 0 ? Mistake : Blunder;
        if (now.Top.Mate)
            return evalAfter > 0 ? Best : evalAfter >= -2 ? Blunder : evalAfter >= -5 ? Mistake : Inaccuracy;
        const double loss = std::max(0.0, (Expected(was.Top.Cp) - Expected(now.Top.Cp)) * sign);
        return loss < 0.01 ? Best : loss < 0.045 ? Excellent : loss < 0.08 ? Okay
            : loss < 0.12 ? Inaccuracy : loss < 0.22 ? Mistake : Blunder;
        };

    if (mated) return Best;

    MoveClass result = top ? Best : byLoss();

    const Line& second = was.Second;
    const bool easy = second.Valid && !second.Mate ? second.Cp * sign >= 700 : !second.Valid && !now.Top.Mate && evalAfter >= 700;
    const bool queen = IsPromotion(played.Flag) && PromotionPiece(played.Flag) == PieceType::Queen;
    const bool candidate = !easy && evalAfter >= 0 && !queen && !prev.IsUnderCheck();

    if (candidate && top && second.Valid && !(now.Top.Mate && evalAfter > 0)) {
        const bool free = prev.GetPieceAt(played.TargetSquare).Type != PieceType::None && !Safe(prev, played.TargetSquare, 0);
        const double secondValue = second.Mate ? (*second.Mate > 0 ? 1.0 : 0.0) : Expected(second.Cp);
        const double bestValue = was.Top.Mate ? (*was.Top.Mate > 0 ? 1.0 : 0.0) : Expected(was.Top.Cp);
        if (!free && (bestValue - secondValue) * sign >= 0.1) result = Great;
    }
    if (candidate && !IsPromotion(played.Flag) && (result == Best || result == Great)
        && Sacrifice(prev, board, played)) result = Brilliant;

    return result;
}

std::vector<uint64_t> ReviewRunner::keys(const std::vector<Game>& line) {
    std::vector<uint64_t> out;
    uint64_t key = 0;
    for (const Game& game : line) out.push_back(key = key * 0x100000001B3ull ^ game.GetBoard().GetHash());
    return out;
}

void ReviewRunner::Sync(const std::vector<Game>& line, int depth, int threads) {
    if (depth != m_Depth) {
        NewGame(); m_Depth = depth;
    }
    std::vector<uint64_t> wanted = keys(line);
    if (wanted != m_Keys) {
        Stop(); m_Keys = std::move(wanted);
    }
    bool any = false;
    // no lock needed to read: m_Done only changes on the search thread, which is down when not busy
    if (!m_Busy) for (std::size_t i = 0; i < line.size() && !any; ++i) any = pending(line, i);
    if (!any) return;

    if (m_Thread.joinable()) m_Thread.join();
    m_Engine.SetThreads(static_cast<unsigned int>(threads));
    m_Busy = true;

    m_Thread = std::jthread([this, line](std::stop_token stop) {
        for (std::size_t i = 0; i < line.size() && !stop.stop_requested(); ++i) {
            if (!pending(line, i)) continue;

            if (!m_Done.contains(m_Keys[i])) {
                const std::optional<MoveClass> known = i > 0 ? lookup(line[i - 1], line[i]) : std::nullopt;
                const Position* was = i > 0 ? &m_Done.at(m_Keys[i - 1]) : nullptr;

                Position now;
                if (known == Forced && line[i].GetOutcome() == Outcome::Ongoing) {
                    now.Eval = was->Eval; // a forced move can't change the score
                } else if (std::optional<Position> reused = was && !known ? reuse(line[i - 1], line[i], *was) : std::nullopt) {
                    now = *reused; // the engine's move: its score is already there
                } else {
                    now = search(line[i], stop);
                    if (stop.stop_requested()) break;
                }

                if (known) now.Class = known;
                else if (was) now.Class = classify(line[i - 1], line[i], *was, now);
                publish(i, now);
            }

            // a move that has to be judged follows a position not searched yet
            if (pending(line, i)) {
                Position full = search(line[i], stop);
                if (stop.stop_requested()) break;

                const Position& shown = m_Done.at(m_Keys[i]);
                full.Eval = shown.Eval;
                full.Class = shown.Class;
                publish(i, full);
            }
        }
        m_Busy = false;
    });
}

bool ReviewRunner::pending(const std::vector<Game>& line, std::size_t i) const {
    const auto it = m_Done.find(m_Keys[i]);
    if (it == m_Done.end()) return true;
    return !it->second.Searched && i + 1 < line.size() && !lookup(line[i], line[i + 1]);
}

// score and class appear together
void ReviewRunner::publish(std::size_t i, const Position& position) {
    std::lock_guard lock(m_Mutex);
    m_Done.insert_or_assign(m_Keys[i], position);
}

void ReviewRunner::Stop() {
    if (m_Thread.joinable()) {
        m_Thread.request_stop(); m_Thread.join();
    }
    m_Busy = false;
}

void ReviewRunner::NewGame() {
    Stop();
    m_Keys.clear();
    std::lock_guard lock(m_Mutex);
    m_Done.clear();
}

std::vector<Reviewed> ReviewRunner::Results(const std::vector<Game>& line) const {
    std::vector<Reviewed> out;
    std::lock_guard lock(m_Mutex);
    for (const uint64_t key : keys(line)) {
        const auto it = m_Done.find(key);
        if (it == m_Done.end()) break;
        out.push_back({it->second.Eval, it->second.Class, it->second.Top.Best});
    }
    return out;
}
