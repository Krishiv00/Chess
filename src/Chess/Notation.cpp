#include "Chess/Notation.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdio>

#include "Chess/MoveGen.hpp"

using namespace Chess;

#pragma region Helpers

[[nodiscard]]
static std::vector<std::string_view> Split(std::string_view text) {
    std::vector<std::string_view> fields;

    std::size_t start = 0;

    while (start < text.size()) {
        while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start]))) ++start;
        if (start >= text.size()) break;

        std::size_t end = start;
        while (end < text.size() && !std::isspace(static_cast<unsigned char>(text[end]))) ++end;

        fields.push_back(text.substr(start, end - start));
        start = end;
    }

    return fields;
}

[[nodiscard]]
static std::optional<int> ParseNumber(std::string_view text) {
    if (text.empty() || text.size() > 5) return std::nullopt;

    int value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);

    if (error != std::errc() || end != text.data() + text.size() || value < 0) return std::nullopt;

    return value;
}

[[nodiscard]]
static char FileChar(int sq) noexcept {
    return static_cast<char>('a' + ToFile(sq));
}

[[nodiscard]]
static char RankChar(int sq) noexcept {
    return static_cast<char>('1' + (Ranks - 1 - ToRank(sq)));
}

[[nodiscard]]
static std::optional<int> ParseSquare(char file, char rank) noexcept {
    if (file < 'a' || file > 'h' || rank < '1' || rank > '8') return std::nullopt;

    return To2DIndex(Ranks - 1 - (rank - '1'), file - 'a');
}

[[nodiscard]]
static std::optional<PieceType> PieceFromChar(char c) noexcept {
    switch (std::tolower(static_cast<unsigned char>(c))) {
    case 'p': return PieceType::Pawn;
    case 'b': return PieceType::Bishop;
    case 'n': return PieceType::Knight;
    case 'r': return PieceType::Rook;
    case 'q': return PieceType::Queen;
    case 'k': return PieceType::King;
    default: return std::nullopt;
    }
}

std::string Notation::SquareName(int sq) {
    return std::string{FileChar(sq), RankChar(sq)};
}

#pragma region Fen

[[nodiscard]]
static bool ParsePlacement(std::string_view text, Placement& placement) {
    int rank = 0, file = 0, whiteKings = 0, blackKings = 0;

    for (std::size_t i = 0; i <= text.size(); ++i) {
        const char c = i < text.size() ? text[i] : '/';

        if (c == '/') {
            if (file != Files) return false;

            file = 0;
            if (++rank > Ranks) return false;
        } else if (c >= '1' && c <= '8') {
            file += c - '0';
            if (file > Files) return false;
        } else if (const std::optional<PieceType> type = PieceFromChar(c)) {
            if (rank >= Ranks || file >= Files) return false;

            const PieceColor color = std::isupper(static_cast<unsigned char>(c)) ? PieceColor::White : PieceColor::Black;

            if (*type == PieceType::King) ++(color == PieceColor::White ? whiteKings : blackKings);

            placement.Squares[To2DIndex(rank, file++)] = Piece(*type, color);
        } else {
            return false;
        }
    }

    return rank == Ranks && whiteKings == 1 && blackKings == 1;
}

std::optional<Placement> Notation::ParseFen(std::string_view text) {
    const std::vector<std::string_view> fields = Split(text);

    // everything after the side to move is optional
    if (fields.size() < 2 || fields.size() > 6) return std::nullopt;

    Placement placement;

    if (!ParsePlacement(fields[0], placement)) return std::nullopt;

    if (fields[1] != "w" && fields[1] != "b") return std::nullopt;
    placement.SideToMove = fields[1] == "b" ? PieceColor::Black : PieceColor::White;

    if (fields.size() > 2 && fields[2] != "-") {
        for (const char c : fields[2]) {
            switch (c) {
            case 'K': placement.CastlingRights |= CastlingRights::WhiteKingSideBit; break;
            case 'Q': placement.CastlingRights |= CastlingRights::WhiteQueenSideBit; break;
            case 'k': placement.CastlingRights |= CastlingRights::BlackKingSideBit; break;
            case 'q': placement.CastlingRights |= CastlingRights::BlackQueenSideBit; break;
            default: return std::nullopt;
            }
        }
    }

    if (fields.size() > 3 && fields[3] != "-") {
        const std::string_view ep = fields[3];

        if (ep.size() != 2 || (ep[1] != '3' && ep[1] != '6')) return std::nullopt;

        const std::optional<int> sq = ParseSquare(ep[0], ep[1]);
        if (!sq) return std::nullopt;

        placement.EnPassantSquare = static_cast<uint8_t>(*sq);
    }

    if (fields.size() > 4) {
        const std::optional<int> halfMoves = ParseNumber(fields[4]);
        if (!halfMoves) return std::nullopt;

        placement.HalfMoveClock = static_cast<uint8_t>(std::min(*halfMoves, 255));
    }

    if (fields.size() > 5) {
        const std::optional<int> fullMoves = ParseNumber(fields[5]);
        if (!fullMoves) return std::nullopt;

        placement.FullMoveNumber = static_cast<uint16_t>(std::max(1, *fullMoves));
    }

    return placement;
}

