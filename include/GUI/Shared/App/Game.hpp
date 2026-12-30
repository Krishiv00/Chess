#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Chess/Chess.hpp"
#include "GUI/Shared/App/OpeningTracker.hpp"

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
    Timeout,
};

class Game final {
public:
    struct Entry {
        Chess::Move Move;
        std::string San;
    };

private:
    // the game after some number of moves
    struct Ply {
        Chess::Game Position;
        Chess::Move LastMove;
        OpeningTracker Opening;
    };

    struct Snapshot {
        std::vector<Ply> Timeline;
        std::vector<Entry> History;
        std::size_t BranchPly;
        GameResult Result;
        std::optional<Chess::PieceColor> Winner;
    };

    // one entry more than the history, the first is the start
    std::vector<Ply> m_Timeline = std::vector<Ply>(1);

    std::vector<Entry> m_History;
    Chess::PieceColor m_FirstSide{Chess::PieceColor::White};
    unsigned int m_FirstMoveNumber{1};

    // set while looking back, the live game is never touched by it
    std::optional<std::size_t> m_View;

    GameResult m_Result{GameResult::None};
    std::optional<Chess::PieceColor> m_Winner;

    std::optional<Snapshot> m_Inspection;
    bool m_TrackOpenings{true};

    [[nodiscard]]
    inline const Ply& viewed() const noexcept {
        return m_Timeline[ViewPly()];
    }

    void updateResult();

public:
    // false and unchanged if the fen is invalid or unplayable
    [[nodiscard]]
    bool Reset(const std::string& fen = Chess::DefaultFEN);

    void DoMove(Chess::Move move);

    // takes back the last moves, a result from the board goes with them
    void Undo(std::size_t plies);

    // shows the game after this many moves, the last one is live
    inline void View(std::size_t ply) noexcept {
        if (ply >= m_History.size()) m_View.reset();
        else m_View = ply;
    }

    [[nodiscard]]
    inline bool Viewing() const noexcept {
        return m_View.has_value();
    }

    [[nodiscard]]
    inline std::size_t ViewPly() const noexcept {
        return m_View.value_or(m_History.size());
    }

    [[nodiscard]]
    inline const Chess::Game& ViewPosition() const noexcept {
        return viewed().Position;
    }

    // the position after this many moves of what is on the board, side line included
    [[nodiscard]]
    inline const Chess::Game& PositionAt(std::size_t ply) const noexcept {
        return m_Timeline[ply].Position;
    }

    [[nodiscard]]
    inline const Chess::Board& ViewBoard() const noexcept {
        return viewed().Position.GetBoard();
    }

    [[nodiscard]]
    inline Chess::Move ViewLastMove() const noexcept {
        return viewed().LastMove;
    }

    [[nodiscard]]
    inline std::string_view ViewOpening() const noexcept {
        return viewed().Opening.Name();
    }

    [[nodiscard]]
    inline GameResult ViewResult() const noexcept {
        return m_View ? GameResult::None : m_Result;
    }

    // resigning, agreeing and leaving are final
    [[nodiscard]]
    inline bool ResultAllowsUndo() const noexcept {
        return m_Result != GameResult::Resignation && m_Result != GameResult::Abandoned &&
            m_Result != GameResult::DrawAgreement && m_Result != GameResult::Timeout;
    }

    // moves before this one can't be taken back while inspecting
    [[nodiscard]]
    inline std::size_t MinPly() const noexcept {
        return m_Inspection ? m_Inspection->BranchPly : 0u;
    }

    // off: no opening is looked up at all. on again: the game so far is read back
    void TrackOpenings(bool enabled);

    // the game itself, also while a side line is on the board
    [[nodiscard]]
    inline const std::vector<Entry>& LiveHistory() const noexcept {
        return m_Inspection ? m_Inspection->History : m_History;
    }

    [[nodiscard]]
    inline const Chess::Game& LivePosition() const noexcept {
        return (m_Inspection ? m_Inspection->Timeline : m_Timeline).back().Position;
    }

    [[nodiscard]]
    inline GameResult LiveResult() const noexcept {
        return m_Inspection ? m_Inspection->Result : m_Result;
    }

    [[nodiscard]]
    inline std::optional<Chess::PieceColor> LiveWinner() const noexcept {
        return m_Inspection ? m_Inspection->Winner : m_Winner;
    }

    [[nodiscard]]
    inline std::string_view LiveOpening() const noexcept {
        return (m_Inspection ? m_Inspection->Timeline : m_Timeline).back().Opening.Name();
    }

    // ran out of time, a lone king on the other side can't win by it
    void Flag(Chess::PieceColor loser);

    void Resign(Chess::PieceColor loser);
    void Abandon(Chess::PieceColor loser);
    void AcceptDraw();


    // makes the shown position the end of a side line, starting one if needed
    void Branch();
    void EndInspection();

    [[nodiscard]]
    inline const Chess::Game& Position() const noexcept {
        return m_Timeline.back().Position;
    }

    [[nodiscard]]
    inline const Chess::Board& Board() const noexcept {
        return m_Timeline.back().Position.GetBoard();
    }

    [[nodiscard]]
    inline Chess::PieceColor SideToMove() const noexcept {
        return Board().GetSideToMove();
    }

    [[nodiscard]]
    inline Chess::Move LastMove() const noexcept {
        return m_Timeline.back().LastMove;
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
        return m_Timeline.back().Opening.Name();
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
    inline bool Inspecting() const noexcept {
        return m_Inspection.has_value();
    }
};
