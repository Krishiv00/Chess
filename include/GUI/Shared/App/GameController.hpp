#pragma once

#include <cstdint>
#include <ctime>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "SFML/Graphics.hpp"

#include "Chess/Chess.hpp"

#include "GUI/Shared/App/ReviewRunner.hpp"
#include "GUI/Shared/App/Clock.hpp"
#include "GUI/Shared/App/EngineRunner.hpp"
#include "GUI/Shared/App/Game.hpp"
#include "GUI/Shared/App/PieceSets.hpp"
#include "GUI/Shared/App/Settings.hpp"
#include "GUI/Shared/App/SoundSystem.hpp"
#include "GUI/Shared/Net/Session.hpp"
#include "GUI/Shared/UI/BoardView.hpp"
#include "GUI/Shared/UI/GameWidgets.hpp"
#include "GUI/Shared/UI/Themes.hpp"
#include "GUI/Shared/UI/UI.hpp"
#include "GUI/Shared/UI/Widgets.hpp"

// which actions make sense right now
struct Controls {
    bool Hint{false};
    bool BestMove{false}, Thinking{false}; // Thinking turns it into Skip
    bool Inspect{false}, Inspecting{false};
    bool Draw{false}, Resign{false}, Undo{false};
    bool Back{false}, Play{false}, Playing{false}, Forward{false};
    bool Rematch{false}, Analyse{false};
};

// the game itself: rules, clocks, engine, saving, review and online play.
// frontends derive from it and add the screen
class GameController {
protected:
    // ---- what each frontend provides

    // something is in front of the board and takes the input
    [[nodiscard]]
    virtual bool modalOpen() const = 0;
    virtual void askConfirm(std::string title, std::string text, std::string confirmLabel, std::function<void()> onConfirm) = 0;
    virtual void dismissModal() = 0;
    // the screen for waiting on an online game, hidden once it starts or fails
    virtual void showOnlineWait() = 0;
    virtual void hideOnlineWait() = 0;
    // a game was put on the board, sizes may need working out again
    virtual void onGameShown() = 0;
    // a setting changed how much room things need
    virtual void relayout() = 0;

    // ---- forms, shown in dialogs or sheets

    // order of the tabs for a new game
    enum class NewGameTab : std::size_t {
        Engine, Local, Host, Join
    };

    struct SettingsSection {
        std::string Name;
        std::string Text;
        std::function<void()> Reset;
    };

    void addProfilePicker(UI::Column& column, const std::string& title);
    void addTimePicker(UI::Column& column);
    [[nodiscard]]
    std::unique_ptr<UI::Column> engineSettings();
    [[nodiscard]]
    std::unique_ptr<UI::Column> displaySettings();
    [[nodiscard]]
    std::unique_ptr<UI::Column> soundSettings();
    [[nodiscard]]
    std::unique_ptr<UI::Column> onlineSettings();
    [[nodiscard]]
    std::vector<SettingsSection> settingsSections();
    // fields mirror the starting position across tabs, submit is what the start button does
    [[nodiscard]]
    std::unique_ptr<UI::Column> newGameForm(NewGameTab kind, const std::shared_ptr<std::vector<UI::TextField*>>& fields, std::function<void()>& submit);
    [[nodiscard]]
    std::unique_ptr<UI::Column> importForm();
    [[nodiscard]]
    std::unique_ptr<UI::Column> waitForm();
    void updateOnlineWait();
    [[nodiscard]]
    std::unique_ptr<UI::Column> shareForm();
    [[nodiscard]]
    std::unique_ptr<UI::Column> welcomeForm();
    [[nodiscard]]
    std::unique_ptr<UI::Column> confirmForm(std::string title, std::string text, std::string confirmLabel, std::function<void()> onConfirm, std::function<void()> onCancel = {});

    // new game form state, lives as long as the app
    // 0 white, 1 random, 2 black
    int m_EngineSide{0};
    int m_HostSide{1};
    std::string m_NewGameFen;
    bool m_NewGameEval{true};
    bool m_NewGameAssist{false};
    // picked in the form, remembered once a game starts with it
    int m_NewGameMinutes{0};

