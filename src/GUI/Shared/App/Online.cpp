#include "GUI/Shared/App/GameController.hpp"

#include <algorithm>
#include <cctype>

#include "Helpers.hpp"

using namespace Tables::Match;
using namespace Tables::Panel;

#pragma region Offers and online play

void GameController::offerDraw() {
    if (m_Game.Over() || m_Game.Inspecting() || m_Game.Viewing() || m_Offer.Kind != OfferKind::None) return;

    // the engine answers once the analysis is deep enough, see syncEvaluation
    if (m_Mode == GameMode::Engine) {
        openOffer(OfferKind::Draw, m_PlayerColor, 0.f);
        return;
    }

    // extra time to counter the lag
    openOffer(OfferKind::Draw, humanSide(), OfferDuration + (online() ? 2.f : 0.f));

    if (online()) m_Net.Send(Net::EventType::DrawOffer);
}

void GameController::decideDraw(const Chess::Evaluation& evaluation) {
    m_Offer = {};

    const float engineScore = engineColor() == Chess::PieceColor::White ? evaluation.Confidence : (1.f - evaluation.Confidence);

    if (engineScore < (0.5f - DrawMargin)) acceptDraw();
    else notify(std::string(Chess::EngineName) + " declined the draw");
}

void GameController::acceptDraw() {
    leaveInspection();
    m_Game.AcceptDraw();
    endGame();
}

void GameController::openOffer(OfferKind kind, Chess::PieceColor by, float seconds) {
    m_Offer = {kind, by, m_Game.History().size(), seconds, seconds};
}

void GameController::answerOffer(bool accept) {
    if (!answerable()) return;

    // closed first, whatever follows may open the next one
    const Offer offer = std::exchange(m_Offer, {});

    switch (offer.Kind) {
    case OfferKind::Draw:
        if (online()) m_Net.Send(accept ? Net::EventType::DrawAccept : Net::EventType::DrawDecline);

        if (accept) acceptDraw();
        else notify("Draw declined");
        break;

    case OfferKind::Rematch:
        m_Net.Send(accept ? Net::EventType::RematchAccept : Net::EventType::RematchDecline);

        if (accept) restartOnline();
        else notify("Rematch declined");
        break;

    case OfferKind::Takeback: {
        std::size_t plies = 0;

        if (accept) {
            leaveInspection();
            plies = undoPlies(Chess::InvertColor(m_PlayerColor));
        }

        if (!plies || m_Game.Over() || !m_Net.Connected()) {
            if (accept) snapToLive();
            m_Net.Send(Net::EventType::UndoDecline, std::to_string(offer.Ply));
            break;
        }

        m_Net.Send(Net::EventType::UndoAccept, std::to_string(offer.Ply));

        ++m_UndoCount;
        m_UndoTo = m_Game.History().size() - plies;
        performUndo(plies);
        break;
    }

    case OfferKind::None: break;
    }
}

void GameController::updateOffer(float deltaTime) {
    if (m_Offer.Kind == OfferKind::None || m_Offer.Total <= 0.f || (m_Offer.Left -= deltaTime) > 0.f) return;

    // only the side asked may let a take back expire, so both games agree
    if (m_Offer.Kind == OfferKind::Takeback) {
        answerOffer(false);
        return;
    }

    notify(m_Offer.Kind == OfferKind::Draw ? "Draw offer expired" : "Rematch offer expired");
    m_Offer = {};
}

void GameController::sendMove(Chess::Move move) {
    std::string text = Chess::Notation::ToUci(move);

    // the mover is the side that isn't to move anymore
    if (timed()) text += " " + std::to_string(m_Clock.Remaining(Chess::InvertColor(m_Game.SideToMove())));

    m_Net.Send(Net::EventType::Move, text);
}

Net::Session::Config GameController::netConfig() const {
    return {m_Settings.PlayerName.empty() ? "Player" : m_Settings.PlayerName, Tables::Network::RelayUrl};
}

