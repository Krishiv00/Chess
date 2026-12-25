#include "UCI/UCI.hpp"

#include <algorithm>
#include <charconv>
#include <iostream>
#include <limits>
#include <optional>
#include <sstream>
#include <vector>

#include "Chess/MoveGen.hpp"

#pragma region Utils

namespace Utils {
    [[nodiscard]]
    static std::vector<std::string> Tokenize(const std::string& string, char sep = ' ') {
        std::vector<std::string> tokens;

        std::string buffer;
        buffer.reserve(string.size());

        for (const char c : string) {
            if (c == sep) {
                if (!buffer.empty()) {
                    tokens.push_back(buffer);
                    buffer.clear();
                }
            } else {
                buffer.push_back(c);
            }
        }

        if (!buffer.empty()) tokens.push_back(buffer);

        return tokens;
    }

    [[nodiscard]]
    static inline bool StartsWith(const std::string& string, const std::string& prefix) noexcept {
        return string.rfind(prefix, 0) == 0;
    }

    [[nodiscard]]
    static int ParseInt(const std::string& string, int fallback = 0) noexcept {
        int value = fallback;
        std::from_chars(string.data(), string.data() + string.size(), value);

        return value;
    }
}

#pragma region Commands

void UciHandler::commandStop() {
    stopCurrentSearch();
}

void UciHandler::commandUci() const {
    std::cout
        // id
        << "id name " << Chess::EngineName << std::endl
        << "id author Krishiv" << std::endl
        // options
        << "option name Move Overhead type spin default " << m_Engine.GetMoveOverhead() << " min 0 max 500" << std::endl
        << "option name Max Ponder Time type spin default " << m_Engine.GetMaxPonderTime() << " min 0 max 3600000" << std::endl
        << "option name Threads type spin default " << m_Engine.GetThreads() << " min 1 max 128" << std::endl
        << "option name Hash type spin default " << m_Engine.GetHashSize() << " min 1 max 1024" << std::endl
        << "option name SyzygyPath type string default <empty>" << std::endl
        << "option name UCI_ShowWDL type check default false" << std::endl
        << "option name Clear Hash type button" << std::endl
        << "option name Minimum Thinking Time type spin default " << m_Engine.GetMinimumThinkingTime() << " min 0 max 5000" << std::endl
        << "option name Ponder type check default false" << std::endl
        << "option name OwnBook type check default false" << std::endl
        << "option name CatchAll type check default " << (m_Engine.GetCatchAll() ? "true" : "false") << std::endl
        // handshake
        << "uciok" << std::endl;
}

void UciHandler::commandIsReady() {
    m_Engine.Prepare();

    std::cout << "readyok" << std::endl;
}

void UciHandler::commandUciNewGame() {
    stopCurrentSearch();

    m_Engine.NewGame();
    {
        std::lock_guard lock(m_Mutex);
        m_Clock.Reset();
    }
    m_Game.Reset(Chess::Board());
}

void UciHandler::commandPosition(const std::string& command) {
    // our own ponder keeps going, the next go may be for that very position
    if (!searchingSilently()) stopCurrentSearch();

    const std::vector<std::string> tokens = Utils::Tokenize(command);

    // skip the "position" token
    unsigned int currentToken = 1u;

    const auto hasToken = [&]() -> bool { return currentToken < tokens.size(); };
    const auto consumeToken = [&]() -> const std::string& { return tokens[currentToken++]; };

    if (!hasToken()) {
        std::cerr << "Invalid usage of position command: \"" << command << "\"" << std::endl;
        return;
    }

    // load starting state

    if (consumeToken() == "fen") {
        std::string fen;

        for (int i = 0; i < 6; ++i) {
            if (!hasToken()) {
                std::cerr << "Invalid FEN\n"; return;
            }

            fen += consumeToken();
            if (i < 5) fen += " ";
        }

        const std::optional<Chess::Placement> placement = Chess::Notation::ParseFen(fen);

        if (!placement || !Chess::Notation::IsPlausible(*placement)) {
            std::cerr << "Invalid FEN\n"; return;
        }

        m_Game.Reset(Chess::Board(*placement));
    } else {
        m_Game.Reset(Chess::Board());
    }

    // play the moves if any
    if (hasToken() && consumeToken() == "moves") {
        while (hasToken()) doUciMove(consumeToken());
    }
}

