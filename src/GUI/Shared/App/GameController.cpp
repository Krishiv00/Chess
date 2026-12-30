#include <algorithm>
#include <cctype>
#include <iostream>
#include <random>

#include "GUI/Shared/App/GameController.hpp"
#include "GUI/Shared/Platform.hpp"

#include "Helpers.hpp"

using namespace Tables::Match;
using namespace Tables::Panel;

#pragma region Setup

GameController::GameController() {
    Chess::Init();
}

GameController::~GameController() {
    saveSettings();

    if (!m_Loaded) return;

    // once more for the clocks as they stand now
    writeSaved();

    // closing isn't leaving, the opponent waits for us to come back
    if (m_Rejoining || ((!m_Home || m_Parked) && online() && m_Game.LiveResult() == GameResult::None)) m_Net.Suspend();
}

bool GameController::loadGame() {
    m_SettingsPath = Platform::DataPath(Tables::App::SettingsFile);
    m_SavePath = Platform::DataPath(Tables::App::ResumeFile);
    m_FirstRun = !std::filesystem::exists(m_SettingsPath);
    m_Settings.Load(m_SettingsPath);

    if (!m_UIFont.openFromFile(Platform::AssetPath("Fonts/UI.ttf"))) [[unlikely]] {
        std::cerr << "Failed to open UI font" << std::endl;
        return false;
    }

    if (!m_DisplayFont.openFromFile(Platform::AssetPath("Fonts/Display.ttf"))) [[unlikely]] {
        std::cerr << "Failed to open display font" << std::endl;
        return false;
    }

    m_UIFont.setSmooth(false);

    // a missing sheet only leaves the badges out
    if (m_BadgeTexture.loadFromFile(Platform::AssetPath("Textures/Badges.png"))) {
        m_BadgeTexture.setSmooth(true);
        (void)m_BadgeTexture.generateMipmap();
        m_BoardView.SetBadges(&m_BadgeTexture);
    } else {
        std::cerr << "Missing " << Platform::AssetPath("Textures/Badges.png") << std::endl;
    }

    if (!m_IconTexture.loadFromFile(Platform::AssetPath("Textures/Icons.png"))) [[unlikely]] {
        std::cerr << "Failed to load icon texture" << std::endl;
        return false;
    }

    m_IconTexture.setSmooth(true);
    (void)m_IconTexture.generateMipmap();

    m_PieceSets.Scan();

    // the saved set first, then whatever else loads
    bool piecesLoaded = false;
    const std::size_t preferred = m_PieceSets.IndexOf(m_Settings.PieceSet);

    for (std::size_t i = 0; i < m_PieceSets.Count() && !piecesLoaded; ++i) {
        piecesLoaded = setPieceSet((preferred + i) % m_PieceSets.Count());
    }

    if (!piecesLoaded) [[unlikely]] {
        std::cerr << "No piece textures found in " << Platform::AssetPath("Textures/Pieces") << std::endl;
        return false;
    }

    m_Ctx.UIFont = &m_UIFont;
    m_Ctx.DisplayFont = &m_DisplayFont;
    m_Ctx.Icons = &m_IconTexture;

    setTheme(Themes::IndexOf(m_Settings.Theme));
    applySound();

    m_BoardView.OnMove = [this](Chess::Move move, bool animate) {
        branchIfNeeded();
        commitMove(move, animate);
        };
    m_BoardView.OnIllegalMove = [this]() { m_Sfx.Play(Sfx::Illegal); };
    m_BoardView.OnPromotionPrompt = [this]() { m_Sfx.Play(Sfx::PromotionMenu); };

    return true;
}

void GameController::startFirstGame() {
    applyDisplay();
    // always starts local, other modes are picked on purpose
    (void)startNewGame(GameMode::Local, false, "", m_Settings.Minutes);
    m_Home = true;
    m_HomeBoard.TrackOpenings(false);
    (void)m_HomeBoard.Reset();
    m_Loaded = true;

    loadSaved();
}

void GameController::LoadDeferred() {
    m_Sfx.Load(Platform::AssetPath("Sounds"));
    // allocates the hash table, no search can be asked for before this
    applyEngineConfig();
}

void GameController::saveSettings() const {
    if (!m_SettingsPath.empty()) m_Settings.Save(m_SettingsPath);
}

void GameController::setTheme(std::size_t index) {
    m_ThemeIdx = std::min(index, Themes::Count - 1);
    m_Theme = Themes::Create(m_ThemeIdx);

    m_Settings.Theme = std::string(m_Theme->GetName());
    m_Ctx.Pal = UI::Palette::FromAccent(m_Theme->GetCheckerboard()[1]);

    m_BoardView.SetTheme(*m_Theme);
}

bool GameController::setPieceSet(std::size_t index) {
    if (index >= m_PieceSets.Count()) return false;

    sf::Texture texture;

    if (!texture.loadFromFile(m_PieceSets.At(index).Path)) {
        notify("Couldn't load " + m_PieceSets.At(index).Name);
        return false;
    }

    m_PieceTexture = std::move(texture);
    m_PieceIdx = index;
    m_Settings.PieceSet = m_PieceSets.At(index).Id;

    return true;
}