bool Notation::IsPlausible(const Placement& placement) {
    const auto isPiece = [&](int sq, PieceType type, PieceColor color) -> bool {
        const Piece piece = placement.Squares[sq];
        return piece.Type == type && piece.Color == color;
        };

    // no pawns on rank 1 or 8
    for (int file = 0; file < Files; ++file) {
        if (placement.Squares[To2DIndex(0, file)].Type == PieceType::Pawn) return false;
        if (placement.Squares[To2DIndex(Ranks - 1, file)].Type == PieceType::Pawn) return false;
    }

    const uint8_t rights = placement.CastlingRights;

    // castling rights need king and rook at home
    if ((rights & CastlingRights::WhiteKingSideBit) && !(isPiece(60, PieceType::King, PieceColor::White) && isPiece(63, PieceType::Rook, PieceColor::White))) return false;
    if ((rights & CastlingRights::WhiteQueenSideBit) && !(isPiece(60, PieceType::King, PieceColor::White) && isPiece(56, PieceType::Rook, PieceColor::White))) return false;
    if ((rights & CastlingRights::BlackKingSideBit) && !(isPiece(4, PieceType::King, PieceColor::Black) && isPiece(7, PieceType::Rook, PieceColor::Black))) return false;
    if ((rights & CastlingRights::BlackQueenSideBit) && !(isPiece(4, PieceType::King, PieceColor::Black) && isPiece(0, PieceType::Rook, PieceColor::Black))) return false;

    if (placement.EnPassantSquare != NullPos) {
        const bool whiteToMove = placement.SideToMove == PieceColor::White;
        const int target = placement.EnPassantSquare;

        // white captures onto the 6th rank, black onto the 3rd
        if (whiteToMove != (ToRank(target) == 2)) return false;

        const int pawn = target + (whiteToMove ? Files : -Files);
        const int origin = target + (whiteToMove ? -Files : Files);

        if (placement.Squares[target].Type != PieceType::None || placement.Squares[origin].Type != PieceType::None) return false;
        if (!isPiece(pawn, PieceType::Pawn, whiteToMove ? PieceColor::Black : PieceColor::White)) return false;
    }

    // side that just moved can't leave its king attacked
    const Board board(placement);
    const PieceColor mover = InvertColor(placement.SideToMove);

    return !MoveGen::IsAttacked(board, MaskToIndex(board.GetPieceMask(PieceIndex(PieceType::King, mover))), placement.SideToMove);
}

std::string Notation::ToFen(const Placement& placement) {
    const char sep = ' ';

    std::string fen;
    fen.reserve(80); // avg fen length

    // pieces
    {
        for (int rank = 0; rank < Ranks; ++rank) {
            int empty = 0;

            for (int file = 0; file < Files; ++file) {
                const Piece piece = placement.Squares[To2DIndex(rank, file)];

                if (piece.Type == PieceType::None) {
                    ++empty;
                    continue;
                }

                if (empty) {
                    fen.push_back(static_cast<char>('0' + empty));
                    empty = 0;
                }

                fen.push_back(PieceToChar(piece));
            }

            if (empty) fen.push_back(static_cast<char>('0' + empty));
            if (rank != Ranks - 1) fen.push_back('/');
        }
    }

    // side to move
    fen.push_back(sep);
    fen.push_back(placement.SideToMove == PieceColor::White ? 'w' : 'b');

    // castling rights
    {
        fen.push_back(sep);

        if (!placement.CastlingRights) {
            fen.push_back('-');
        } else {
            if (placement.CastlingRights & CastlingRights::WhiteKingSideBit) fen.push_back('K');
            if (placement.CastlingRights & CastlingRights::WhiteQueenSideBit) fen.push_back('Q');
            if (placement.CastlingRights & CastlingRights::BlackKingSideBit) fen.push_back('k');
            if (placement.CastlingRights & CastlingRights::BlackQueenSideBit) fen.push_back('q');
        }
    }

    // en-passant square
    fen.push_back(sep);
    fen += placement.EnPassantSquare == NullPos ? "-" : SquareName(placement.EnPassantSquare);

    // half move clock
    fen.push_back(sep);
    fen += std::to_string(placement.HalfMoveClock);

    // full move count
    fen.push_back(sep);
    fen += std::to_string(placement.FullMoveNumber);

    return fen;
}

