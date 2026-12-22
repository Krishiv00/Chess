#pragma once

#include <optional>
#include <string_view>

#include "Chess/Chess.hpp"
#include "GUI/Game/OpeningTracker.hpp"

enum class GameResult : uint8_t {
    None,
    Checkmate,
    Stalemate,
    DrawFiftyMove,
    DrawRepetition,
    DrawInsufficient,
    DrawAgreement,
    Resignation,
    Abandoned,
};

class Game final {
public:
    struct Entry {
        Chess::Move Move;
        std::string San;
    };

private:
    struct Snapshot {
        Chess::Game Position;
        Chess::Move LastMove;
        std::vector<Entry> History;
        Chess::PieceColor FirstSide;
        unsigned int FirstMoveNumber;
        OpeningTracker Opening;
    };

    void updateResult();

    Chess::Game m_Position;
    Chess::Move m_LastMove;

    std::vector<Entry> m_History;
    Chess::PieceColor m_FirstSide{Chess::PieceColor::White};
    unsigned int m_FirstMoveNumber{1};

    OpeningTracker m_Opening;

    GameResult m_Result{GameResult::None};
    std::optional<Chess::PieceColor> m_Winner;
    std::optional<Chess::PieceColor> m_DrawOfferedBy;

    std::optional<Snapshot> m_Inspection;

public:
    // plays it if the position allows, else no-op
    [[nodiscard]]
    bool Reset(const std::string& fen = Chess::DefaultFEN);

    void DoMove(Chess::Move move);

    void Resign(Chess::PieceColor loser);
    void Abandon(Chess::PieceColor loser);
    void OfferDraw(Chess::PieceColor by);
    void AcceptDraw();

    inline void DeclineDraw() noexcept {
        m_DrawOfferedBy.reset();
    }

    void BeginInspection();
    void EndInspection();

    [[nodiscard]]
    inline const Chess::Game& Position() const noexcept {
        return m_Position;
    }

    [[nodiscard]]
    inline const Chess::Board& Board() const noexcept {
        return m_Position.GetBoard();
    }

    [[nodiscard]]
    inline Chess::PieceColor SideToMove() const noexcept {
        return Board().GetSideToMove();
    }

    [[nodiscard]]
    inline Chess::Move LastMove() const noexcept {
        return m_LastMove;
    }

    [[nodiscard]]
    inline const std::vector<Entry>& History() const noexcept {
        return m_History;
    }

    [[nodiscard]]
    inline Chess::PieceColor FirstSide() const noexcept {
        return m_FirstSide;
    }

    [[nodiscard]]
    inline unsigned int FirstMoveNumber() const noexcept {
        return m_FirstMoveNumber;
    }

    [[nodiscard]]
    inline std::string_view Opening() const noexcept {
        return m_Opening.Name();
    }

    [[nodiscard]]
    inline GameResult Result() const noexcept {
        return m_Result;
    }

    [[nodiscard]]
    inline bool Over() const noexcept {
        return m_Result != GameResult::None;
    }

    [[nodiscard]]
    inline std::optional<Chess::PieceColor> Winner() const noexcept {
        return m_Winner;
    }

    [[nodiscard]]
    inline std::optional<Chess::PieceColor> DrawOfferedBy() const noexcept {
        return m_DrawOfferedBy;
    }

    [[nodiscard]]
    inline bool Inspecting() const noexcept {
        return m_Inspection.has_value();
    }
};
