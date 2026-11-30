#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "SFML/Graphics.hpp"

#include "Chess/Chess.hpp"

#include "GUI/Game/EngineRunner.hpp"
#include "GUI/Game/Game.hpp"

#include "GUI/Net/Session.hpp"

#include "GUI/BoardView.hpp"
#include "GUI/Settings.hpp"
#include "GUI/SoundSystem.hpp"
#include "GUI/Themes.hpp"
#include "GUI/UI/UI.hpp"
#include "GUI/UI/Widgets.hpp"

namespace Panel {
    class PlayerCard;
    class MoveList;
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
    [[nodiscard]]
    Chess::PieceColor engineColor() const noexcept;

    [[nodiscard]]
    Chess::PieceColor humanSide() const noexcept;

    [[nodiscard]]
    bool humanCanMove() const noexcept;

    // Game flow
    bool startNewGame(GameMode mode, bool playAsBlack, const std::string& fen, bool playSound = true);
    void applyMove(Chess::Move move, bool animate);
    void afterPositionChanged();
    void startSearch(bool suggestion);
    void playBestMove();
    void toggleInspection();
    void offerDraw();
    void resign();
    void concludeIfOver();
    void endGame();
    void updateEvaluation();
    void restartEngineGame();
    void startOfferTimer(float seconds);

    [[nodiscard]]
    bool canRematch() const noexcept;

    [[nodiscard]]
    bool engineAssist() const noexcept;

    [[nodiscard]]
    std::string buildPgn() const;
    void notify(std::string text, float seconds = 3.f);

    // Online
    [[nodiscard]]
    inline bool online() const noexcept {
        return m_Mode == GameMode::Online;
    }

    [[nodiscard]]
    Net::Session::Config netConfig() const;

    [[nodiscard]]
    bool evalBarVisible() const noexcept;

    void startHosting(const std::string& fen, bool evalBar, bool assist);
    void startJoining(const std::string& code);
    bool beginOnlineGame(bool playAsBlack, const std::string& fen);
    void leaveInspection();
    void offerRematch();
    void answerRematch(bool accept);
    void restartOnline();
    void pumpNetwork(float deltaTime);
    void handleNetEvent(const Net::Event& event);
    void receiveMove(const std::string& uci);
    void dropOnline(const std::string& reason);
    void forfeitOpponent(const std::string& reason);
    void kickOpponent(const std::string& reason);

    // Settings
    void applyEngineConfig();
    void scheduleEngineConfig();
    void applySound();
    void setTheme(std::size_t index);
    bool setPieceSet(std::size_t index);
    void saveSettings() const;

    // UI
    void buildPanel();
    void syncPanel();
    void layout();
    void reapDialogs();
    void showDialog(std::unique_ptr<UI::Dialog> dialog);
    void closeDialog();
    void openMenu();
    void openNewGame();
    void openConfirm(std::string title, std::string text, std::string confirmLabel, std::function<void()> onConfirm);
    void openOnlineWait();
    void openNotation();
    void openWelcome();

    Game m_Game;
    EngineRunner m_Engine;

    // separate analyser engine to not currupt search state
    Chess::Engine m_Analysis{32};

    GameMode m_Mode{GameMode::Local};
    Chess::PieceColor m_PlayerColor{Chess::PieceColor::White};
    Chess::PieceColor m_LastEngineColor{Chess::PieceColor::White};

    Settings m_Settings;
    std::filesystem::path m_SettingsPath;
    bool m_ConfigDirty{false};
    float m_ConfigTimer{0.f};

    // Resources
    sf::Font m_UIFont;
    sf::Font m_DisplayFont;
    sf::Texture m_IconTexture;
    sf::Texture m_PieceTexture;
    PieceSets m_PieceSets;
    SfxPlayer m_Sfx;

    // Look
    std::size_t m_ThemeIdx{0};
    std::size_t m_PieceIdx{0};
    std::unique_ptr<Themes::Theme> m_Theme;
    UI::Context m_Ctx;

    // Layout and widgets
    sf::Vector2u m_WindowSize;
    sf::FloatRect m_EvalBarRect;
    sf::FloatRect m_PanelRect;

    BoardView m_BoardView{m_Game, m_PieceTexture};
    EvaluationBar m_EvalBar;

    std::unique_ptr<UI::Column> m_Panel;
    Panel::PlayerCard* m_TopCard{nullptr};
    Panel::PlayerCard* m_BottomCard{nullptr};
    Panel::MoveList* m_MoveList{nullptr};
    UI::Label* m_BannerText{nullptr};
    UI::Button* m_HintButton{nullptr};
    UI::Button* m_PlayButton{nullptr};
    UI::Button* m_InspectButton{nullptr};
    UI::Button* m_DrawButton{nullptr};
    UI::Button* m_ResignButton{nullptr};

    std::unique_ptr<UI::Dialog> m_Dialog;
    std::unique_ptr<UI::Dialog> m_NextDialog;

    std::string m_Message;
    float m_MessageTimer{0.f};

    float m_DrawOfferTimer{0.f};
    float m_OfferTotal{1.f};

    std::string m_StartFen;
    bool m_FirstRun{false};

    // what the new game dialog shows, lives as long as the app does
    GameMode m_NewGameMode{GameMode::Local};
    bool m_NewGameBlack{false};
    bool m_NewGameJoin{false};
    bool m_NewGameEval{true};
    bool m_NewGameAssist{false};
    std::string m_NewGameFen;

    // Online
    Net::Session m_Net;
    bool m_NetHost{false};
    bool m_NetHostBlack{false};
    bool m_NetBegun{false};
    bool m_NetEval{true};
    bool m_NetAssist{false};
    std::string m_NetFen;

    enum class Rematch : uint8_t { None, Sent, Received };
    Rematch m_Rematch{Rematch::None};
    float m_RematchTimer{0.f};
    UI::Button* m_RematchButton{nullptr};
    std::string m_JoinCode;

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

    void Update(float deltaTime, sf::Vector2i mousePosition);
    void Render(sf::RenderTarget& target, sf::Vector2i mousePosition) const;

    [[nodiscard]]
    UI::CursorKind CursorAt(sf::Vector2i position) const;

    [[nodiscard]]
    bool HandleKeyPressed(sf::Keyboard::Scancode key, bool control);

    void HandleTextEntered(char32_t unicode);
    void HandleMouseButtonPressed(sf::Mouse::Button button, sf::Vector2i position);
    void HandleMouseButtonReleased(sf::Mouse::Button button, sf::Vector2i position);
    void HandleMouseMoved(sf::Vector2i position);
    void HandleMouseWheel(sf::Vector2i position, float delta);
};