void GameController::startHosting(const std::string& fen, bool playAsBlack, bool randomSide, bool evalBar, bool assist, int minutes) {
    abandonRejoin();
    if (online()) dropParked();

    const std::optional<Chess::Placement> placement = Chess::Notation::ParseFen(fen.empty() ? std::string(Chess::DefaultFEN) : fen);

    m_NetHost = true;
    // the host picks, rematches swap it only if it was drawn at random
    m_NetHostBlack = playAsBlack;
    m_NetRandomSide = randomSide;
    m_NetEval = evalBar;
    m_NetAssist = assist;
    m_NetMinutes = minutes;
    m_NetBegun = false;
    m_NetFen = placement ? Chess::Notation::ToFen(*placement) : std::string(Chess::DefaultFEN);

    m_Net.Host(Net::GenerateCode(), netConfig());

    showOnlineWait();
}

void GameController::startJoining(const std::string& code) {
    abandonRejoin();
    if (online()) dropParked();

    m_NetHost = false;
    m_NetBegun = false;
    m_JoinCode = code;

    m_Net.Join(code, netConfig());

    showOnlineWait();
}

bool GameController::beginOnlineGame(bool playAsBlack, const std::string& fen) {
    m_NetBegun = true;

    hideOnlineWait();

    const std::string unplayable = "That starting position can't be played, the online game was cancelled.";

    if (!startNewGame(GameMode::Online, playAsBlack, fen, m_NetMinutes)) {
        dropOnline(unplayable);
        return false;
    }

    // hosting or joining, this is now the last one used
    m_Settings.Minutes = m_NetMinutes;
    saveSettings();

    {
        const std::string mine = m_Settings.PlayerName.empty() ? "You" : m_Settings.PlayerName;
        const std::string theirs = m_Net.PeerName().empty() ? "Opponent" : m_Net.PeerName();

        m_BoardView.ShowVersus(theirs, mine);
    }

    m_Net.SetResumable(true, Tables::Clock::Options[Tables::Clock::IndexOf(m_NetMinutes)].ResumeWindow);

    return true;
}

void GameController::leaveInspection(bool toBranch) {
    if (!m_Game.Inspecting()) return;

    m_Engine.Reset();

    const std::size_t branch = m_Game.MinPly();

    changeBoard([&]() {
        m_Game.EndInspection();
        if (toBranch) m_Game.View(branch);
    });
}

void GameController::offerRematch() {
    if (!online() || !m_Net.Connected() || !m_Game.Over() || m_Offer.Kind != OfferKind::None) return;

    // extra time for lag, like a draw offer
    openOffer(OfferKind::Rematch, m_PlayerColor, OfferDuration + 2.f);

    m_Net.Send(Net::EventType::RematchOffer);
}

void GameController::restartOnline() {
    // only the host starts it
    if (!m_NetHost) return;

    if (m_NetRandomSide) m_NetHostBlack = !m_NetHostBlack;

    startHostedGame();
}

void GameController::startHostedGame() {
    if (beginOnlineGame(m_NetHostBlack, m_NetFen)) m_Net.Send(Net::EventType::Start, m_NetFen, !m_NetHostBlack, m_NetEval, m_NetAssist, m_NetMinutes);
}

void GameController::sendSync() {
    // "undos moves undoTo"
    m_Net.Send(Net::EventType::Sync, std::to_string(m_UndoCount) + " " + std::to_string(m_Game.History().size()) + " " + std::to_string(m_UndoTo));
}

void GameController::pumpNetwork(float deltaTime) {
    m_Net.Update(deltaTime);

    while (const std::optional<Net::Event> event = m_Net.Poll()) handleNetEvent(*event);

    // waiting dialog
    updateOnlineWait();
}

