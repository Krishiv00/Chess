#include "GUI/Shared/App/GameController.hpp"

#include <algorithm>

#include "Helpers.hpp"

using namespace Tables::Match;
using namespace Tables::Panel;

#pragma region Saved game

// "Engine game, move 12"
static std::string DescribeGame(GameMode mode, const Game& game) {
    const std::size_t plies = game.History().size() + (game.FirstSide() == Chess::PieceColor::Black ? 1u : 0u);
    const std::string kind = mode == GameMode::Engine ? "Engine game" : mode == GameMode::Online ? "Online game" : "Two players";

    return kind + ", move " + std::to_string(game.FirstMoveNumber() + plies / 2);
}

void GameController::writeSaved() {
    // the start screen and imported games leave the file as it is
    if (!m_Loaded || (m_Home && !m_Parked) || review()) return;

    const std::optional<Net::Seat> seat = online() ? m_Net.GetSeat() : std::nullopt;

    const bool keep = m_Game.LiveResult() == GameResult::None && (online() ? seat.has_value() : !m_Game.LiveHistory().empty());

    if (!keep) {
        discardSaved();
        return;
    }

    SavedGame save;
    save.Mode = m_Mode;
    save.StartFen = m_StartFen;

    for (const Game::Entry& entry : m_Game.LiveHistory()) save.Moves += Chess::Notation::ToUci(entry.Move) + " ";

    save.PlayAsBlack = m_PlayerColor == Chess::PieceColor::Black;
    save.RandomSide = m_EngineRandomSide;
    save.Minutes = m_Minutes;
    save.WhiteMs = m_Clock.Remaining(Chess::PieceColor::White);
    save.BlackMs = m_Clock.Remaining(Chess::PieceColor::Black);
    save.StartedAt = static_cast<int64_t>(m_StartedAt);
    save.SavedAt = UnixNow();

    if (seat) {
        save.Code = seat->Code;
        save.Token = seat->Token;
        save.Owner = seat->Owner;
        save.PeerName = seat->PeerName;
        save.Host = m_NetHost;
        save.HostBlack = m_NetHostBlack;
        save.RandomHostSide = m_NetRandomSide;
        save.EvalBar = m_NetEval;
        save.Assist = m_NetAssist;
        save.UndoCount = static_cast<int>(m_UndoCount);
        save.UndoTo = static_cast<int64_t>(m_UndoTo);
    }

    save.Save(m_SavePath);
    m_OnDisk = true;
}

void GameController::flushSaved(float deltaTime) {
    if (m_SaveDirty) {
        m_SaveDirty = false;
        writeSaved();
    }

    // an online seat expires: touch the file now and then, so a crash leaves its age behind
    if (!m_OnDisk || (m_Home && !m_Parked) || !online() || (m_HeartbeatTimer -= deltaTime) > 0.f) return;

    m_HeartbeatTimer = Tables::Network::SaveHeartbeat;

    std::error_code error;
    std::filesystem::last_write_time(m_SavePath, std::filesystem::file_time_type::clock::now(), error);
}

void GameController::discardSaved() {
    if (!m_OnDisk) return;

    std::error_code error;
    std::filesystem::remove(m_SavePath, error);
    m_OnDisk = false;
}

void GameController::abandonRejoin() {
    if (!m_Rejoining) return;

    m_Rejoining = false;
    m_Saved.reset();
    m_Net.Close();
    discardSaved();
}

void GameController::loadSaved() {
    std::error_code error;

    // one lookup answers both: is there a save, and how old is it
    const std::filesystem::file_time_type written = std::filesystem::last_write_time(m_SavePath, error);

    if (error) return;

    m_OnDisk = true;

    SavedGame save;
    Game& preview = m_Preview.emplace();

    // never listed, so no openings to look up
    preview.TrackOpenings(false);

    if (!save.Load(m_SavePath) || !Replay(preview, save) || preview.Over()) {
        discardSaved();
        return;
    }

    std::string note = DescribeGame(save.Mode, preview);
    if (save.Minutes) note += ", " + std::to_string(save.Minutes) + " min";

    m_SavedNote = std::move(note);

    if (save.Mode == GameMode::Online) {
        const float window = Tables::Clock::Options[Tables::Clock::IndexOf(save.Minutes)].ResumeWindow;
        const float age = std::chrono::duration<float>(std::filesystem::file_time_type::clock::now() - written).count();
        // the opponent may only have noticed once we went silent
        const float left = window + Tables::Network::SilenceLimit - std::max(0.f, age);

        if (left <= 0.f || save.Code.size() != Net::CodeLength || save.Token.empty()) {
            discardSaved();
            return;
        }

        m_Rejoining = true;
        m_Net.Resume({save.Code, save.Token, save.Owner, save.PeerName, save.Host}, netConfig(), left, window);
    }

    m_Saved = std::move(save);
}