void GameController::applySound() {
    m_Sfx.SetEnabled(m_Settings.SoundEnabled);
    m_Sfx.SetVolume(static_cast<float>(m_Settings.Volume));
}

void GameController::applyEngineConfig() {
    m_Engine.Reset();

    Chess::Engine& engine = m_Engine.Engine();

    const EngineProfile& profile = m_Settings.Active();

    // scores gathered under the other rules, some maybe since the toggle, no longer hold
    if (engine.GetCatchAll() != m_Settings.CatchAll) m_Readings.clear();

    engine.SetHashSize(static_cast<unsigned int>(profile.HashMB));
    engine.SetCatchAll(m_Settings.CatchAll);
    engine.SetThreads(static_cast<unsigned int>(m_Settings.Threads));
    engine.SetPonderFactor(m_Settings.PonderFactor);

    m_ConfigDirty = false;
}

void GameController::scheduleEngineConfig() {
    // hash / thread changes rebuild engine tables, wait until the stepper settles
    m_ConfigDirty = true;
    m_ConfigTimer = 0.4f;
}

Chess::PieceColor GameController::engineColor() const noexcept {
    return Chess::InvertColor(m_PlayerColor);
}

Chess::PieceColor GameController::humanSide() const noexcept {
    return m_Mode == GameMode::Local ? m_Game.SideToMove() : m_PlayerColor;
}

bool GameController::humanCanMove() const noexcept {
    if (m_Engine.Thinking() || modalOpen()) return false;

    // nothing follows the position a game ended on
    if (m_Game.ViewResult() != GameResult::None) return false;

    // flag down, the result is on its way
    if (timed() && !m_Game.Inspecting() && !m_Game.Viewing() && m_Clock.Remaining(m_Game.SideToMove()) == 0) return false;
    // side lines, earlier moves and imported games are free to play on, for both sides
    if (m_Game.Inspecting() || m_Game.Viewing() || review()) return true;

    // the board is held while waiting for a take back answer
    if (online()) return m_Net.Connected() && !asked(OfferKind::Takeback) && m_Game.SideToMove() == m_PlayerColor;

    return m_Mode != GameMode::Engine || m_Game.SideToMove() == m_PlayerColor;
}

bool GameController::canRematch() const noexcept {
    // a side line running into mate is not the game ending
    return m_Game.Over() && !m_Game.Inspecting();
}

bool GameController::engineAssist() const noexcept {
    return !online() || m_NetAssist;
}

bool GameController::evalBarVisible() const noexcept {
    return m_Settings.ShowEvalBar && (!online() || m_NetEval);
}

bool GameController::startNewGame(GameMode mode, bool playAsBlack, const std::string& fen, int minutes, const SavedGame* resume, bool quiet) {
    const std::string position = fen.empty() ? std::string(Chess::DefaultFEN) : fen;

    // verify first to avoid invalid positions
    const std::optional<Chess::Placement> placement = Chess::Notation::ParseFen(position);

    if (!placement || !Chess::Notation::IsPlausible(*placement)) return false;

    abandonRejoin();

    if (mode != GameMode::Online) {
        // leaving an online game gives up the seat
        if (online()) discardSaved();

        m_Net.Close();
    }

    m_Engine.Reset();
    // what is on screen now, to glide from
    const Chess::Board before = m_BoardView.Source().ViewBoard();
    m_BoardView.SetSource(m_Game);
    m_Saved.reset();
    // whatever was left behind is replaced
    m_Parked = false;
    m_ResultDue = false;

    if (resume) {
        // the preview already has the moves played out
        m_Game = *m_Preview;
        m_Game.TrackOpenings(m_Settings.ShowOpening);
    } else {
        (void)m_Game.Reset(position);
    }

    m_Engine.Engine().NewGame();
    m_Analysis.NewGame();
    m_Review.NewGame();
    m_ReviewLine.clear();
    m_SideLine.clear();
    m_Reviewed.clear();
    m_ReviewClasses.clear();
    m_Readings.clear();
    m_EvalBar.SetEval(0.5f, "0.0");

    m_Offer = {};
    m_MessageTimer = 0.f;
    m_TakebackDeclined.reset();
    m_UndoCount = 0;
    m_UndoTo = 0;

    m_StartFen = position;
    m_StartedAt = std::time(nullptr);
    m_Mode = mode;
    m_Home = false;
    m_Minutes = minutes;
    m_Clock.Reset(minutes * 60000ll);
    m_Reported[0] = m_Reported[1] = minutes * 60000ll;
    m_FlagWait = 0.f;
    m_LowWarned[0] = m_LowWarned[1] = false;
    m_ClockTracker.Reset();
    m_TimingMove = false;
    m_PlayerColor = playAsBlack ? Chess::PieceColor::Black : Chess::PieceColor::White;

    if (resume) {
        m_StartedAt = static_cast<std::time_t>(resume->StartedAt);
        m_EngineRandomSide = resume->RandomSide;

        int64_t left[2]{resume->WhiteMs, resume->BlackMs};

        if (mode == GameMode::Online) {
            m_UndoCount = static_cast<unsigned int>(resume->UndoCount);
            m_UndoTo = static_cast<std::size_t>(resume->UndoTo);

            // online time went on while we were away
            if (minutes && !m_Game.History().empty()) {
                left[static_cast<std::size_t>(m_Game.SideToMove())] -= std::max<int64_t>(0, UnixNow() - resume->SavedAt) * 1000;
            }
        }

        for (const Chess::PieceColor color : {Chess::PieceColor::White, Chess::PieceColor::Black}) {
            m_Clock.Set(color, left[static_cast<std::size_t>(color)]);
            m_Reported[static_cast<std::size_t>(color)] = m_Clock.Remaining(color);
        }
    }

    m_BoardView.NewGame();
    // facing whoever plays here, a saved game too
    m_BoardView.SetFlipped(mode != GameMode::Local && playAsBlack);
    // continuing snaps straight to the position, there's nothing to glide from
    if (!resume) m_BoardView.AnimateJump(before);
    onGameShown();

    if (!quiet) m_Sfx.Play(Sfx::GameStart);

    concludeIfOver();
    syncClock();
    afterPositionChanged();

    return true;
}