    // parts of the waiting form, null while it is closed
    UI::Label* m_WaitCode{nullptr};
    UI::Label* m_WaitStatus{nullptr};
    UI::Header* m_WaitHeader{nullptr};

    // ---- what a frontend shows

    [[nodiscard]]
    Controls controls() const;
    [[nodiscard]]
    bool bannerVisible() const;
    [[nodiscard]]
    std::string bannerText() const;
    [[nodiscard]]
    Panel::PlayerCard::Data playerInfo(Chess::PieceColor color) const;
    // width is for cutting a long name short
    [[nodiscard]]
    std::string greeting(float width) const;
    [[nodiscard]]
    std::string continueNote() const;
    void syncGraph(Panel::EvalGraph& graph);

    // ---- loading and the frame

    // settings, fonts, pieces and theme
    [[nodiscard]]
    bool loadGame();
    // the start board, and the saved game if there is one
    void startFirstGame();
    // clocks, engine, network and saving
    void updateGame(float deltaTime);
    void updateBoard(float deltaTime);
    void rematch();

    // for an app that leaves the screen: saves, silences, and stops every search.
    // offline clocks pause, an online game carries on
    void suspendGame();
    void resumeGame();
    // keeps an online game or a waiting host alive meanwhile
    void updateSuspended(float deltaTime);
    bool m_Suspended{false};

    // one question can be open at a time, from either side
    enum class OfferKind : uint8_t {
        None, Draw, Takeback, Rematch
    };

    struct Offer {
        OfferKind Kind{OfferKind::None};
        Chess::PieceColor By{Chess::PieceColor::White};
        std::size_t Ply{0}; // history size when asked
        float Left{0.f};
        float Total{0.f}; // none while the engine thinks it over
    };

    [[nodiscard]]
    Chess::PieceColor engineColor() const noexcept;

    [[nodiscard]]
    Chess::PieceColor humanSide() const noexcept;

    [[nodiscard]]
    bool humanCanMove() const noexcept;

    // game flow
    // resume: carry the saved game on instead of starting over
    bool startNewGame(GameMode mode, bool playAsBlack, const std::string& fen, int minutes = 0, const SavedGame* resume = nullptr, bool quiet = false);

    // home and back: a game left behind stays in memory, online ones carry on there
    void goHome();
    void returnToGame();
    // gives up the game left behind, before something else takes its place
    void dropParked();
    // asks first if what comes next would forfeit an online game
    void leaveOnlineFirst(std::function<void()> then);
    // the card over the board for a finished game
    void showResult();
    void applyMove(Chess::Move move, bool animate);
    // a move from this side of the board, told to the opponent when it counts
    void commitMove(Chess::Move move, bool animate);
    // the model changes under the board: half made moves are dropped and the pieces glide over
    void changeBoard(const std::function<void()>& change);
    void takeEngineResult();
    // before my own move: from anywhere but the end of the current line it starts a side line
    void branchIfNeeded();
    void afterPositionChanged();
    void startSearch(bool suggestion);
    [[nodiscard]]
    SearchLimit searchLimit() const;
    void warnLowTime();
    void playBestMove();
    void toggleInspection();
    void offerDraw();
    void resign();
    void concludeIfOver();
    void endGame();
    void syncEvaluation();
    void recordReading(const PositionReading& reading);
    // the engine's score for the position it moved from also holds after that move
    void startPonderWhenFree();
    void decideDraw(const Chess::Evaluation& evaluation);
    void playMoveSound(Chess::Move move, Chess::PieceColor mover);

    // clocks, only running games of the app's own have one
    [[nodiscard]]
    inline bool timed() const noexcept {
        // left behind, only an online clock carries on
        return m_Minutes > 0 && (!m_Home || (m_Parked && online())) && !review();
    }

    void syncClock();
    void checkFlag(float deltaTime);
    void flagGame(Chess::PieceColor loser);
    // my move to the opponent, with the time I have left after it
    void sendMove(Chess::Move move);

