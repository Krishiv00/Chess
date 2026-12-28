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

#include "GUI/BoardView.hpp"
#include "GUI/Game/Clock.hpp"
#include "GUI/Game/EngineRunner.hpp"
#include "GUI/Game/Game.hpp"
#include "GUI/Net/Session.hpp"
#include "GUI/Settings.hpp"
#include "GUI/SoundSystem.hpp"
#include "GUI/Themes.hpp"
#include "GUI/UI/UI.hpp"
#include "GUI/UI/Widgets.hpp"

namespace Panel {
    class PlayerCard;
    class MoveList;
    class EvalGraph;
}

class PieceSets final {
public:
    struct Entry {
        std::string Id;
        std::string Name;
        std::filesystem::path Path;
    };

private:
    std::vector<Entry> m_Entries;
    mutable std::vector<std::optional<sf::Texture>> m_Previews;
    mutable std::vector<bool> m_PreviewTried;

public:
    void Scan(const std::filesystem::path& directory);

    [[nodiscard]]
    inline std::size_t Count() const noexcept {
        return m_Entries.size();
    }

    [[nodiscard]]
    inline const Entry& At(std::size_t index) const {
        return m_Entries[index];
    }

    [[nodiscard]]
    std::size_t IndexOf(const std::string& id) const;

    [[nodiscard]]
    const sf::Texture* Preview(std::size_t index) const;
};

