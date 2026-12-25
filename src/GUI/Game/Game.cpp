#include "GUI/Game/Game.hpp"

void Game::updateResult() {
    m_Result = GameResult::None;
    m_Winner.reset();

    switch (Position().GetOutcome()) {
    case Chess::Outcome::Checkmate:
        m_Result = GameResult::Checkmate;
        m_Winner = Chess::InvertColor(SideToMove());
        break;
    case Chess::Outcome::Stalemate: m_Result = GameResult::Stalemate; break;
    case Chess::Outcome::FiftyMoveRule: m_Result = GameResult::DrawFiftyMove; break;
    case Chess::Outcome::InsufficientMaterial: m_Result = GameResult::DrawInsufficient; break;
    case Chess::Outcome::ThreefoldRepetition: m_Result = GameResult::DrawRepetition; break;
    case Chess::Outcome::Ongoing: break;
    }
}

bool Game::Reset(const std::string& fen) {
    const std::optional<Chess::Placement> placement = Chess::Notation::ParseFen(fen);
    if (!placement || !Chess::Notation::IsPlausible(*placement)) return false;

    m_Inspection.reset();
    m_View.reset();

    m_Timeline.assign(1, Ply{});
    m_Timeline.back().Position.Reset(Chess::Board(*placement));
    m_Timeline.back().Opening.Reset(Board());

    m_DrawOfferedBy.reset();

    m_History.clear();
    m_FirstSide = placement->SideToMove;
    m_FirstMoveNumber = placement->FullMoveNumber;

    updateResult();

    return true;
}

void Game::DoMove(Chess::Move move) {
    std::string san = Chess::Notation::ToSan(Board(), move);

    Ply next = m_Timeline.back();
    next.Position.DoMove(move);
    next.LastMove = move;
    next.Opening.Update(next.Position.GetBoard());

    m_Timeline.push_back(std::move(next));
    m_History.push_back({move, std::move(san)});

    m_DrawOfferedBy.reset();
    m_View.reset();

    updateResult();
}

void Game::Undo(std::size_t plies) {
    if (plies == 0u || plies > m_History.size() - MinPly()) return;

    m_History.resize(m_History.size() - plies);
    m_Timeline.resize(m_History.size() + 1u);

    m_DrawOfferedBy.reset();
    m_View.reset();

    updateResult();
}

void Game::Resign(Chess::PieceColor loser) {
    m_Result = GameResult::Resignation;
    m_Winner = Chess::InvertColor(loser);
    m_DrawOfferedBy.reset();
}

void Game::Abandon(Chess::PieceColor loser) {
    m_Result = GameResult::Abandoned;
    m_Winner = Chess::InvertColor(loser);
    m_DrawOfferedBy.reset();
}

void Game::OfferDraw(Chess::PieceColor by) {
    if (!Over()) m_DrawOfferedBy = by;
}

void Game::AcceptDraw() {
    m_Result = GameResult::DrawAgreement;
    m_Winner.reset();
    m_DrawOfferedBy.reset();
}

void Game::BeginInspection() {
    if (m_Inspection) return;

    // the side line starts from the position on screen
    const std::size_t ply = ViewPly();

    // keep the live line to come back to
    m_Inspection = Snapshot{m_Timeline, m_History, ply, m_Result, m_Winner};

    m_History.resize(ply);
    m_Timeline.resize(ply + 1u);

    m_DrawOfferedBy.reset();
    m_View.reset();

    updateResult();
}

void Game::EndInspection() {
    if (!m_Inspection) return;

    Snapshot snapshot = std::move(*m_Inspection);
    m_Inspection.reset();

    m_Timeline = std::move(snapshot.Timeline);
    m_History = std::move(snapshot.History);

    // as it was, a resignation can't be read off the board
    m_Result = snapshot.Result;
    m_Winner = snapshot.Winner;

    m_DrawOfferedBy.reset();
    m_View.reset();
}
