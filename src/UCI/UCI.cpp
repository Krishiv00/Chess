#include <charconv>
#include <cmath>
#include <limits>
#include <vector>

#include "UCI/UCI.hpp"

#include "Chess/Eval.hpp"
#include "Chess/MoveGen.hpp"

// --------- Utils ---------

namespace Utils {
    [[nodiscard]]
    static std::vector<std::string> Tokenize(const std::string& string, char sep = ' ') {
        std::vector<std::string> splitted;

        std::string buffer;
        buffer.reserve(string.size());

        for (const char c : string) {
            if (c == sep) {
                if (!buffer.empty()) {
                    splitted.push_back(buffer);
                    buffer.clear();
                }
            } else {
                buffer.push_back(c);
            }
        }

        if (!buffer.empty()) splitted.push_back(buffer);

        return splitted;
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

// --------- Commands ---------

void UciHandler::command_stop() {
    stopCurrentSearch();
}

void UciHandler::command_uci() const {
    Options::Ponder = false;
    Options::OwnBook = true;
    Options::MoveOverhead = 10;
    Options::MinimumThinkingTime = 30;

    std::cout
        // Bio
        << "id name " << Chess::EngineName << std::endl
        << "id author Krishiv" << std::endl
        // Expose options
        << "option name Move Overhead type spin default " << Options::MoveOverhead << " min 0 max 500" << std::endl
        << "option name Threads type spin default " << m_Engine.GetThreads() << " min 1 max 4" << std::endl
        << "option name Hash type spin default " << m_Engine.GetHashSize() << " min 1 max 1024" << std::endl
        << "option name SyzygyPath type string default <empty>" << std::endl
        << "option name UCI_ShowWDL type check default false" << std::endl
        << "option name Clear Hash type button" << std::endl
        << "option name Minimum Thinking Time type spin default " << Options::MinimumThinkingTime << " min 0 max 5000" << std::endl
        << "option name Ponder type check default " << (Options::Ponder ? "true" : "false") << std::endl
        << "option name OwnBook type check default " << (Options::OwnBook ? "true" : "false") << std::endl
        << "option name CatchAll type check default " << (m_Engine.GetCatchAll() ? "true" : "false") << std::endl
        // Complete Handshake
        << "uciok" << std::endl;
}

void UciHandler::command_isready() const {
    std::cout << "readyok" << std::endl;
}

void UciHandler::command_ucinewgame() {
    stopCurrentSearch();

    m_Engine.NewGame();
    m_Game.Reset(Chess::Board());
}

void UciHandler::command_position(const std::string& command) {
    stopCurrentSearch();

    const std::vector<std::string> tokens = Utils::Tokenize(command);

    // start after the "position" token
    unsigned int currentToken = 1u;

    const auto HasToken = [&]() -> bool { return currentToken < tokens.size(); };
    const auto ConsumeToken = [&]() -> const std::string& { return tokens[currentToken++]; };

    if (!HasToken()) {
        std::cerr << "Invalid usage of position command: \"" << command << "\"" << std::endl;
        return;
    }

    // load starting state

    if (ConsumeToken() == "fen") {
        std::string fen;

        for (int i = 0; i < 6; ++i) {
            if (!HasToken()) {
                std::cerr << "Invalid FEN\n"; return;
            }

            fen += ConsumeToken();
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

    // do all moves (if any)
    if (HasToken() && ConsumeToken() == "moves") {
        while (HasToken()) doUciMove(ConsumeToken());
    }
}

void UciHandler::command_go(const std::string& command) {
    stopCurrentSearch();

    const GoParams params = parseGoParams(command);
    const Chess::PieceColor sideToMove = m_Game.GetBoard().GetSideToMove();

    m_Engine.SetEngineColor(sideToMove);

    // clear hash if engine color has changed this game
    // since hash values are misleading now
    if (m_Engine.GetCatchAll()) {
        if (sideToMove != m_LastEngineColor) {
            m_Engine.ClearHash();
        }

        m_LastEngineColor = sideToMove;
    }

    if (
        m_Engine.GetCatchAll() &&
        (sideToMove == Chess::PieceColor::Black ? params.Btime : params.Wtime) <= 10000
    ) {
        m_Engine.SetCatchAll(false);
        m_Engine.ClearHash();
    }

    const ThinkTime thinkTime = computeThinkTime(params);

    m_SearchThread = std::jthread([this, game = m_Game, params, thinkTime, ownBook = Options::OwnBook, ponder = Options::Ponder](std::stop_token stop) -> void {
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

        Chess::Move bestMove;

        if (params.Infinite) {
            bestMove = m_Engine.FindBestMoveByTime(game, std::numeric_limits<int>::max(), false, stop);
        } else if (params.Depth > 0) {
            bestMove = m_Engine.FindBestMoveByDepth(game, params.Depth, ownBook, stop);
        } else {
            bestMove = m_Engine.FindBestMoveByTime(game, thinkTime.Soft, ownBook, stop, thinkTime.Hard);
        }

        std::cout << "bestmove " << Chess::Notation::ToUci(bestMove) << std::endl;

        if (ponder) {
            // keep thinking about the reply until the next command stops it
            Chess::Game ponderGame = game;
            if (bestMove) ponderGame.DoMove(bestMove);

            (void)m_Engine.FindBestMoveByTime(ponderGame, std::numeric_limits<int>::max(), false, stop);
        }
    });
}

void UciHandler::command_setoption(const std::string& command) {
    const std::vector<std::string> tokens = Utils::Tokenize(command);

    std::string name;
    std::string value;

    enum class ReadMode {
        Name, Value, None
    };

    ReadMode mode = ReadMode::None;

    for (size_t i = 1; i < tokens.size(); ++i) {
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
    }

    else if (name == "OwnBook") {
        Options::OwnBook = value == "true";
    }

    else if (name == "CatchAll") {
        m_Engine.SetCatchAll(value == "true");
        m_Engine.ClearHash();
    }

    else if (name == "Clear Hash") {
        m_Engine.ClearHash();
    }

    else if (name == "Move Overhead") {
        Options::MoveOverhead = Utils::ParseInt(value, 10);
    }

    else if (name == "Contempt") {
        m_Engine.SetContempt(Utils::ParseInt(value, m_Engine.GetContempt()));
    }

    else if (name == "Minimum Thinking Time") {
        Options::MinimumThinkingTime = Utils::ParseInt(value, 30);
    }
}

void UciHandler::command_flip() {
    Chess::Board board = m_Game.GetBoard();
    board.FlipSideToMove();

    m_Game.Reset(board);
}

void UciHandler::command_debug() const {
    std::cout << Chess::Notation::Describe(m_Game.GetBoard()) << std::flush;
}

// --------- Methods ---------

UciHandler::UciHandler() {
    m_Engine.SetInfoCallback([](const Chess::SearchInfo& info) {
        std::cout << "info depth " << info.Depth << " seldepth " << info.SelDepth << " score ";

        if (info.Mate) std::cout << "mate " << *info.Mate;
        else std::cout << "cp " << info.Score;

        const uint64_t nps = info.Nodes * 1000ull / static_cast<uint64_t>(info.TimeMs);

        std::cout << " nodes " << info.Nodes << " nps " << nps << " time " << info.TimeMs
            << " pv " << Chess::Notation::ToUci(info.BestMove) << std::endl;
    });
}

UciHandler::~UciHandler() {
    stopCurrentSearch();
}

void UciHandler::HandleCommand(const std::string& command) {
    if (command == "stop") {
        command_stop();
    }

    else if (command == "uci") {
        command_uci();
    }

    else if (command == "isready") {
        command_isready();
    }

    else if (command == "ucinewgame") {
        command_ucinewgame();
    }

    else if (Utils::StartsWith(command, "position ")) {
        command_position(command);
    }

    else if (Utils::StartsWith(command, "go ")) {
        command_go(command);
    }

    else if (Utils::StartsWith(command, "setoption ")) {
        command_setoption(command);
    }

    else if (command == "flip") {
        command_flip();
    }

    else if (command == "d") {
        command_debug();
    }

    else {
        std::cerr << "Invalid UCI: un-known command received: \"" << command << "\"" << std::endl;
    }
}

void UciHandler::stopCurrentSearch() {
    if (!m_SearchThread.joinable()) return;

    m_SearchThread.request_stop();
    m_SearchThread.join();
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

    // start after the "go" token
    unsigned int currentToken = 1u;

    static const std::string Missing;
    const auto ConsumeToken = [&]() -> const std::string& { return currentToken < tokens.size() ? tokens[currentToken++] : Missing; };

    GoParams params;

    while (currentToken < tokens.size()) {
        const std::string& token = ConsumeToken();

        if (token == "wtime") params.Wtime = Utils::ParseInt(ConsumeToken(), params.Wtime);
        else if (token == "btime") params.Btime = Utils::ParseInt(ConsumeToken(), params.Btime);
        else if (token == "winc") params.Winc = Utils::ParseInt(ConsumeToken(), params.Winc);
        else if (token == "binc") params.Binc = Utils::ParseInt(ConsumeToken(), params.Binc);
        else if (token == "movestogo")params.Movestogo = Utils::ParseInt(ConsumeToken(), params.Movestogo);
        else if (token == "movetime") params.Movetime = Utils::ParseInt(ConsumeToken(), params.Movetime);
        else if (token == "depth") params.Depth = Utils::ParseInt(ConsumeToken(), params.Depth);
        else if (token == "infinite") params.Infinite = true;
        else if (token == "perft") {
            params.Depth = Utils::ParseInt(ConsumeToken(), params.Depth); params.Perft = true;
        }
    }

    return params;
}

UciHandler::ThinkTime UciHandler::computeThinkTime(const GoParams& params) const {
    if (params.Movetime > 0) {
        return {params.Movetime, params.Movetime};
    }

    const Chess::Board& board = m_Game.GetBoard();
    const bool isBlack = board.GetSideToMove() == Chess::PieceColor::Black;

    const int rawRemaining = isBlack ? params.Btime : params.Wtime;
    const int increment = std::max(0, isBlack ? params.Binc : params.Winc);

    if (rawRemaining < 0) {
        const int fixed = std::max<int>(Options::MinimumThinkingTime, 1000);
        return {fixed, fixed};
    }

    const int safetyReserve = std::clamp(rawRemaining / 20, 10, 1000);
    const int remaining = std::max(0, rawRemaining - Options::MoveOverhead - safetyReserve);

    if (remaining <= 0) {
        const int panic = std::clamp(rawRemaining / 2, 1, 50);
        return {panic, panic};
    }

    int movesToGo;

    if (params.Movestogo > 0) {
        movesToGo = params.Movestogo;
    } else {
        const int movesPlayed = board.GetFullMoveNumber() - 1;
        movesToGo = std::max(50 - movesPlayed, 17);
    }

    movesToGo = std::max(movesToGo, 1);
    const bool nearingControl = params.Movestogo > 0 && movesToGo <= 3;

    double idealMs = static_cast<double>(remaining) / (movesToGo + std::min(movesToGo, 5)) + increment * 0.75;

    // the middlegame is where thinking pays off most, openings and bare endgames get less
    const double material = 1.0 - Chess::Eval::EndgameWeight(board);
    idealMs *= 0.85 + 0.45 * 4.0 * material * (1.0 - material);

    // a clock lead can be spent, a clock deficit has to be protected
    const int opponentRaw = isBlack ? params.Wtime : params.Btime;
    const int opponentIncrement = std::max(0, isBlack ? params.Winc : params.Binc);

    if (opponentRaw > 0) {
        const double ours = rawRemaining + 30.0 * increment;
        const double theirs = opponentRaw + 30.0 * opponentIncrement;

        idealMs *= std::clamp(1.0 + 0.2 * std::log2(ours / theirs), 0.8, 1.25);
    }

    const double maxMs = remaining * (nearingControl ? 0.5 : 0.33) + increment * 0.5;
    const int ceiling = std::max(1, static_cast<int>(std::min<double>(maxMs, remaining)));

    const int floorMs = std::min<int>(Options::MinimumThinkingTime, remaining / 4);
    const int soft = std::clamp(static_cast<int>(idealMs), std::max(1, floorMs), ceiling);
    const int hard = std::clamp(static_cast<int>(idealMs * 3.0), soft, ceiling);

    return {soft, hard};
}
