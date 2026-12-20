#include "GUI/Game/Game.hpp"

#include "Chess/Book.hpp"

void Game::updateResult() {
    m_Result = GameResult::None;
    m_Winner.reset();

    switch (m_Position.GetOutcome()) {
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

void Game::updateOpening() {
    const std::string_view name = Chess::Book::Name(Board());
    if (!name.empty()) m_Opening = name;
}

bool Game::Reset(const std::string& fen) {
    const std::optional<Chess::Placement> placement = Chess::Notation::ParseFen(fen);

    if (!placement || !Chess::Notation::IsPlausible(*placement)) return false;

    m_Inspection.reset();

    m_Position.Reset(Chess::Board(*placement));

    m_LastMove = Chess::Move();
    m_DrawOfferedBy.reset();

    m_History.clear();
    m_FirstSide = placement->SideToMove;
    m_FirstMoveNumber = placement->FullMoveNumber;

    m_Opening = {};
    updateOpening();

    updateResult();

    return true;
}

void Game::DoMove(Chess::Move move) {
    std::string san = Chess::Notation::ToSan(Board(), move);

    m_Position.DoMove(move);
    m_LastMove = move;
    m_DrawOfferedBy.reset();

    updateOpening();
    updateResult();

    m_History.push_back({move, std::move(san)});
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

    m_Inspection = Snapshot{m_Position, m_LastMove, m_History, m_FirstSide, m_FirstMoveNumber, m_Opening};
}

void Game::EndInspection() {
    if (!m_Inspection) return;

    Snapshot snapshot = std::move(*m_Inspection);
    m_Inspection.reset();

    m_Position = std::move(snapshot.Position);
    m_LastMove = snapshot.LastMove;
    m_History = std::move(snapshot.History);
    m_FirstSide = snapshot.FirstSide;
    m_FirstMoveNumber = snapshot.FirstMoveNumber;
    m_Opening = snapshot.Opening;
    m_DrawOfferedBy.reset();

    updateResult();
}
