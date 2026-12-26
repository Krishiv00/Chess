#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "Chess/Board.hpp"

namespace Chess::Notation {
    [[nodiscard]]
    std::string SquareName(int sq);

    [[nodiscard]]
    std::optional<Placement> ParseFen(std::string_view text);

    // can this happen in a real game
    [[nodiscard]]
    bool IsPlausible(const Placement& placement);

    [[nodiscard]]
    std::string ToFen(const Placement& placement);

    [[nodiscard]]
    std::string ToFen(const Board& board);

    [[nodiscard]]
    std::string ToUci(Move move);

    [[nodiscard]]
    std::optional<Move> ParseUci(const Board& board, std::string_view text);

    [[nodiscard]]
    std::string ToSan(const Board& board, Move move);

    struct PgnGame {
        std::string Event{"Casual game"};
        std::string Date{"????.??.??"};
        std::string White{"White"};
        std::string Black{"Black"};
        std::string Result{"*"};
        std::string Site{"?"};
        std::string Round{"-"};

        // any further tags, written after the seven standard ones
        std::vector<std::pair<std::string, std::string>> Tags;

        std::string StartFen{DefaultFEN};

        PieceColor FirstSide{PieceColor::White};
        unsigned int FirstMoveNumber{1};

        std::vector<std::string> Moves;
    };

    [[nodiscard]]
    std::string ToPgn(const PgnGame& game);

    struct ParsedPgn {
        PgnGame Game;
        std::vector<Move> Moves;
    };

    // main line of the first game only, error says what is wrong
    [[nodiscard]]
    std::optional<ParsedPgn> ParsePgn(std::string_view text, std::string& error);

    // 1-0, 0-1, 1/2-1/2 or * if ongoing
    [[nodiscard]]
    std::string PgnResult(bool over, std::optional<PieceColor> winner);

    // for the "d" command
    [[nodiscard]]
    std::string Describe(const Board& board);
}