void GameController::applyMove(Chess::Move move, bool animate) {
    // back to the live board before it changes, the other side may move while I look back
    snapToLive();
    // a hint still being searched belongs to the position this move leaves
    m_Engine.Cancel();
    // the opponent's move reaches a parked game without leaving home
    if (!m_Parked) m_Home = false;

    const Chess::PieceColor mover = m_Game.SideToMove();

    if (!m_Parked) m_BoardView.AnimateMove(move, animate);
    m_Game.DoMove(move);
    m_BoardView.DismissVersus();

    if (!m_Game.Inspecting()) {
        // a move answers whatever was asked
        m_Offer = {};
        m_TakebackDeclined.reset();
    }

    concludeIfOver();
    syncClock();
    playMoveSound(move, mover);
    afterPositionChanged();
}

void GameController::commitMove(Chess::Move move, bool animate) {
    applyMove(move, animate);

    // moves made while inspecting are throwaway
    if (online() && !m_Game.Inspecting()) sendMove(move);
}

void GameController::changeBoard(const std::function<void()>& change) {
    // the board is showing something else
    if (m_Parked) {
        change();
        return;
    }

    // what is on screen now, to glide from
    const Chess::Board before = m_BoardView.Source().ViewBoard();

    change();

    // drops a held piece and anything else that belonged to the old position
    m_BoardView.NewGame();
    m_BoardView.AnimateJump(before);
}

void GameController::playMoveSound(Chess::Move move, Chess::PieceColor mover) {
    // at home the board's orientation says nothing about the parked game
    const bool selfMove = m_Parked ? mover == m_PlayerColor : (mover == Chess::PieceColor::White) != m_BoardView.Flipped();

    if (m_Game.ViewBoard().IsUnderCheck()) m_Sfx.Play(Sfx::Check);
    else if (Chess::IsCastle(move.Flag)) m_Sfx.Play(Sfx::Castle);
    else if (Chess::IsPromotion(move.Flag)) m_Sfx.Play(Sfx::Promotion);
    else if (Chess::HasFlag(move.Flag, Chess::MoveFlag::Capture) || Chess::HasFlag(move.Flag, Chess::MoveFlag::EnPassant)) m_Sfx.Play(Sfx::Capture);
    else m_Sfx.Play(selfMove ? Sfx::MoveSelf : Sfx::MoveOpponent);
}

void GameController::browseTo(std::size_t ply, bool fromPlayback) {
    if (!fromPlayback) stopPlayback();

    const std::size_t from = m_Game.ViewPly();
    ply = std::min(ply, m_Game.History().size());

    if (ply == from) return;

    dropSearch();

    // one step forward plays like the move did
    if (ply == from + 1) {
        m_BoardView.NewGame();
        m_BoardView.AnimateMove(m_Game.History()[from].Move, true);
        m_Game.View(ply);
    } else {
        changeBoard([&]() { m_Game.View(ply); });
    }

    // however we got here, sound like the move that reached this position
    if (ply) playMoveSound(m_Game.History()[ply - 1].Move, Chess::InvertColor(m_Game.ViewBoard().GetSideToMove()));

    // only the live position of a finished game has a result
    if (m_Game.ViewResult() != GameResult::None) m_Sfx.Play(Sfx::GameEnd);
}

void GameController::togglePlayback() {
    if (m_Playback) {
        stopPlayback();
        return;
    }

    if (m_Game.History().empty()) return;

    // from the end it replays from the first position, anywhere else the first step is instant
    const bool restart = !m_Game.Viewing();
    if (restart) browseTo(0);

    m_Playback = restart ? PlaybackStep : 0.f;
}