std::string Notation::ToFen(const Board& board) {
    return ToFen(board.GetPlacement());
}

#pragma region Moves

std::string Notation::ToUci(Move move) {
    if (!move) return "0000";

    std::string uci;
    uci += FileChar(move.StartingSquare);
    uci += RankChar(move.StartingSquare);
    uci += FileChar(move.TargetSquare);
    uci += RankChar(move.TargetSquare);

    if (IsPromotion(move.Flag)) {
        constexpr char Chars[] = {'p', 'b', 'n', 'r', 'q'};
        uci += Chars[static_cast<int>(PromotionPiece(move.Flag))];
    }

    return uci;
}

std::optional<Move> Notation::ParseUci(const Board& board, std::string_view text) {
    if (text.size() < 4 || text.size() > 5) return std::nullopt;

    const std::optional<int> from = ParseSquare(text[0], text[1]);
    const std::optional<int> to = ParseSquare(text[2], text[3]);

    if (!from || !to) return std::nullopt;

    const Piece piece = board.GetPieceAt(*from);

    if (piece.Type == PieceType::None || piece.Color != board.GetSideToMove()) return std::nullopt;

    std::optional<PieceType> promotion;

    if (text.size() == 5) {
        promotion = PieceFromChar(text[4]);

        if (!promotion || *promotion == PieceType::Pawn || *promotion == PieceType::King) return std::nullopt;
    }

    for (const Move move : board.GetLegalMoves(*from)) {
        if (move.TargetSquare != *to) continue;

        // promotion needs its piece
        if (IsPromotion(move.Flag) != promotion.has_value()) continue;
        if (promotion && PromotionPiece(move.Flag) != *promotion) continue;

        return move;
    }

    return std::nullopt;
}

std::string Notation::ToSan(const Board& board, Move move) {
    std::string san;

    if (IsCastle(move.Flag)) {
        san = HasFlag(move.Flag, MoveFlag::CastleKingSide) ? "O-O" : "O-O-O";
    } else {
        const Piece piece = board.GetPieceAt(move.StartingSquare);
        const bool capture = HasFlag(move.Flag, MoveFlag::Capture) || HasFlag(move.Flag, MoveFlag::EnPassant);

        if (piece.Type == PieceType::Pawn) {
            if (capture) san += FileChar(move.StartingSquare);
        } else {
            san += static_cast<char>(std::toupper(PieceToChar(piece)));

            // other same type piece can reach it, disambiguate
            bool ambiguous = false, sameFile = false, sameRank = false;

            for (uint64_t others = board.GetPieceMask(PieceIndex(piece.Type, piece.Color)); others; others &= others - 1) {
                const int sq = MaskToIndex(others);
                if (sq == move.StartingSquare) continue;

                for (const Move m : board.GetLegalMoves(sq)) {
                    if (m.TargetSquare != move.TargetSquare) continue;

                    ambiguous = true;
                    sameFile |= ToFile(sq) == ToFile(move.StartingSquare);
                    sameRank |= ToRank(sq) == ToRank(move.StartingSquare);
                    break;
                }
            }

            if (ambiguous) {
                if (!sameFile) san += FileChar(move.StartingSquare);
                else if (!sameRank) san += RankChar(move.StartingSquare);
                else san += SquareName(move.StartingSquare);
            }
        }

        if (capture) san += 'x';

        san += SquareName(move.TargetSquare);

        if (IsPromotion(move.Flag)) {
            constexpr char Chars[] = {'P', 'B', 'N', 'R', 'Q'};
            san += '=';
            san += Chars[static_cast<int>(PromotionPiece(move.Flag))];
        }
    }

    // check / mate suffix
    Board after = board;
    after.DoMove(move);

    if (!after.HasAnyLegalMoves()) {
        if (after.IsUnderCheck()) san += '#';
    } else if (after.IsUnderCheck()) {
        san += '+';
    }

    return san;
}

#pragma region Pgn

std::string Notation::PgnResult(bool over, std::optional<PieceColor> winner) {
    if (!over) return "*";
    if (!winner) return "1/2-1/2";

    return *winner == PieceColor::White ? "1-0" : "0-1";
}