    // review graph, one position after another in the background
    void syncReview();
    void pickFromGraph(std::size_t ply);

    // the unfinished game on disk
    void loadSaved();
    void continueSaved();
    void writeSaved();
    // writes what changed this frame, and marks an online game as still alive
    void flushSaved(float deltaTime);
    void discardSaved();
    // gives up on getting back into a saved online game
    void abandonRejoin();
    void applyDisplay();

    // start screen and imported games
    [[nodiscard]]
    inline bool review() const noexcept {
        return m_Mode == GameMode::Review;
    }
    void loadPgn(const Chess::Notation::ParsedPgn& pgn);
    // opens the game just finished in review
    void analyseGame();

    // looking back at old moves
    // every walk through the history comes through here, so anything but playback itself stops it
    void browseTo(std::size_t ply, bool fromPlayback = false);
    void togglePlayback();
    void updatePlayback(float deltaTime);
    inline void stopPlayback() noexcept {
        m_Playback.reset();
    }
    void snapToLive();
    void dropSearch();

    // take backs
    [[nodiscard]]
    std::size_t undoPlies(Chess::PieceColor requester) const noexcept;
    [[nodiscard]]
    std::size_t availableUndo() const noexcept;
    void requestUndo();
    void performUndo(std::size_t plies);
    void restartGame();
    // offers: draw, take back and rematch
    void openOffer(OfferKind kind, Chess::PieceColor by, float seconds);
    void answerOffer(bool accept);
    void acceptDraw();
    void updateOffer(float deltaTime);
    // an offer is open and it is for this screen to answer
    [[nodiscard]]
    inline bool answerable() const noexcept {
        return m_Offer.Kind != OfferKind::None && (m_Mode == GameMode::Local || (online() && m_Offer.By != m_PlayerColor));
    }
    // I asked the opponent and they have not answered yet
    [[nodiscard]]
    inline bool asked(OfferKind kind) const noexcept {
        return m_Offer.Kind == kind && m_Offer.By == m_PlayerColor;
    }

    [[nodiscard]]
    bool canRematch() const noexcept;

    [[nodiscard]]
    bool engineAssist() const noexcept;

    [[nodiscard]]
    std::string buildPgn() const;
    void notify(std::string text, float seconds = 3.f);

    // online
    [[nodiscard]]
    inline bool online() const noexcept {
        return m_Mode == GameMode::Online;
    }

    [[nodiscard]]
    Net::Session::Config netConfig() const;

    [[nodiscard]]
    bool evalBarVisible() const noexcept;

    void startHosting(const std::string& fen, bool playAsBlack, bool randomSide, bool evalBar, bool assist, int minutes);
    void startJoining(const std::string& code);
    bool beginOnlineGame(bool playAsBlack, const std::string& fen);
    // back to the live position, or to where the side line started
    void leaveInspection(bool toBranch = false);
    void offerRematch();
    void startHostedGame();
    void sendSync();
    void restartOnline();
    void pumpNetwork(float deltaTime);
    void handleNetEvent(const Net::Event& event);
    void receiveMove(const std::string& text);
    void dropOnline(const std::string& reason);
    void forfeitOpponent(const std::string& reason);
    void kickOpponent(const std::string& reason);

    // settings
    void applyEngineConfig();
    void scheduleEngineConfig();
    void applySound();
    void setTheme(std::size_t index);
    bool setPieceSet(std::size_t index);
    void saveSettings() const;

    Game m_Game;
    // start screen, the board is ready for a local game
    bool m_Home{true};
    // a game left for the home screen, still held in m_Game
    bool m_Parked{false};
    // what the board shows at home meanwhile, so the parked game is left alone
    Game m_HomeBoard;
    // it ended while parked, the result card is still owed
    bool m_ResultDue{false};
    // an imported game comes back the way it was turned
    bool m_ParkedFlipped{false};
    // headers of the imported game
    Chess::Notation::PgnGame m_Imported;
    EngineRunner m_Engine;

