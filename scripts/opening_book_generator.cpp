#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "../include/Chess/Chess.hpp"

struct BookEntry {
    uint64_t Hash;
    uint8_t StartSquare;
    uint8_t TargetSquare;
    uint16_t Flag;
};

struct OpeningEntry {
    uint64_t Hash;
    std::string Name;
    unsigned int Plies;
    uint64_t Pawns[2];
    int Pieces[2];
};

static std::vector<BookEntry> s_BookEntries;
static std::vector<OpeningEntry> s_OpeningEntries;

// plies in the longest line, the book is never probed past this
static unsigned int s_MaxPly = 0u;

[[nodiscard]]
static std::string StripAnnotations(std::string san) {
    while (!san.empty() && (san.back() == '+' || san.back() == '#' || san.back() == '!' || san.back() == '?')) san.pop_back();

    return san;
}

[[nodiscard]]
static std::optional<Chess::Move> ParseMove(const Chess::Board& board, const std::string& token) {
    if (const std::optional<Chess::Move> uci = Chess::Notation::ParseUci(board, token)) return uci;

    const std::string wanted = StripAnnotations(token);

    for (const Chess::Move move : board.GetLegalMoves()) {
        if (StripAnnotations(Chess::Notation::ToSan(board, move)) == wanted) return move;
    }

    return std::nullopt;
}

// how far ahead to look for a forced mate, counted in the attacker's moves
static constexpr int MateDepth = 3;

[[nodiscard]]
static bool IsMate(const Chess::Board& board, const Chess::Move move) {
    return Chess::Notation::ToSan(board, move).find('#') != std::string::npos;
}

[[nodiscard]]
static bool HasForcedMate(const Chess::Game& game, int depth);

[[nodiscard]]
static bool EveryReplyGetsMated(const Chess::Game& game, int depth) {
    for (const Chess::Move reply : game.GetBoard().GetLegalMoves()) {
        Chess::Game next = game;
        next.DoMove(reply);

        if (!HasForcedMate(next, depth)) return false;
    }

    return true;
}

[[nodiscard]]
static bool HasForcedMate(const Chess::Game& game, int depth) {
    for (const Chess::Move move : game.GetBoard().GetLegalMoves()) {
        const std::string san = Chess::Notation::ToSan(game.GetBoard(), move);

        if (san.find('#') != std::string::npos) return true;
        if (depth <= 1 || san.find('+') == std::string::npos) continue;

        Chess::Game next = game;
        next.DoMove(move);

        if (EveryReplyGetsMated(next, depth - 1)) return true;
    }

    return false;
}

static void AddLine(std::string_view name, const std::string& moves) {
    Chess::Game game;

    std::istringstream iss(moves);
    std::string token;

    unsigned int numMovesAdded = 0u;
    bool complete = true;

    std::vector<BookEntry> lineEntries;
    std::vector<bool> allowsMate;
    bool endsInMate = false;

    while (iss >> token) {
        if (std::isdigit(static_cast<unsigned char>(token[0]))) continue; // move number

        const std::optional<Chess::Move> move = ParseMove(game.GetBoard(), token);

        // illegal move: keep the legal part of the line
        if (!move) {
            complete = false;
            break;
        }

        endsInMate = IsMate(game.GetBoard(), *move);

        lineEntries.emplace_back(
            game.GetBoard().GetHash(),
            move->StartingSquare, move->TargetSquare,
            static_cast<uint16_t>(move->Flag)
        );

        ++numMovesAdded;

        game.DoMove(*move);

        allowsMate.push_back(HasForcedMate(game, MateDepth));
    }

    // skip moves that allow a forced mate and, in mated lines, the loser's moves
    for (std::size_t i = 0; i < lineEntries.size(); ++i) {
        const bool loserMove = endsInMate && (i % 2u) != ((lineEntries.size() - 1u) % 2u);
        if (!loserMove && !allowsMate[i]) s_BookEntries.push_back(lineEntries[i]);
    }

    s_MaxPly = std::max(s_MaxPly, numMovesAdded);

    if (!complete || numMovesAdded == 0u) return;

    const Chess::Board& board = game.GetBoard();

    OpeningEntry entry{board.GetHash(), std::string(name), numMovesAdded, {}, {}};
    for (int color = 0; color < 2; ++color) {
        entry.Pawns[color] = board.GetPieceMask(color * 6);
        entry.Pieces[color] = Chess::NumBitsOn(board.GetOccupancyMap(static_cast<Chess::PieceColor>(color)));
    }

    s_OpeningEntries.push_back(std::move(entry));
}

[[nodiscard]]
static std::vector<std::string> SplitTabs(const std::string& line) {
    std::vector<std::string> fields;
    std::istringstream stream(line);
    std::string field;

    while (std::getline(stream, field, '\t')) fields.push_back(field);

    return fields;
}

[[nodiscard]]
static std::string Lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
        [](unsigned char c) -> char {
            return static_cast<char>(std::tolower(c));
        }
    );

    return text;
}