std::string Notation::ToPgn(const PgnGame& game) {
    std::string pgn;

    const auto tag = [&pgn](const std::string& key, const std::string& value) {
        pgn += "[" + key + " \"";

        for (const char c : value) {
            if (c == '"' || c == '\\') pgn += '\\';
            pgn += c;
        }

        pgn += "\"]\n";
        };

    // the seven standard tags come first, in this order
    tag("Event", game.Event);
    tag("Site", game.Site);
    tag("Date", game.Date);
    tag("Round", game.Round);
    tag("White", game.White);
    tag("Black", game.Black);
    tag("Result", game.Result);

    // the rest go in ASCII order
    std::vector<std::pair<std::string, std::string>> extra = game.Tags;

    // non standard start needs SetUp + FEN
    if (game.StartFen != DefaultFEN) {
        extra.emplace_back("SetUp", "1");
        extra.emplace_back("FEN", game.StartFen);
    }

    std::stable_sort(extra.begin(), extra.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

    for (const auto& [key, value] : extra) tag(key, value);

    pgn += "\n";

    std::string line;

    const auto emit = [&line](const std::string& token) {
        line += (line.empty() ? "" : " ") + token;
        };

    const bool blackFirst = game.FirstSide == PieceColor::Black;

    for (std::size_t ply = 0; ply < game.Moves.size(); ++ply) {
        const bool whiteMove = blackFirst != (ply % 2 == 0);
        const unsigned int number = game.FirstMoveNumber + static_cast<unsigned int>((ply + (blackFirst ? 1 : 0)) / 2);

        if (whiteMove) emit(std::to_string(number) + ".");
        else if (ply == 0) emit(std::to_string(number) + "...");

        emit(game.Moves[ply]);
    }

    emit(game.Result);

    return pgn + line + "\n";
}

static std::optional<Move> parseSan(const Board& board, std::string san) {
    std::erase_if(san,
        [](char c) -> bool {
            return (
                c == '+' || c == '#' || c == '!' ||
                c == '?' || c == '=' || c == '-'
            );
        }
    );

    const bool shortCastle = san == "OO" || san == "00";
    const bool longCastle = san == "OOO" || san == "000";

    char piece = 'P';
    char promotion = 0;
    std::string from, to;

    if (!shortCastle && !longCastle) {
        if (!san.empty() && std::string_view("KQRBN").find(san.front()) != std::string_view::npos) {
            piece = san.front();
            san.erase(0, 1);
        }

        if (!san.empty() && std::string_view("QRBNqrn").find(san.back()) != std::string_view::npos) {
            promotion = static_cast<char>(std::toupper(static_cast<unsigned char>(san.back())));
            san.pop_back();
        }

        std::erase(san, 'x');
        if (san.size() < 2) return std::nullopt;

        to = san.substr(san.size() - 2);
        from = san.substr(0, san.size() - 2);
    }

    std::optional<Move> found;

    for (int sq = 0; sq < 64; ++sq) {
        const Piece mover = board.GetPieceAt(sq);
        if (mover.Type == PieceType::None || mover.Color != board.GetSideToMove()) continue;

        for (const Move move : board.GetLegalMoves(sq)) {
            if (shortCastle || longCastle) {
                if (!IsCastle(move.Flag) || HasFlag(move.Flag, MoveFlag::CastleKingSide) != shortCastle) continue;
            } else {
                if (std::toupper(static_cast<unsigned char>(PieceToChar(mover))) != piece) continue;
                if (Notation::SquareName(move.TargetSquare) != to) continue;

                const std::string name = Notation::SquareName(sq);
                bool fits = true;
                for (const char c : from) fits &= name.find(c) != std::string::npos;
                if (!fits) continue;

                if (IsPromotion(move.Flag) != (promotion != 0)) continue;
                if (promotion && "PBNRQ"[static_cast<int>(PromotionPiece(move.Flag))] != promotion) continue;
            }

            if (found) return std::nullopt; // ambiguous
            found = move;
        }
    }

    return found;
}

std::optional<Notation::ParsedPgn> Notation::ParsePgn(std::string_view text, std::string& error) {
    ParsedPgn parsed;
    std::vector<std::string> tokens;
    std::string token;
    int depth = 0;
    bool tagged = false;

    const auto flush = [&]() {
        if (!token.empty() && depth == 0) tokens.push_back(token);
        token.clear();
        };
    const auto finished = [&]() {
        return !tokens.empty() && (tokens.back() == "1-0" || tokens.back() == "0-1" || tokens.back() == "1/2-1/2" || tokens.back() == "*");
        };

    // byte order mark
    if (text.starts_with("\xEF\xBB\xBF")) text.remove_prefix(3);

    for (std::size_t i = 0; i < text.size() && !finished(); ++i) {
        const char c = text[i];
        const bool lineStart = i == 0 || text[i - 1] == '\n';

        if (c == '{') {
            flush();
            i = text.find('}', i);
            if (i == std::string_view::npos) break;
        } else if (c == ';' || (c == '%' && lineStart)) {
            flush();
            i = text.find('\n', i);
            if (i == std::string_view::npos) break;
        } else if (c == '[' && depth == 0) {
            flush();
            if (!tokens.empty()) break; // the next game starts

            const std::size_t open = text.find('"', i);
            std::size_t close = open;
            std::string value;

            if (open != std::string_view::npos) {
                for (close = open + 1; close < text.size() && text[close] != '"' && text[close] != '\n'; ++close) {
                    if (text[close] == '\\' && close + 1 < text.size()) ++close;
                    value += text[close];
                }
            }

            const std::size_t end = close == std::string_view::npos ? close : text.find(']', close);
            if (open == std::string_view::npos || end == std::string_view::npos) {
                error = "That PGN has a broken header.";
                return std::nullopt;
            }

            std::string key(text.substr(i + 1, open - i - 1));
            std::erase(key, ' ');

            if (key == "Event") parsed.Game.Event = value;
            else if (key == "Date") parsed.Game.Date = value;
            else if (key == "White") parsed.Game.White = value;
            else if (key == "Black") parsed.Game.Black = value;
            else if (key == "Result") parsed.Game.Result = value;
            else if (key == "Site") parsed.Game.Site = value;
            else if (key == "Round") parsed.Game.Round = value;
            else if (key == "FEN") parsed.Game.StartFen = value;
            else if (key != "SetUp" && key != "PlyCount" && key != "WhiteType" && key != "BlackType") parsed.Game.Tags.emplace_back(key, value);

            tagged = true;
            i = end;
        } else if (c == '(') {
            flush();
            ++depth;
        } else if (c == ')') {
            token.clear();
            if (depth) --depth;
        } else if (std::isspace(static_cast<unsigned char>(c))) {
            flush();
        } else if (c == '.') {
            // a move number, possibly glued to its move
            if (!token.empty() && token.find_first_not_of("0123456789") == std::string::npos) token.clear();
        } else {
            token += c;
        }
    }
    flush();

    const std::optional<Placement> placement = ParseFen(parsed.Game.StartFen);
    if (!placement || !IsPlausible(*placement)) {
        error = "That PGN has an unplayable starting position.";
        return std::nullopt;
    }

    parsed.Game.FirstSide = placement->SideToMove;
    parsed.Game.FirstMoveNumber = placement->FullMoveNumber;

    Board board(*placement);

    for (const std::string& word : tokens) {
        if (word == "1-0" || word == "0-1" || word == "1/2-1/2" || word == "*") break;
        if (word[0] == '$' || word.find_first_not_of("!?0123456789") == std::string::npos) continue;

        const std::optional<Move> move = parseSan(board, word);
        if (!move) {
            error = "Couldn't read move " + std::to_string(parsed.Moves.size() / 2 + 1) + ": " + word.substr(0, 16);
            return std::nullopt;
        }

        parsed.Game.Moves.push_back(ToSan(board, *move));
        parsed.Moves.push_back(*move);
        board.DoMove(*move);
    }

    if (parsed.Moves.empty() && !tagged) {
        error = "No PGN game found.";
        return std::nullopt;
    }

    return parsed;
}

#pragma region Debug

std::string Notation::Describe(const Board& board) {
    const char* rankSep = "+---+---+---+---+---+---+---+---+";
    const char fileSep = '|';

    std::string text = "\n";

    for (int rank = 0; rank < Ranks; ++rank) {
        text += std::string(rankSep) + "\n";

        for (int file = 0; file < Files; ++file) {
            const Piece piece = board.GetPieceAt(To2DIndex(rank, file));

            text += fileSep;
            text += ' ';
            text += piece.Type == PieceType::None ? ' ' : PieceToChar(piece);
            text += ' ';
        }

        text += std::string(1, fileSep) + ' ' + std::to_string(Ranks - rank) + "\n";
    }

    text += std::string(rankSep) + "\n";
    text += "  a   b   c   d   e   f   g   h\n\n";

    text += "Fen: " + ToFen(board) + "\n";

    char key[24];
    std::snprintf(key, sizeof(key), "%llX", static_cast<unsigned long long>(board.GetHash()));
    text += std::string("Key: ") + key + "\n";

    text += "Checkers: ";

    for (uint64_t checkers = MoveGen::Checkers(board); checkers; checkers &= checkers - 1) {
        text += SquareName(MaskToIndex(checkers)) + " ";
    }

    return text + "\n";
}