void UciHandler::commandGo(const std::string& command) {
    GoParams params = parseGoParams(command);

    // "go ponder" clocks are not from our turn yet
    if (!params.Ponder && !params.Infinite && !params.Perft) {
        std::lock_guard lock(m_Mutex);

        m_Clock.Observe(m_Game.GetBoard(), params.Time);
        m_ClockStart = std::chrono::steady_clock::now();
    }

    if (activatePonder(params)) return;

    stopCurrentSearch();

    const Chess::PieceColor sideToMove = m_Game.GetBoard().GetSideToMove();

    m_Engine.SetEngineColor(sideToMove);

    std::shared_ptr<Chess::PonderControl> control;

    {
        std::lock_guard lock(m_Mutex);

        // a go ponder search stays quiet until ponderhit or stop
        if (params.Ponder) control = std::make_shared<Chess::PonderControl>();

        m_Ponder = control;
        m_PonderGame = m_Game;
        m_PonderParams = params;
        m_Silent = false;
    }

    m_SearchThread = std::jthread([this, game = m_Game, params, control, ownBook = Options::OwnBook, ponder = Options::Ponder](std::stop_token stop) -> void {
        runSearch(game, params, control, ownBook, ponder, stop);
    });
}

// the running ponder search is for this very position: keep it, don't start over
bool UciHandler::activatePonder(const GoParams& params) {
    if (params.Perft || params.Infinite || params.Depth > 0) return false;

    std::lock_guard lock(m_Mutex);

    if (!m_Silent || !m_Ponder || !m_PonderGame.Matches(m_Game)) return false;

    m_Silent = false;
    m_PonderParams = params;

    if (!m_LastInfo.empty()) std::cout << m_LastInfo << std::endl;

    // "go ponder" still waits for ponderhit
    if (!params.Ponder) m_Engine.PonderHitByClock(*m_Ponder, m_PonderGame, params.Time);

    return true;
}

void UciHandler::commandPonderHit() {
    std::lock_guard lock(m_Mutex);

    if (!m_Ponder || m_Silent) return;

    // our clock starts now
    m_Clock.Observe(m_PonderGame.GetBoard(), m_PonderParams.Time);
    m_ClockStart = std::chrono::steady_clock::now();

    m_Engine.PonderHitByClock(*m_Ponder, m_PonderGame, m_PonderParams.Time);
}

bool UciHandler::searchingSilently() {
    std::lock_guard lock(m_Mutex);
    return m_Silent;
}