[[nodiscard]]
static std::optional<std::size_t> FindColumn(const std::vector<std::string>& header, std::initializer_list<std::string_view> names) {
    for (const std::string_view name : names) {
        for (std::size_t i = 0; i < header.size(); ++i) {
            if (Lower(header[i]) == name) return i;
        }
    }

    return std::nullopt;
}

[[nodiscard]]
static bool LoadOpenings(const std::string& path) {
    std::ifstream file(path);

    if (!file) {
        std::cerr << "ERROR: cannot open " << path << std::endl;
        return false;
    }

    std::string line;
    std::getline(file, line);

    if (line.starts_with("\xEF\xBB\xBF")) line.erase(0, 3);
    if (!line.empty() && line.back() == '\r') line.pop_back();

    const std::vector<std::string> header = SplitTabs(line);

    const std::optional<std::size_t> nameColumn = FindColumn(header, {"name"});
    const std::optional<std::size_t> movesColumn = FindColumn(header, {"uci", "pgn", "moves"});

    if (!nameColumn || !movesColumn) {
        std::cerr << "ERROR: " << path << " needs a header with a name column and a uci, pgn or moves column" << std::endl;
        return false;
    }

    const std::size_t numColumns = std::max(*nameColumn, *movesColumn) + 1u;

    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;

        const std::vector<std::string> fields = SplitTabs(line);

        if (fields.size() < numColumns) {
            std::cerr << "Row skipped, too few columns: " << line << std::endl;
            continue;
        }

        AddLine(fields[*nameColumn], fields[*movesColumn]);
    }

    return true;
}

static std::string Escape(const std::string& text) {
    std::string escaped;

    for (const char c : text) {
        if (c == '"' || c == '\\') escaped.push_back('\\');
        escaped.push_back(c);
    }

    return escaped;
}

static void WriteMoves(std::ostream& out) {
    std::sort(s_BookEntries.begin(), s_BookEntries.end(),
        [](const BookEntry& a, const BookEntry& b) -> bool {
            if (a.Hash != b.Hash) return a.Hash < b.Hash;
            if (a.StartSquare != b.StartSquare) return a.StartSquare < b.StartSquare;
            return a.TargetSquare < b.TargetSquare;
        }
    );

    const auto last = std::unique(s_BookEntries.begin(), s_BookEntries.end(),
        [](const BookEntry& a, const BookEntry& b) -> bool {
            return (
                a.Hash == b.Hash &&
                a.StartSquare == b.StartSquare &&
                a.TargetSquare == b.TargetSquare
            );
        }
    );

    s_BookEntries.erase(last, s_BookEntries.end());

    const std::size_t numEntries = s_BookEntries.size();

    // entry 0 is metadata, not a move: Flag holds the longest line in plies
    out << "{0x0, 0, 0, " << s_MaxPly << "},\n";

    for (std::size_t i = 0; i < numEntries; ++i) {
        const BookEntry& e = s_BookEntries[i];

        out << "{0x" << std::hex << e.Hash << std::dec
            << ", " << +e.StartSquare
            << ", " << +e.TargetSquare
            << ", " << e.Flag << "},\n";
    }

    std::cerr << "Total entries: " << numEntries << std::endl;
    std::cerr << "Longest line: " << s_MaxPly << " plies" << std::endl;
}

static void WriteOpenings(std::ostream& out) {
    std::stable_sort(s_OpeningEntries.begin(), s_OpeningEntries.end(),
        [](const OpeningEntry& a, const OpeningEntry& b) -> bool {
            if (a.Hash != b.Hash) return a.Hash < b.Hash;
            return a.Plies > b.Plies;
        }
    );

    const auto last = std::unique(s_OpeningEntries.begin(), s_OpeningEntries.end(),
        [](const OpeningEntry& a, const OpeningEntry& b) -> bool {
            return a.Hash == b.Hash;
        }
    );

    s_OpeningEntries.erase(last, s_OpeningEntries.end());

    for (const OpeningEntry& e : s_OpeningEntries) {
        out << "{0x" << std::hex << e.Hash << std::dec << ", \"" << Escape(e.Name) << "\""
            << ", {0x" << std::hex << e.Pawns[0] << ", 0x" << e.Pawns[1] << std::dec
            << "}, {" << e.Pieces[0] << ", " << e.Pieces[1] << "}},\n";
    }

    std::cerr << "Total openings: " << s_OpeningEntries.size() << std::endl;
}

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "usage: book <Openings.tsv> <output directory>" << std::endl;
        return 1;
    }

    const std::filesystem::path directory = argv[2];

    std::ofstream moves(directory / "BookMoves.inc");
    std::ofstream openings(directory / "Openings.inc");

    if (!moves || !openings) {
        std::cerr << "ERROR: cannot open output files in " << directory << std::endl;
        return 1;
    }

    Chess::Init();

    if (!LoadOpenings(argv[1])) return 1;

    WriteMoves(moves);
    WriteOpenings(openings);

    std::cerr << "Opening book generated successfully!" << std::endl;

    return 0;
}