void GameController::updatePlayback(float deltaTime) {
    if (!m_Playback || (*m_Playback -= deltaTime) > 0.f) return;

    browseTo(m_Game.ViewPly() + 1, true);

    if (m_Game.Viewing()) m_Playback = PlaybackStep;
    else stopPlayback();
}

void GameController::loadPgn(const Chess::Notation::ParsedPgn& pgn) {
    // also closes any online session
    if (!startNewGame(GameMode::Local, false, pgn.Game.StartFen)) return;

    m_ReviewLine.push_back(m_Game.Position());

    for (const Chess::Move move : pgn.Moves) {
        m_Game.DoMove(move);
        m_ReviewLine.push_back(m_Game.Position());
    }

    m_Mode = GameMode::Review;
    m_Imported = pgn.Game;

    m_Game.View(0);
    m_BoardView.NewGame();
}

void GameController::analyseGame() {
    // the whole game, not a side line or an earlier move
    leaveInspection();
    snapToLive();

    std::string problem;
    // through PGN, so names, result and tags come along as with an import
    const auto parsed = Chess::Notation::ParsePgn(buildPgn(), problem);

    if (!parsed) {
        notify(problem);
        return;
    }

    const bool flipped = m_BoardView.Flipped();

    loadPgn(*parsed);
    // still seen from the side it was played
    m_BoardView.SetFlipped(flipped);
}

void GameController::branchIfNeeded() {
    // an imported game is a record, even its end is only continued on the side
    const bool record = review() && !m_Game.Inspecting();

    if (!m_Game.Viewing() && !record) return;

    m_Engine.Reset();
    m_Game.Branch();
}

void GameController::snapToLive() {
    if (!m_Game.Viewing()) return;

    stopPlayback();
    dropSearch();
    // silent, unlike browsing: a move or a result is about to sound
    changeBoard([this]() { m_Game.View(m_Game.History().size()); });
}

void GameController::dropSearch() {
    // a search belongs to the position it was asked on, only the engine's reply in its game outlives that
    const bool replying = m_Mode == GameMode::Engine && !m_Game.Inspecting() && m_Game.SideToMove() == engineColor();

    if (!replying) m_Engine.Cancel();
}

std::size_t GameController::undoPlies(Chess::PieceColor requester) const noexcept {
    // back to before the requester's last move
    const std::size_t plies = m_Game.SideToMove() == requester ? 2u : 1u;

    return plies <= m_Game.History().size() - m_Game.MinPly() ? plies : 0u;
}

std::size_t GameController::availableUndo() const noexcept {
    const std::size_t moves = m_Game.History().size();

    if (m_Game.Inspecting()) return moves > m_Game.MinPly() ? 1u : 0u;
    if (!m_Game.ResultAllowsUndo()) return 0u;

    switch (m_Mode) {
    case GameMode::Local: return moves ? 1u : 0u;
    case GameMode::Review: return 0u;
    case GameMode::Engine: return undoPlies(m_PlayerColor);
    case GameMode::Online:
        if (m_Game.Over() || !m_Net.Connected() || m_Offer.Kind != OfferKind::None || m_TakebackDeclined == moves) return 0u;

        return undoPlies(m_PlayerColor);
    }

    return 0u;
}

void GameController::requestUndo() {
    const std::size_t plies = availableUndo();
    if (!plies) return;

    if (!online() || m_Game.Inspecting()) {
        performUndo(plies);
        return;
    }

    // undo works on the live game
    snapToLive();

    openOffer(OfferKind::Takeback, m_PlayerColor, OfferDuration + 2.f);

    m_Net.Send(Net::EventType::UndoRequest, std::to_string(m_Offer.Ply));
}

void GameController::performUndo(std::size_t plies) {
    // drops a running search and any answer it already had
    m_Engine.Reset();

    if (!m_Game.Inspecting()) m_Offer = {};

    // glides from what is on screen, which may be an earlier move than the live one
    changeBoard([&]() { m_Game.Undo(plies); });

    m_Sfx.Play(Sfx::Undo);
    afterPositionChanged();
}

void GameController::afterPositionChanged() {
    stopPlayback();
    m_PonderPending = false;
    m_SaveDirty = true;

    // the engine waits until the player is back
    if (m_Parked) return;

    if (m_Game.Over() || m_Game.Inspecting() || m_Mode != GameMode::Engine) {
        m_Engine.StopPonder();
        return;
    }

    // engine's turn, else ponder on theirs
    if (m_Game.SideToMove() == engineColor()) {
        startSearch(false);
    } else {
        m_PonderPending = m_Settings.Ponder;
    }
}