void UciHandler::runSearch(Chess::Game game, GoParams params, std::shared_ptr<Chess::PonderControl> control, bool ownBook, bool ponder, std::stop_token stop) {
    if (params.Perft) {
        uint64_t total = 0ull;

        if (params.Depth >= 1) {
            for (const auto& [move, nodes] : Chess::MoveGen::Divide(game.GetBoard(), params.Depth)) {
                std::cout << Chess::Notation::ToUci(move) << ": " << nodes << "\n";
                total += nodes;
            }
        }

        std::cout << "\nNodes searched: " << total << std::endl;
        return;
    }

    while (true) {
        Chess::Move bestMove;

        if (control) {
            bestMove = m_Engine.Ponder(game, *control, ownBook, stop);
        } else if (params.Infinite) {
            bestMove = m_Engine.FindBestMoveByFixedTime(game, std::numeric_limits<int>::max(), false, stop);
        } else if (params.Depth > 0) {
            bestMove = m_Engine.FindBestMoveByDepth(game, params.Depth, ownBook, stop);
        } else {
            bestMove = m_Engine.FindBestMoveByClock(game, params.Time, ownBook, stop);
        }

        Chess::Game next = game;
        if (bestMove) next.DoMove(bestMove);

        Chess::Move reply;
        if (ponder && bestMove) reply = m_Engine.PredictReply(next);

        {
            std::lock_guard lock(m_Mutex);

            // our own ponder, never asked for
            if (m_Silent) return;

            std::cout << "bestmove " << Chess::Notation::ToUci(bestMove);
            if (reply) std::cout << " ponder " << Chess::Notation::ToUci(reply);
            std::cout << std::endl;

            m_Clock.Moved(static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - m_ClockStart).count()));

            m_Ponder.reset();
            m_LastInfo.clear();

            if (!ponder || !bestMove || params.Infinite || stop.stop_requested()) return;

            // from here on a new position or go may already be arriving
            m_Silent = true;
        }

        // nothing in the table (book move): a quick look finds a likely reply
        if (!reply && next.GetBoard().HasAnyLegalMoves()) reply = m_Engine.FindBestMoveByDepth(next, 6, false, stop);

        if (!reply) return;

        next.DoMove(reply);

        if (next.GetOutcome() != Chess::Outcome::Ongoing) return;

        std::lock_guard lock(m_Mutex);

        if (stop.stop_requested()) return;

        game = std::move(next);
        control = std::make_shared<Chess::PonderControl>();

        m_Ponder = control;
        m_PonderGame = game;
        m_LastInfo.clear();
    }
}

void UciHandler::commandSetOption(const std::string& command) {
    const std::vector<std::string> tokens = Utils::Tokenize(command);

    std::string name;
    std::string value;

    enum class ReadMode {
        Name, Value, None
    };

    ReadMode mode = ReadMode::None;

    for (std::size_t i = 1; i < tokens.size(); ++i) {
        const std::string& token = tokens[i];

        if (token == "name") {
            mode = ReadMode::Name;
            continue;
        }

        if (token == "value") {
            mode = ReadMode::Value;
            continue;
        }

        if (mode == ReadMode::Name) {
            if (!name.empty()) name += " ";
            name += token;
        } else if (mode == ReadMode::Value) {
            if (!value.empty()) value += " ";
            value += token;
        }
    }

    // apply options
    if (name == "Hash") {
        m_Engine.SetHashSize(Utils::ParseInt(value, 128));
    }

    else if (name == "Threads") {
        m_Engine.SetThreads(Utils::ParseInt(value, 1));
    }

    else if (name == "Ponder") {
        Options::Ponder = value == "true";

        if (!Options::Ponder && searchingSilently()) stopCurrentSearch();
    }

    else if (name == "OwnBook") {
        Options::OwnBook = value == "true";
    }

    else if (name == "CatchAll") {
        m_Engine.SetCatchAll(value == "true");
    }

    else if (name == "Clear Hash") {
        m_Engine.ClearHash();
    }

    else if (name == "Max Ponder Time") {
        m_Engine.SetMaxPonderTime(Utils::ParseInt(value, Chess::DefaultMaxPonderTime));
    }

    else if (name == "Move Overhead") {
        m_Engine.SetMoveOverhead(Utils::ParseInt(value, Chess::DefaultMoveOverhead));
    }

    else if (name == "Minimum Thinking Time") {
        m_Engine.SetMinimumThinkingTime(Utils::ParseInt(value, Chess::DefaultMinimumThinkingTime));
    }
}

void UciHandler::commandFlip() {
    stopCurrentSearch();

    Chess::Board board = m_Game.GetBoard();
    board.FlipSideToMove();

    m_Game.Reset(board);
}

void UciHandler::commandDebug() const {
    std::cout << Chess::Notation::Describe(m_Game.GetBoard()) << std::flush;
}

#pragma region Methods