void GameController::handleNetEvent(const Net::Event& event) {
    // the seat is gone with the connection
    if (event.Type == Net::EventType::Closed) m_SaveDirty = true;

    if (m_Rejoining) {
        if (event.Type == Net::EventType::Closed) {
            abandonRejoin();
            notify("Your online game is no longer waiting for you", 10.f);
            return;
        }

        // the opponent knows us: back to the board, then carry on as after any reconnect
        if (event.Type == Net::EventType::Resumed && m_Saved) {
            m_Rejoining = false;
            dismissModal();
            continueSaved();
        }
    }

    // these act on the live game, drop any side line first
    if (m_NetBegun && online() && (event.Type == Net::EventType::Move || event.Type == Net::EventType::Resign ||
        event.Type == Net::EventType::DrawOffer || event.Type == Net::EventType::DrawAccept ||
        event.Type == Net::EventType::Resumed || event.Type == Net::EventType::Sync ||
        event.Type == Net::EventType::UndoRequest || event.Type == Net::EventType::UndoAccept ||
        event.Type == Net::EventType::RematchOffer || event.Type == Net::EventType::Start || event.Type == Net::EventType::Flag)) {
        leaveInspection();
    }

    // past the handshake, everything belongs to a game that has begun
    if (!(m_NetBegun && online()) && event.Type != Net::EventType::Connected && event.Type != Net::EventType::Start && event.Type != Net::EventType::Closed) return;

    switch (event.Type) {
    case Net::EventType::Connected:
        if (m_NetHost) startHostedGame();
        break;

    case Net::EventType::Start:
        // guest: first start, or a rematch
        if (!m_NetHost && (!m_NetBegun || m_Game.Over())) {
            m_NetEval = event.Option;
            m_NetAssist = event.Assist;
            m_NetMinutes = Tables::Clock::Options[Tables::Clock::IndexOf(event.Minutes)].Minutes;
            (void)beginOnlineGame(event.Flag, event.Text);
        }
        break;

    case Net::EventType::Closed:
        m_Offer = {};

        if (m_NetBegun && online() && !m_Game.Over()) forfeitOpponent(event.Text);
        break;

    case Net::EventType::Reconnecting:
        // an answer could be lost on the way, so nothing stays open
        m_Offer = {};
        break;

    case Net::EventType::Resumed:
        notify("Reconnected");

        m_Offer = {};
        if (timed()) m_Net.Send(Net::EventType::Clock, std::to_string(m_Clock.Remaining(m_PlayerColor)));
        // tell each other where we are, anything lost gets redone
        sendSync();
        break;

    case Net::EventType::Sync: {
        // resync, "undos moves undoTo"
        // whoever missed an undo applies it first,
        // then the side one move ahead resends that move
        unsigned int undos = 0;
        std::size_t theirs = 0, undoTo = 0;

        const char* next = event.Text.data();
        const char* const end = next + event.Text.size();
        next = std::from_chars(next, end, undos).ptr;
        if (next != end) next = std::from_chars(next + 1, end, theirs).ptr;
        if (next != end) (void)std::from_chars(next + 1, end, undoTo);

        // sent before they heard about an undo, another sync follows
        if (undos < m_UndoCount) break;

        if (undos > m_UndoCount) {
            // their yes never arrived
            if (m_Game.History().size() > undoTo) performUndo(m_Game.History().size() - undoTo);

            m_UndoCount = undos;
            m_UndoTo = undoTo;
            sendSync();
        }

        const std::size_t mine = m_Game.History().size();

        if (mine == theirs + 1) sendMove(m_Game.History().back().Move);
        else if (mine != theirs && mine + 1 != theirs) dropOnline("The two games got out of sync, the online game was ended.");
        break;
    }

    case Net::EventType::UndoRequest: {
        const std::size_t ply = ParseNumber(event.Text);

        // sent before a move reached them
        if (ply != m_Game.History().size()) {
            m_Net.Send(Net::EventType::UndoDecline, event.Text);
            break;
        }

        // both asked at once: white's request stands, black answers it instead
        if (asked(OfferKind::Takeback)) {
            if (m_PlayerColor == Chess::PieceColor::White) break;

            m_Offer = {};
        }

        if (m_Game.Over() || m_Offer.Kind == OfferKind::Draw || !undoPlies(Chess::InvertColor(m_PlayerColor))) {
            m_Net.Send(Net::EventType::UndoDecline, event.Text);
            break;
        }

        openOffer(OfferKind::Takeback, Chess::InvertColor(m_PlayerColor), OfferDuration);
        m_Sfx.Play(Sfx::TakebackRequest);
        break;
    }

    case Net::EventType::UndoAccept:
        // applied whenever the position still matches, the other side already has
        if (ParseNumber(event.Text) != m_Game.History().size() || m_Game.Over()) break;

        if (asked(OfferKind::Takeback)) m_Offer = {};

        if (const std::size_t plies = undoPlies(m_PlayerColor)) {
            ++m_UndoCount;
            m_UndoTo = m_Game.History().size() - plies;
            performUndo(plies);
        } else {
            snapToLive();
        }
        break;

    case Net::EventType::UndoDecline: {
        const std::size_t ply = ParseNumber(event.Text);

        // may answer an older request that a move already cancelled
        if (!asked(OfferKind::Takeback) || ply != m_Offer.Ply) break;

        m_Offer = {};
        m_TakebackDeclined = ply;
        notify("Your opponent declined the takeback");
        break;
    }

    case Net::EventType::RematchOffer:
        if (!m_Game.Over()) break;

        if (asked(OfferKind::Rematch)) {
            // both asked at the same moment
            m_Offer = {};
            restartOnline();
        } else if (m_Offer.Kind == OfferKind::None) {
            openOffer(OfferKind::Rematch, Chess::InvertColor(m_PlayerColor), OfferDuration);
            m_Sfx.Play(Sfx::RematchOffer);
        }
        break;

    case Net::EventType::RematchAccept:
        if (asked(OfferKind::Rematch)) {
            m_Offer = {};
            restartOnline();
        }
        break;

    case Net::EventType::RematchDecline:
        if (asked(OfferKind::Rematch)) {
            m_Offer = {};
            notify("Your opponent declined the rematch");
        }
        break;

    case Net::EventType::Move:
        receiveMove(event.Text);
        break;

    case Net::EventType::Clock:
        if (timed()) {
            const Chess::PieceColor theirs = Chess::InvertColor(m_PlayerColor);

            m_Reported[static_cast<int>(theirs)] = std::min(ParseNumber<int64_t>(event.Text), m_Reported[static_cast<int>(theirs)]);
            m_Clock.Set(theirs, m_Reported[static_cast<int>(theirs)]);
        }
        break;

    case Net::EventType::Flag: {
        if (!timed() || m_Game.Over()) break;

        // crossed with a move, or a claim against a clock with plenty left
        const Chess::PieceColor side = m_Game.SideToMove();
        const bool early = side == m_PlayerColor && m_Clock.Remaining(side) > static_cast<int64_t>(Tables::Clock::FlagGrace * 1000.f);

        if (ParseNumber(event.Text) == m_Game.History().size() && !early) flagGame(side);
        break;
    }

    case Net::EventType::Resign:
        if (!m_Game.Over()) {
            m_Game.Resign(Chess::InvertColor(m_PlayerColor));
            endGame();
        }
        break;

    case Net::EventType::DrawOffer:
        if (m_Game.Over()) break;

        // both offered at once, which is an agreement on both ends
        if (asked(OfferKind::Draw)) {
            acceptDraw();
        } else {
            openOffer(OfferKind::Draw, Chess::InvertColor(m_PlayerColor), OfferDuration);
            m_Sfx.Play(Sfx::DrawOffer);
        }
        break;

    case Net::EventType::DrawAccept:
        if (asked(OfferKind::Draw)) acceptDraw();
        break;

    case Net::EventType::DrawDecline:
        if (asked(OfferKind::Draw)) {
            m_Offer = {};
            notify("Your opponent declined the draw");
        }
        break;
    }
}

