#pragma once

// small formatting and parsing helpers for the controller's source files
#include <charconv>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <optional>
#include <sstream>
#include <string>

#include "GUI/Shared/App/GameController.hpp"
#include "GUI/Shared/Tables.hpp"

inline std::string FormatMaterial(int difference) {
    return difference == 0 ? std::string() : (difference > 0 ? "+" : "") + std::to_string(difference);
}

inline std::string FormatEvaluation(const Chess::Evaluation& evaluation) {
    if (evaluation.Mate) return "M" + std::to_string(std::abs(*evaluation.Mate));

    char text[16];
    (void)std::snprintf(text, sizeof(text), "%.1f", static_cast<float>(std::abs(evaluation.Score)) / 100.f);

    return text;
}

inline std::string FormatResult(std::optional<Chess::PieceColor> winner) {
    return !winner ? "1/2" : *winner == Chess::PieceColor::White ? "1-0" : "0-1";
}

inline const char* ColorName(Chess::PieceColor color) {
    return color == Chess::PieceColor::White ? "White" : "Black";
}

inline std::string FormatClock(int64_t ms) {
    char text[16];

    if (ms < Tables::Clock::LowTimeMs) {
        const int left = static_cast<int>(ms);
        (void)std::snprintf(text, sizeof(text), "00:%02d:%d", left / 1000, left % 1000 / 100);
    } else {
        const int seconds = static_cast<int>((ms + 999) / 1000);
        (void)std::snprintf(text, sizeof(text), "%d:%02d", seconds / 60, seconds % 60);
    }

    return text;
}

inline int64_t UnixNow() {
    return static_cast<int64_t>(std::time(nullptr));
}

// the saved moves played out, false if they don't make sense
inline bool Replay(Game& game, const SavedGame& save) {
    if (!game.Reset(save.StartFen)) return false;

    std::istringstream moves(save.Moves);

    for (std::string uci; moves >> uci;) {
        const std::optional<Chess::Move> move = Chess::Notation::ParseUci(game.Board(), uci);

        if (!move || game.Over()) return false;

        game.DoMove(*move);
    }

    return true;
}

struct Outcome {
    BannerTone Tone{BannerTone::Neutral};
    std::string Title;
    std::string Subtitle;
};

inline Outcome DescribeResult(const Game& game, std::optional<Chess::PieceColor> viewer) {
    const std::optional<Chess::PieceColor> winner = game.Winner();

    std::string reason;

    switch (game.Result()) {
    case GameResult::Checkmate: reason = "By checkmate"; break;
    case GameResult::Stalemate: reason = "Stalemate"; break;
    case GameResult::DrawFiftyMove: reason = "Fifty-move rule"; break;
    case GameResult::DrawRepetition: reason = "Threefold repetition"; break;
    case GameResult::DrawInsufficient: reason = "Insufficient material"; break;
    case GameResult::DrawAgreement: reason = "Draw by agreement"; break;
    case GameResult::Resignation: reason = winner && viewer ? (*winner == *viewer ? "Opponent resigned" : "You resigned") : "By resignation"; break;
    case GameResult::Abandoned: reason = "Opponent left the game"; break;
    case GameResult::Timeout:
        if (!winner) reason = "Time ran out, too little left to mate";
        else reason = viewer ? (*winner == *viewer ? "Opponent ran out of time" : "You ran out of time") : "On time";
        break;
    default: return {};
    }

    if (!winner) return {BannerTone::Draw, "DRAW", reason};

    if (!viewer) return {BannerTone::Neutral, std::string(ColorName(*winner)) + " WINS", reason};

    return *winner == *viewer ? Outcome{BannerTone::Win, "YOU WIN", reason} : Outcome{BannerTone::Loss, "YOU LOSE", reason};
}

// the number an online message starts with, 0 if there is none
template <class T = std::size_t>
inline T ParseNumber(std::string_view text) {
    T value = 0;
    (void)std::from_chars(text.data(), text.data() + text.size(), value);
    return value;
}