void GameController::startPonderWhenFree() {
    if (!m_PonderPending || m_Engine.Thinking() || m_Analysis.Busy()) return;

    m_PonderPending = false;

    if (m_Game.Over() || m_Game.Inspecting() || m_Mode != GameMode::Engine || m_Game.SideToMove() == engineColor()) return;

    m_Engine.Engine().SetEngineColor(engineColor());
    m_Engine.Ponder(m_Game.Position(), searchLimit());
}

void GameController::startSearch(bool suggestion) {
    // asking about a position holds it still
    stopPlayback();

    // hints are about the shown position, moves are played on the live one
    const Chess::Game& game = suggestion ? m_Game.ViewPosition() : m_Game.Position();
    const bool ended = suggestion ? m_Game.ViewResult() != GameResult::None : m_Game.Over();

    if (m_Parked || ended || m_Engine.Thinking() || !engineAssist()) return;

    const Chess::PieceColor side = game.GetBoard().GetSideToMove();
    const bool ownMove = !suggestion && m_Mode == GameMode::Engine && side == engineColor();

    // the engine gets the CPU to itself, its own scores feed the bar meanwhile
    m_Analysis.Stop();
    m_PonderPending = false;

    m_Engine.Engine().SetEngineColor(side);

    SearchLimit limit = searchLimit();

    m_TimingMove = ownMove && limit.Clock.has_value();

    if (m_TimingMove) {
        m_ClockTracker.Observe(game.GetBoard(), *limit.Clock);
        m_SearchStarted = std::chrono::steady_clock::now();
    }

    m_Engine.Search(game, limit, suggestion, ownMove);
}

SearchLimit GameController::searchLimit() const {
    const EngineProfile& profile = m_Settings.Active();

    SearchLimit limit;
    limit.ByDepth = profile.LimitByDepth;
    limit.TimeMs = profile.ThinkTimeMs;
    limit.Depth = profile.SearchDepth;
    limit.UseBook = profile.OwnBook;

    // as over uci: a depth limit stands, otherwise the clock decides
    if (timed() && !limit.ByDepth) {
        Chess::TimeControl clock;
        clock.Wtime = static_cast<int>(m_Clock.Remaining(Chess::PieceColor::White));
        clock.Btime = static_cast<int>(m_Clock.Remaining(Chess::PieceColor::Black));
        clock.StartClock = m_Minutes * 60000;
        clock.Ponder = m_Mode == GameMode::Engine && m_Settings.Ponder;
        limit.Clock = clock;
    }

    return limit;
}

void GameController::restartGame() {
    if (!canRematch()) return;

    // same colour again, swapped if the engine game drew it at random
    const bool black = m_Mode == GameMode::Engine && (m_PlayerColor == Chess::PieceColor::Black) != m_EngineRandomSide;

    (void)startNewGame(m_Mode, black, m_StartFen, m_Minutes);
}

void GameController::playBestMove() {
    if (m_Engine.Thinking()) m_Engine.Skip();
    else {
        branchIfNeeded();
        startSearch(false);
    }
}

void GameController::toggleInspection() {
    if (m_Engine.Thinking()) return;

    stopPlayback();
    m_Engine.Reset();

    if (m_Game.Inspecting()) {
        leaveInspection(true);

        afterPositionChanged();
    } else if (m_Game.ViewResult() == GameResult::None) {
        m_Game.Branch();
        m_BoardView.NewGame();
    }
}

void GameController::resign() {
    // settled when asked, a Best Move in progress may pass the turn while the dialog is up
    const Chess::PieceColor loser = humanSide();
    const std::string text = m_Mode == GameMode::Local ? std::string(ColorName(loser)) + " will lose this game." : "You will lose this game.";

    askConfirm("Resign?", text, "Resign", [this, loser]() {
        // the message would be lost and the two games part ways
        if (m_Game.Over() || (online() && !m_Net.Connected())) return;

        m_Game.Resign(loser);

        if (online()) m_Net.Send(Net::EventType::Resign);

        endGame();
    });
}

void GameController::concludeIfOver() {
    if (!m_Game.Over()) return;

    m_Sfx.Play(Sfx::GameEnd);

    if (m_Game.Inspecting()) return;

    if (m_Parked) m_ResultDue = true;
    else showResult();
}

void GameController::showResult() {
    // confetti when my side wins, or either side if both are local
    const std::optional<Chess::PieceColor> winner = m_Game.Winner();
    const bool celebrate = winner && (m_Mode == GameMode::Local || *winner == m_PlayerColor);

    const Outcome outcome = DescribeResult(m_Game, m_Mode == GameMode::Local ? std::nullopt : std::optional(m_PlayerColor));
    m_BoardView.ShowGameOver(outcome.Tone, outcome.Title, outcome.Subtitle, celebrate);
}

void GameController::endGame() {
    m_SaveDirty = true;

    // resign or agreed draw, no move was played
    m_Engine.Reset();
    snapToLive();
    m_BoardView.CancelInput();

    m_Offer = {};

    concludeIfOver();
    syncClock();
}