UciHandler::UciHandler() {
    Options::Ponder = false;
    Options::OwnBook = false;

    m_Engine.SetInfoCallback([this](const Chess::SearchInfo& info) {
        std::ostringstream line;

        line << "info depth " << info.Depth << " seldepth " << info.SelDepth << " score ";

        if (info.Mate) line << "mate " << *info.Mate;
        else line << "cp " << info.Score;

        const uint64_t nps = info.Nodes * 1000ull / static_cast<uint64_t>(info.TimeMs);

        line << " nodes " << info.Nodes << " nps " << nps << " time " << info.TimeMs << " pv " << Chess::Notation::ToUci(info.BestMove);

        // comes from the search thread, don't interleave with bestmove
        std::lock_guard lock(m_Mutex);

        // kept while silent, shown if the pondered position happens
        if (m_Silent) m_LastInfo = line.str();
        else std::cout << line.str() << std::endl;
    });
}

UciHandler::~UciHandler() {
    stopCurrentSearch();
}

void UciHandler::HandleCommand(const std::string& command) {
    // searches run on their own thread, so stop and ponderhit can arrive meanwhile
    if (command == "stop") {
        commandStop();
    }

    else if (command == "ponderhit") {
        commandPonderHit();
    }

    else if (command == "uci") {
        commandUci();
    }

    else if (command == "isready") {
        commandIsReady();
    }

    else if (command == "ucinewgame") {
        commandUciNewGame();
    }

    else if (Utils::StartsWith(command, "position ")) {
        commandPosition(command);
    }

    else if (command == "go" || Utils::StartsWith(command, "go ")) {
        commandGo(command);
    }

    else if (Utils::StartsWith(command, "setoption ")) {
        commandSetOption(command);
    }

    else if (command == "flip") {
        commandFlip();
    }

    else if (command == "d") {
        commandDebug();
    }

    else {
        std::cerr << "Invalid UCI: unknown command received: \"" << command << "\"" << std::endl;
    }
}

void UciHandler::stopCurrentSearch() {
    if (!m_SearchThread.joinable()) return;

    m_SearchThread.request_stop();
    m_SearchThread.join();

    std::lock_guard lock(m_Mutex);
    m_Ponder.reset();
    m_Silent = false;
    m_LastInfo.clear();
}

void UciHandler::doUciMove(const std::string& uci) {
    if (const std::optional<Chess::Move> move = Chess::Notation::ParseUci(m_Game.GetBoard(), uci)) {
        m_Game.DoMove(*move);
    } else {
        std::cerr << "Invalid move: \"" << uci << "\"" << std::endl;
    }
}

UciHandler::GoParams UciHandler::parseGoParams(const std::string& command) const {
    const std::vector<std::string> tokens = Utils::Tokenize(command);

    // skip the "go" token
    unsigned int currentToken = 1u;

    static const std::string Missing;
    const auto consumeToken = [&]() -> const std::string& { return currentToken < tokens.size() ? tokens[currentToken++] : Missing; };

    GoParams params;

    while (currentToken < tokens.size()) {
        const std::string& token = consumeToken();

        if (token == "wtime") params.Time.Wtime = std::max(0, Utils::ParseInt(consumeToken(), params.Time.Wtime));
        else if (token == "btime") params.Time.Btime = std::max(0, Utils::ParseInt(consumeToken(), params.Time.Btime));
        else if (token == "winc") params.Time.Winc = Utils::ParseInt(consumeToken(), params.Time.Winc);
        else if (token == "binc") params.Time.Binc = Utils::ParseInt(consumeToken(), params.Time.Binc);
        else if (token == "movestogo") params.Time.Movestogo = Utils::ParseInt(consumeToken(), params.Time.Movestogo);
        else if (token == "movetime") params.Time.Movetime = Utils::ParseInt(consumeToken(), params.Time.Movetime);
        else if (token == "depth") params.Depth = Utils::ParseInt(consumeToken(), params.Depth);
        else if (token == "infinite") params.Infinite = true;
        else if (token == "ponder") params.Ponder = true;
        else if (token == "perft") {
            params.Depth = Utils::ParseInt(consumeToken(), params.Depth); params.Perft = true;
        }
    }

    return params;
}