void GameController::continueSaved() {
    if (m_Parked) {
        returnToGame();
        return;
    }

    if (!m_Saved) return;

    // an online game comes back on its own, once the opponent answers
    if (m_Rejoining) {
        notify("Waiting for your opponent to answer...");
        return;
    }

    // a copy, starting the game drops the offer
    const SavedGame save = *m_Saved;

    if (save.Mode == GameMode::Online) {
        m_NetHost = save.Host;
        m_NetHostBlack = save.HostBlack;
        m_NetRandomSide = save.RandomHostSide;
        m_NetEval = save.EvalBar;
        m_NetAssist = save.Assist;
        m_NetFen = save.StartFen;
        m_NetMinutes = save.Minutes;
        m_NetBegun = true;
    }

    if (!startNewGame(save.Mode, save.PlayAsBlack, save.StartFen, save.Minutes, &save)) return;

    m_Preview.reset();

    // carrying a game on counts as using its time control
    if (m_Settings.Minutes != save.Minutes) {
        m_Settings.Minutes = save.Minutes;
        saveSettings();
    }
}

void GameController::goHome() {
    if (m_Home) return;

    stopPlayback();
    // no thinking or pondering behind the home screen
    m_Engine.Reset();
    m_Analysis.Stop();
    m_Review.Stop();
    m_PonderPending = false;
    m_TimingMove = false;
    m_MessageTimer = 0.f;
    if (!online()) m_Offer = {};

    // an untouched local board is the home board already
    const bool untouched = m_Mode == GameMode::Local && m_Game.LiveHistory().empty() && !m_Game.Inspecting() && m_StartFen == Chess::DefaultFEN;

    if (untouched) {
        m_BoardView.NewGame();
        m_Home = true;
        return;
    }

    const Chess::Board before = m_BoardView.Source().ViewBoard();

    m_ParkedFlipped = m_BoardView.Flipped();
    m_Home = true;
    m_Parked = true;

    m_BoardView.NewGame();
    m_BoardView.SetSource(m_HomeBoard);
    m_BoardView.AnimateJump(before);
    m_EvalBar.SetEval(0.5f, "0.0");

    // stops the clock, unless the opponent is waiting online
    syncClock();
    writeSaved();
}

void GameController::returnToGame() {
    const Chess::Board before = m_BoardView.Source().ViewBoard();

    m_Home = false;
    m_Parked = false;

    m_BoardView.NewGame();
    m_BoardView.SetFlipped(review() ? m_ParkedFlipped : m_Mode != GameMode::Local && m_PlayerColor == Chess::PieceColor::Black);
    m_BoardView.SetSource(m_Game);
    m_BoardView.AnimateJump(before);
    onGameShown();

    if (m_ResultDue) {
        m_ResultDue = false;
        showResult();
    }

    syncClock();
    // the engine picks up where it left off
    afterPositionChanged();
}

void GameController::dropParked() {
    if (!m_Parked) return;

    // a fresh board, which also gives up an online seat
    (void)startNewGame(GameMode::Local, false, "", m_Settings.Minutes, nullptr, true);
    m_Home = true;
}

void GameController::leaveOnlineFirst(std::function<void()> then) {
    if (m_Parked && online() && m_Game.LiveResult() == GameResult::None) {
        askConfirm("Leave your online game?", "Starting another game forfeits it.", "Leave", std::move(then));
        return;
    }

    then();
}

std::string GameController::continueNote() const {
    if (m_Parked) {
        if (review()) return "Game review";
        if (m_Game.Over()) return "Finished game";
        if (!online()) return DescribeGame(m_Mode, m_Game);
        if (!m_Net.Connected()) return "Online game, reconnecting";

        return m_Game.SideToMove() == m_PlayerColor ? "Online game, your move" : "Online game, their move";
    }

    if (m_Rejoining) return "Rejoining, " + std::to_string(m_Net.ResumeSecondsLeft()) + "s left";

    return m_SavedNote;
}