class Application final {
private:
    // order of the tabs in the New Game dialog
    enum class NewGameTab : std::size_t {
        Engine, Local, Host, Join
    };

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
    bool startNewGame(GameMode mode, bool playAsBlack, const std::string& fen, int minutes = 0, const SavedGame* resume = nullptr);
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
        return m_Minutes > 0 && !m_Home && !review();
    }

    void syncClock();
    void checkFlag(float deltaTime);
    void flagGame(Chess::PieceColor loser);
    // my move to the opponent, with the time I have left after it
    void sendMove(Chess::Move move);

    // review graph, one position after another in the background
    void syncReview();
    void syncGraph();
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
    // the saved position on the board while Continue is hovered
    void setPreview(bool shown);
    void applyDisplay();

    // start screen and imported games
    [[nodiscard]]
    inline bool review() const noexcept {
        return m_Mode == GameMode::Review;
    }
    void openImport();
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

    // UI
    void buildPanel();
    void syncPanel();
    void syncGreeting();
    void layout();
    void reapDialogs();
    void showDialog(std::unique_ptr<UI::Dialog> dialog);
    void closeDialog();
    void openMenu(std::size_t tab = 0);
    void addProfilePicker(UI::Column& column, const std::string& title);
    void addTimePicker(UI::Column& column);
    void openNewGame(std::optional<NewGameTab> tab = std::nullopt);
    void openConfirm(std::string title, std::string text, std::string confirmLabel, std::function<void()> onConfirm, std::function<void()> onCancel = {});
    void openOnlineWait();
    void openShare();
    void openWelcome();

    Game m_Game;
    // start screen, the board is ready for a local game
    bool m_Home{true};
    // headers of the imported game
    Chess::Notation::PgnGame m_Imported;
    EngineRunner m_Engine;

    // separate analyser engine so the game search state stays clean
    AnalysisRunner m_Analysis;

    // fills the review graph, on its own so the bar stays live
    AnalysisRunner m_Review;
    // every position of the imported game, side lines don't change it
    std::vector<Chess::Game> m_ReviewLine;
    // white's winning confidence for the positions done so far, from the start
    std::vector<float> m_ReviewScores;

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

    // layout and widgets
    sf::Vector2u m_WindowSize;
    sf::FloatRect m_EvalBarRect;
    sf::FloatRect m_PanelRect;

    BoardView m_BoardView{m_Game, m_PieceTexture};
    EvaluationBar m_EvalBar;

    std::unique_ptr<UI::Column> m_Panel;
    Panel::PlayerCard* m_TopCard{nullptr};
    Panel::PlayerCard* m_BottomCard{nullptr};
    Panel::MoveList* m_MoveList{nullptr};
    Panel::EvalGraph* m_Graph{nullptr};
    UI::Button* m_ContinueButton{nullptr};
    UI::Label* m_BannerText{nullptr};
    UI::Label* m_GreetingText{nullptr};
    UI::Button* m_HintButton{nullptr};
    UI::Button* m_BestMoveButton{nullptr};
    UI::Button* m_PlayButton{nullptr};
    UI::Button* m_InspectButton{nullptr};
    UI::Button* m_DrawButton{nullptr};
    UI::Button* m_ResignButton{nullptr};
    UI::Button* m_FirstButton{nullptr};
    UI::Button* m_PrevButton{nullptr};
    UI::Button* m_NextButton{nullptr};
    UI::Button* m_LastButton{nullptr};
    UI::Button* m_UndoButton{nullptr};
    UI::Button* m_RematchButton{nullptr};
    UI::Button* m_AnalyseButton{nullptr};

    // time to the next step, set while the history is playing
    std::optional<float> m_Playback;
    std::unique_ptr<UI::Dialog> m_Dialog;
    std::unique_ptr<UI::Dialog> m_NextDialog;

    // banner message and offer countdown
    std::string m_Message;
    float m_MessageTimer{0.f};


    std::string m_StartFen;
    std::time_t m_StartedAt{0};
    bool m_FirstRun{false};

    // new game dialog state, lives as long as the app
    // 0 white, 1 random, 2 black
    int m_EngineSide{0};
    int m_HostSide{1};
    // the running engine game drew its colour at random, so rematches swap it
    bool m_EngineRandomSide{false};
    std::string m_NewGameFen;
    bool m_NewGameEval{true};
    bool m_NewGameAssist{false};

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

    // picked in the new game dialog, remembered once a game starts with it
    int m_NewGameMinutes{0};

    // continue
    std::filesystem::path m_SavePath;
    std::optional<SavedGame> m_Saved; // offered on the start screen
    std::optional<Game> m_Preview; // its position, only built if there is one
    bool m_HomeFlipped{false};
    bool m_Rejoining{false}; // getting back into the saved online game
    bool m_SaveDirty{false};
    bool m_OnDisk{false}; // there is a save file, spares asking the disk
    float m_HeartbeatTimer{0.f};
    int m_RejoinSeconds{-1}; // what the Continue button last showed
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

    // parts of the waiting dialog, null while it is closed
    const UI::Dialog* m_WaitDialog{nullptr};
    UI::Label* m_WaitCode{nullptr};
    UI::Label* m_WaitStatus{nullptr};
    UI::Header* m_WaitHeader{nullptr};

public:
    Application();
    ~Application();

    void SetTargetSize(sf::Vector2u size);

    void SetWindowState(sf::Vector2u restoredSize, bool maximized);

    [[nodiscard]]
    bool LoadResources(const std::filesystem::path& root);

    // what nothing needs until the player acts, loaded once the first frame is up
    void LoadDeferred(const std::filesystem::path& root);

    void Update(float deltaTime, sf::Vector2i mousePosition);
    void Render(sf::RenderTarget& target, sf::Vector2i mousePosition) const;

    [[nodiscard]]
    UI::CursorKind CursorAt(sf::Vector2i position) const;

    void HandleKeyPressed(sf::Keyboard::Scancode key, bool control, bool shift);
    void HandleTextEntered(char32_t unicode);
    void HandleMouseButtonPressed(sf::Mouse::Button button, sf::Vector2i position);
    void HandleMouseButtonReleased(sf::Mouse::Button button, sf::Vector2i position);
    void HandleMouseMoved(sf::Vector2i position);
    void HandleMouseWheel(sf::Vector2i position, float delta);
};