void GameController::syncClock() {
    std::optional<Chess::PieceColor> running;

    // starts with the first move, a side line doesn't stop it
    if (timed() && m_Game.LiveResult() == GameResult::None && !m_Game.LiveHistory().empty()) {
        const Chess::PieceColor side = m_Game.LivePosition().GetBoard().GetSideToMove();

        running = side;
    }

    m_Clock.Run(running);
}

void GameController::warnLowTime() {
    const std::optional<Chess::PieceColor> side = m_Clock.Running();

    if (!side || m_Clock.Remaining(*side) >= Tables::Clock::LowTimeMs) return;

    // against the engine or online only my own clock is worth a warning
    if (m_Mode != GameMode::Local && *side != m_PlayerColor) return;

    bool& warned = m_LowWarned[static_cast<std::size_t>(*side)];
    if (warned) return;

    warned = true;
    m_Sfx.Play(Sfx::TimeLow);
}

void GameController::checkFlag(float deltaTime) {
    const bool live = timed() && m_Game.LiveResult() == GameResult::None && !m_Game.LiveHistory().empty();
    const Chess::PieceColor side = m_Game.LivePosition().GetBoard().GetSideToMove();

    if (!live || m_Clock.Remaining(side) > 0) {
        m_FlagWait = 0.f;
        return;
    }

    if (online()) {
        // judged only while both can hear it
        if (!m_Net.Connected()) return;

        // their move or their own flag may still be on the way
        if (side != m_PlayerColor && (m_FlagWait += deltaTime) < Tables::Clock::FlagGrace) return;

        m_Net.Send(Net::EventType::Flag, std::to_string(m_Game.LiveHistory().size()));
    }

    flagGame(side);
}

void GameController::flagGame(Chess::PieceColor loser) {
    leaveInspection();
    m_Game.Flag(loser);
    endGame();
}

void GameController::applyDisplay() {
    m_Game.TrackOpenings(m_Settings.ShowOpening);
    m_BoardView.SetSmooth(m_Settings.SmoothAnimations);
}

void GameController::recordReading(const PositionReading& reading) {
    const auto [entry, added] = m_Readings.try_emplace(reading.Key, reading.Value);

    if (!added && (reading.Value.Done || reading.Value.Depth >= entry->second.Depth)) entry->second = reading.Value;
}

void GameController::syncEvaluation() {
    // nothing to score behind the home screen
    if (m_Parked) {
        m_Analysis.Stop();
        return;
    }

    // against the engine the bar scores the way the engine plays
    if (m_Analysis.SetRules(m_Settings.CatchAll && m_Mode == GameMode::Engine, engineColor())) m_Readings.clear();

    // the engine's own search reports live
    if (const std::optional<PositionReading> reading = m_Engine.TakeReading()) {
        recordReading(*reading);
    }

    if (const std::optional<PositionReading> reading = m_Analysis.Latest()) recordReading(*reading);

    // a pending draw lapses once the position moves on
    const auto judging = [this]() { return m_Mode == GameMode::Engine && m_Offer.Kind == OfferKind::Draw; };

    if (judging() && (m_Game.Over() || m_Game.Inspecting() || m_Game.History().size() != m_Offer.Ply)) m_Offer = {};

    // the bar follows the position on screen
    if (m_Game.Over() && !m_Game.Viewing()) {
        m_Analysis.Stop();

        const std::optional<Chess::PieceColor> winner = m_Game.Winner();

        m_EvalBar.SetEval(!winner ? 0.5f : *winner == Chess::PieceColor::White ? 1.f : 0.f, FormatResult(winner));
        return;
    }

    // a review has its own result for every position, the bar sits at zero until it's in
    if (review()) {
        m_Analysis.Stop();

        const std::size_t ply = m_Game.ViewPly();
        const Chess::Evaluation eval = ply < m_Reviewed.size() ? m_Reviewed[ply].Eval : Chess::Evaluation{.Score = 0, .Confidence = 0.5f};
        m_EvalBar.SetEval(eval.Confidence, FormatEvaluation(eval));
        return;
    }

    if (!evalBarVisible() && !judging()) {
        m_Analysis.Stop();
        return;
    }

    // a draw is judged on the live position, even while looking back
    const Chess::Game& game = judging() ? m_Game.Position() : m_Game.ViewPosition();
    const int depth = judging() ? std::max(m_Settings.EvalDepth, Tables::Analysis::DrawDepth) : m_Settings.EvalDepth;

    const auto it = m_Readings.find(PositionKey(game));
    const Reading* reading = it == m_Readings.end() ? nullptr : &it->second;

    if (reading) {
        m_EvalBar.SetEval(reading->Eval.Confidence, FormatEvaluation(reading->Eval));
    }

    // only what is still missing, and never beside the engine's search
    const bool needed = (!reading || (!reading->Done && reading->Depth < depth)) && !m_Engine.Thinking();

    if (needed) m_Analysis.Analyse(game, depth);
    else m_Analysis.Stop();

    if (judging() && reading && (reading->Depth >= Tables::Analysis::DrawDepth || reading->Done)) decideDraw(reading->Eval);
}