    // separate analyser engine so the game search state stays clean
    AnalysisRunner m_Analysis;

    // the one source for badges, graph and eval bar in a review
    ReviewRunner m_Review;
    std::vector<MoveClass> m_ReviewClasses;
    sf::Texture m_BadgeTexture;
    // every position of the imported game, side lines don't change it
    std::vector<Chess::Game> m_ReviewLine;
    // the side line on the board, empty otherwise
    std::vector<Chess::Game> m_SideLine;
    // results for the line on the board, as far as they are done
    std::vector<Reviewed> m_Reviewed;

    // best score seen per position of this game, so none is searched twice
    std::unordered_map<uint64_t, Reading> m_Readings;
    // waits for the analysis to leave the CPU free
    bool m_PonderPending{false};

    Offer m_Offer;
    // a declined request can't be repeated before another move
    std::optional<std::size_t> m_TakebackDeclined;
    // online undos so far and the length left by the last one, to resync after a reconnect
    unsigned int m_UndoCount{0};
    std::size_t m_UndoTo{0};

    GameMode m_Mode{GameMode::Local};
    Chess::PieceColor m_PlayerColor{Chess::PieceColor::White};

    Settings m_Settings;
    std::filesystem::path m_SettingsPath;
    bool m_ConfigDirty{false}; // engine change waiting for the stepper to settle
    float m_ConfigTimer{0.f};

    // resources
    sf::Font m_UIFont;
    sf::Font m_DisplayFont;
    sf::Texture m_IconTexture;
    sf::Texture m_PieceTexture;
    PieceSets m_PieceSets;
    SfxPlayer m_Sfx;

    // look
    std::size_t m_ThemeIdx{0};
    std::size_t m_PieceIdx{0};
    std::unique_ptr<Themes::Theme> m_Theme;
    UI::Context m_Ctx;

    // the board and its eval bar, placed by the frontend

    BoardView m_BoardView{m_Game, m_PieceTexture};
    EvaluationBar m_EvalBar;

    // time to the next step, set while the history is playing
    std::optional<float> m_Playback;

    // banner message and offer countdown
    std::string m_Message;
    float m_MessageTimer{0.f};


    std::string m_StartFen;
    std::time_t m_StartedAt{0};
    bool m_FirstRun{false};

    // the running engine game drew its colour at random, so rematches swap it
    bool m_EngineRandomSide{false};

    // time control of the running game, minutes per side, 0 = none
    int m_Minutes{0};
    ChessClock m_Clock;
    // the last time each side reported online, it can only go down
    int64_t m_Reported[2]{};
    float m_FlagWait{0.f};
    // lag and starting clock for the engine's own moves, the same as the uci side keeps
    Chess::ClockTracker m_ClockTracker;
    std::chrono::steady_clock::time_point m_SearchStarted{};
    bool m_TimingMove{false};

    // which sides have had their low time warning
    bool m_LowWarned[2]{};


    // continue
    std::filesystem::path m_SavePath;
    std::optional<SavedGame> m_Saved; // offered on the start screen
    std::optional<Game> m_Preview; // its position, only built if there is one
    bool m_Rejoining{false}; // getting back into the saved online game
    bool m_SaveDirty{false};
    std::string m_SavedNote; // the saved game in a line
    bool m_OnDisk{false}; // there is a save file, spares asking the disk
    float m_HeartbeatTimer{0.f};
    bool m_Loaded{false};

    // online
    Net::Session m_Net;
    bool m_NetHost{false};
    bool m_NetHostBlack{false};
    bool m_NetRandomSide{false};
    bool m_NetBegun{false}; // the online game has started
    // host's choices, sent with Start
    bool m_NetEval{true};
    bool m_NetAssist{false};
    int m_NetMinutes{0};
    std::string m_NetFen;

    std::string m_JoinCode;

    GameController();
    virtual ~GameController();

public:
    GameController(const GameController&) = delete;
    GameController& operator=(const GameController&) = delete;

    // what nothing needs until the player acts, loaded once the first frame is up
    void LoadDeferred();
};
