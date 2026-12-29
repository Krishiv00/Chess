#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>

#include "GUI/Desktop/MoveList.hpp"
#include "GUI/Shared/App/GameController.hpp"

// the desktop frontend: board beside a side panel, dialogs, mouse and keyboard
class Application final : public GameController {
private:
    bool modalOpen() const override {
        return m_Dialog != nullptr;
    }
    void askConfirm(std::string title, std::string text, std::string confirmLabel, std::function<void()> onConfirm) override;
    void dismissModal() override {
        closeDialog();
    }
    void showOnlineWait() override {
        openOnlineWait();
    }
    void hideOnlineWait() override;
    void onGameShown() override;
    void relayout() override {
        layout();
    }

    // the game Continue would bring back, on the board while the button is hovered
    void setPreview(bool shown);

    void buildPanel();
    void syncPanel();
    void layout();
    void reapDialogs();
    void showDialog(std::unique_ptr<UI::Dialog> dialog);
    void closeDialog();
    void openMenu(std::size_t tab = 0);
    void openNewGame(std::optional<NewGameTab> tab = std::nullopt);
    void openImport();
    void openConfirm(std::string title, std::string text, std::string confirmLabel, std::function<void()> onConfirm, std::function<void()> onCancel = {});
    void openOnlineWait();
    void openShare();
    void openWelcome();

    sf::Vector2u m_WindowSize;
    sf::FloatRect m_EvalBarRect;
    sf::FloatRect m_PanelRect;

    std::unique_ptr<UI::Column> m_Panel;
    Panel::PlayerCard* m_TopCard{nullptr};
    Panel::PlayerCard* m_BottomCard{nullptr};
    Panel::MoveList* m_MoveList{nullptr};
    Panel::EvalGraph* m_Graph{nullptr};
    UI::Button* m_ContinueButton{nullptr};
    UI::Label* m_BannerText{nullptr};
    UI::Label* m_GreetingText{nullptr};
    UI::Label* m_HomeHint{nullptr};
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

    std::unique_ptr<UI::Dialog> m_Dialog;
    std::unique_ptr<UI::Dialog> m_NextDialog;

    bool m_Previewing{false};
    float m_HoverTime{0.f};

    // parts of the waiting dialog, null while it is closed
    const UI::Dialog* m_WaitDialog{nullptr};

public:
    void SetTargetSize(sf::Vector2u size);

    void SetWindowState(sf::Vector2u restoredSize, bool maximized);

    [[nodiscard]]
    bool LoadResources();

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