void GameController::syncReview() {
    // 1. the line on the board, as in the move list
    const bool side = review() && m_Game.Inspecting();
    const std::size_t positions = side ? m_Game.History().size() + 1u : 0u;

    std::size_t same = 0;
    while (same < m_SideLine.size() && same < positions && m_SideLine[same].Matches(m_Game.PositionAt(same))) ++same;
    m_SideLine.erase(m_SideLine.begin() + static_cast<std::ptrdiff_t>(same), m_SideLine.end());
    for (std::size_t i = same; i < positions; ++i) m_SideLine.push_back(m_Game.PositionAt(i));

    const std::vector<Chess::Game>& shown = side ? m_SideLine : m_ReviewLine;

    // 2. work on it, then on the rest of the game. never beside the engine's search
    if (m_Parked || !review() || m_Engine.Thinking()) m_Review.Stop();
    else {
        const bool done = m_Review.Results(shown).size() == shown.size();
        m_Review.Sync(done ? m_ReviewLine : shown, m_Settings.EvalDepth, m_Settings.Threads);
    }

    // 3. read once, so badges, graph and bar always agree
    m_Reviewed = review() ? m_Review.Results(shown) : std::vector<Reviewed>{};

    m_ReviewClasses.clear();
    for (const Reviewed& result : m_Reviewed) if (result.Class) m_ReviewClasses.push_back(*result.Class);

    const std::size_t ply = m_Game.ViewPly();
    std::optional<MoveClass> mark;
    if (ply > 0 && ply <= m_ReviewClasses.size()) mark = m_ReviewClasses[ply - 1];
    m_BoardView.SetMark(mark);

    // after a weaker move, the one that was missed
    const bool missed = mark && *mark >= MoveClass::Excellent;
    const Chess::Move best = missed ? m_Reviewed[ply - 1].Best : Chess::Move();
    m_BoardView.SetMissed(best ? Arrow{best.StartingSquare, best.TargetSquare} : Arrow{});
}

void GameController::syncGraph(Panel::EvalGraph& graph) {
    if (!review()) return;

    // the line on the board, as in the move list
    const std::size_t positions = m_Game.History().size() + 1u;

    std::vector<float> values;
    values.reserve(positions);

    // scaled to the biggest lead so far, so a close game still shows its swings
    float peak = 0.f;
    for (const Reviewed& result : m_Reviewed) peak = std::max(peak, std::abs(result.Eval.Confidence - 0.5f));

    // a dead level game has nothing to stretch
    const float scale = peak > 0.0001f ? GraphReach / peak : 0.f;

    // the eval bar's curve, so wins and mates sit where the bar would put them
    for (const Reviewed& result : m_Reviewed) values.push_back(0.5f + scale * (result.Eval.Confidence - 0.5f));
    // flat and even until a position is worked out
    values.resize(positions, 0.5f);

    graph.Set(std::move(values), m_Reviewed.size(), m_Game.ViewPly(), m_Theme->GetEvaluationBar());
}

void GameController::pickFromGraph(std::size_t ply) {
    browseTo(ply);
}

std::string GameController::buildPgn() const {
    Chess::Notation::PgnGame game;

    game.StartFen = m_StartFen;
    game.FirstSide = m_Game.FirstSide();
    game.FirstMoveNumber = m_Game.FirstMoveNumber();

    for (const Game::Entry& entry : m_Game.LiveHistory()) game.Moves.push_back(entry.San);

    const std::string opening(m_Game.LiveOpening());

    if (review()) {
        game.Event = m_Imported.Event;
        game.Site = m_Imported.Site;
        game.Round = m_Imported.Round;
        game.Date = m_Imported.Date;
        game.White = m_Imported.White;
        game.Black = m_Imported.Black;
        game.Result = m_Imported.Result;

        // whatever the source wrote stays, ratings and ECO codes included
        bool named = false;

        for (const auto& [key, value] : m_Imported.Tags) {
            named = named || key == "Opening";
            game.Tags.emplace_back(key, value);
        }

        if (!named && !opening.empty()) game.Tags.emplace_back("Opening", opening);

        return Chess::Notation::ToPgn(game);
    }

    if (m_Mode != GameMode::Local) {
        const std::string mine = m_Settings.PlayerName.empty() ? "Player" : m_Settings.PlayerName;
        const std::string theirs = online() ? (m_Net.PeerName().empty() ? "Opponent" : m_Net.PeerName()) : std::string(Chess::EngineName);

        (m_PlayerColor == Chess::PieceColor::White ? game.White : game.Black) = mine;
        (m_PlayerColor == Chess::PieceColor::White ? game.Black : game.White) = theirs;
    }

    const bool finished = m_Game.LiveResult() != GameResult::None;
    game.Result = Chess::Notation::PgnResult(finished, m_Game.LiveWinner());

    const auto stamp = [](const std::tm* time, const char* format) {
        char text[16];
        return time && std::strftime(text, sizeof(text), format, time) ? std::string(text) : std::string();
        };

    // localtime and gmtime share one buffer, so each is formatted before the next call
    const std::string date = stamp(std::localtime(&m_StartedAt), "%Y.%m.%d");
    if (!date.empty()) game.Date = date;

    const std::tm* utc = std::gmtime(&m_StartedAt);
    game.Tags.emplace_back("UTCDate", stamp(utc, "%Y.%m.%d"));
    game.Tags.emplace_back("UTCTime", stamp(utc, "%H:%M:%S"));
    game.Tags.emplace_back("Variant", m_StartFen == Chess::DefaultFEN ? "Standard" : "From Position");
    game.Tags.emplace_back("TimeControl", m_Minutes ? std::to_string(m_Minutes * 60) : "-");

    if (!opening.empty()) game.Tags.emplace_back("Opening", opening);
    if (finished) game.Tags.emplace_back("Termination", m_Game.LiveResult() == GameResult::Abandoned ? "abandoned" : m_Game.LiveResult() == GameResult::Timeout ? "time forfeit" : "normal");

    return Chess::Notation::ToPgn(game);
}