void GameController::receiveMove(const std::string& text) {
    const std::size_t space = text.find(' ');
    const std::string uci = text.substr(0, space);
    if (m_Game.Over()) return;

    const Chess::PieceColor mover = m_Game.SideToMove();

    if (mover == m_PlayerColor) {
        kickOpponent("Your opponent moved out of turn.");
        return;
    }

    if (const std::optional<Chess::Move> move = Chess::Notation::ParseUci(m_Game.Board(), uci)) {
        applyMove(*move, true);

        // their own count of what is left, it never goes back up
        if (timed() && space != std::string::npos) {
            int64_t ms = 0;
            (void)std::from_chars(text.data() + space + 1, text.data() + text.size(), ms);

            m_Reported[static_cast<int>(mover)] = std::min(ms, m_Reported[static_cast<int>(mover)]);
            m_Clock.Set(mover, m_Reported[static_cast<int>(mover)]);
        }
        return;
    }

    kickOpponent("Your opponent sent an illegal move.");
}

void GameController::forfeitOpponent(const std::string& reason) {
    leaveInspection();

    if (!m_Game.Over()) {
        m_Game.Abandon(Chess::InvertColor(m_PlayerColor));
        endGame();
    }

    notify(reason, 10.f);
}

void GameController::kickOpponent(const std::string& reason) {
    m_Net.Close();
    forfeitOpponent(reason);
}

void GameController::dropOnline(const std::string& reason) {
    m_Net.Close();
    m_SaveDirty = true;

    hideOnlineWait();

    notify(reason, 10.f);
}