void GameController::notify(std::string text, float seconds) {
    m_Message = std::move(text);
    m_MessageTimer = seconds;
}

void GameController::takeEngineResult() {
    const std::optional<EngineRunner::Result> result = m_Engine.Take();
    if (!result) return;

    if (m_TimingMove && !result->Suggestion) {
        m_ClockTracker.Moved(static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - m_SearchStarted).count()));
        m_TimingMove = false;
    }

    // the search is over, keep its last score
    if (const std::optional<PositionReading> reading = m_Engine.TakeReading()) {
        recordReading(*reading);
    }

    if (!result->Move) return;

    if (result->Suggestion) {
        m_BoardView.MarkSquare(result->Move.StartingSquare);
        return;
    }

    if (m_Game.Over()) return;

    // online: my best move has to reach the opponent too, so it must still be mine to make
    const bool free = !online() || m_Game.Inspecting();

    if (free || (m_Net.Connected() && !asked(OfferKind::Takeback) && m_Game.SideToMove() == m_PlayerColor)) {
        commitMove(result->Move, true);
    }
}

void GameController::updateGame(float deltaTime) {
    // what happened
    checkFlag(deltaTime);
    takeEngineResult();
    pumpNetwork(deltaTime);

    // what ran out of time, starting with a settled config change
    if (m_ConfigDirty && (m_ConfigTimer -= deltaTime) <= 0.f) {
        applyEngineConfig();
        afterPositionChanged();
    }

    if (m_MessageTimer > 0.f) m_MessageTimer -= deltaTime;

    updateOffer(deltaTime);
    updatePlayback(deltaTime);

    // evaluation, then pondering once it is done, then board
    syncReview();
    syncEvaluation();
    startPonderWhenFree();
    syncClock();
    warnLowTime();
    flushSaved(deltaTime);
}

void GameController::updateBoard(float deltaTime) {
    // against the engine or online your pieces can be picked up during the opponent's turn
    const bool canHold = m_Mode != GameMode::Local && !m_Game.Over() && !m_Game.Viewing() && !m_Game.Inspecting() && !modalOpen() && !m_Parked;

    // the start board is held while it previews or an online game is coming back
    const bool held = m_Rejoining || &m_BoardView.Source() != &m_Game;

    m_BoardView.SetInteractive(!held && humanCanMove(), canHold ? std::optional(m_PlayerColor) : std::nullopt);
    m_BoardView.SetInspection(m_Game.Inspecting() && !m_Parked);
    m_BoardView.SetShowCoordinates(m_Settings.ShowCoordinates);
    m_BoardView.Update(deltaTime);

    // static jumps straight to the new value
    m_EvalBar.Update(m_Settings.SmoothAnimations ? deltaTime : 1000.f);
}

void GameController::suspendGame() {
    if (m_Suspended) return;
    m_Suspended = true;

    stopPlayback();
    m_Sfx.SetMuted(true);

    m_Engine.Reset();
    m_Analysis.Stop();
    m_Review.Stop();
    m_PonderPending = false;
    m_TimingMove = false;

    // the opponent is still there online, anyone else waits
    if (!online()) m_Clock.Run(std::nullopt);

    saveSettings();
    writeSaved();
}

void GameController::resumeGame() {
    if (!m_Suspended) return;
    m_Suspended = false;

    m_Sfx.SetMuted(false);
    // the engine picks up where it was, the clock and the eval bar follow by themselves
    afterPositionChanged();
}

void GameController::updateSuspended(float deltaTime) {
    if (online()) checkFlag(deltaTime);

    // the opponent's moves, and a friend joining while the code is being sent to them
    pumpNetwork(deltaTime);

    if (!online()) return;

    updateOffer(deltaTime);
    syncClock();
    flushSaved(deltaTime);
}

void GameController::rematch() {
    if (online()) offerRematch();
    else restartGame();
}
