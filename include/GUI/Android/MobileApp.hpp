#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "GUI/Shared/App/GameController.hpp"

// the phone frontend: one column, bottom sheets and touch
class MobileApp final : public GameController {
public:
    [[nodiscard]]
    bool Load();

    void SetScreen(sf::Vector2u size);

    void TouchDown(sf::Vector2i position);
    void TouchMove(sf::Vector2i position);
    void TouchUp(sf::Vector2i position);
    // false once there is nothing left to back out of, so the app should close
    [[nodiscard]]
    bool Back();
    // about to leave the screen, the system may not give another chance
    void Pause();
    void Resume();
    // called instead of Update and Render while away
    void Background(float deltaTime);

    void Update(float deltaTime);
    void Render(sf::RenderTarget& target) const;

private:
    enum class Kind : uint8_t {
        Menu, NewGame, Import, Wait, Share, Welcome, Confirm, Options
    };

    struct Sheet {
        Kind What;
        std::unique_ptr<UI::Widget> Body;
        float Scroll{0.f};
        float Height{0.f}; // of the body
        sf::FloatRect Frame;
        bool Closed{false};
    };

    // something drawn by the screen itself that can be tapped
    struct Tap {
        sf::FloatRect Area;
        std::function<void()> Action;
    };

    // what the finger on the screen is doing
    enum class Gesture : uint8_t {
        None,
        Pending, // not yet a tap or a scroll
        Held,    // rested on a control, which now has the press
        Scroll,  // no control hears of this touch again
        Board,
        Stop     // caught a gliding list
    };

    bool modalOpen() const override {
        return m_Sheet != nullptr;
    }
    void askConfirm(std::string title, std::string text, std::string confirmLabel, std::function<void()> onConfirm) override;
    void dismissModal() override;
    void showOnlineWait() override;
    void hideOnlineWait() override;
    void onGameShown() override;
    void relayout() override {
        layout();
    }

    void buildControls();
    void layout();
    void layoutSheet();
    void openSheet(Kind kind, std::unique_ptr<UI::Widget> body);
    void reapSheets();
    void openMenu(std::size_t tab = 0);
    void openNewGame(NewGameTab tab);
    void openOptions();
    void openShare();
    void syncControls();
    void syncTextBox();
    void closeTextBox();
    // where the phone's box goes over the picked field
    [[nodiscard]]
    sf::IntRect fieldArea() const;
    void syncStrip();
    void press(sf::Vector2f position);
    void release(sf::Vector2f position);
    // the controls on screen, sheet or page
    [[nodiscard]]
    std::vector<UI::Button*> buttons() const;

    void renderHome(const UI::Painter& painter) const;
    void renderGame(const UI::Painter& painter) const;
    void renderStrip(const UI::Painter& painter) const;

    [[nodiscard]]
    float unit(float units) const noexcept {
        return m_Ctx.Px(units);
    }

    sf::Vector2u m_Screen{400u, 860u};
    bool m_LanVisible{false};

    std::unique_ptr<Sheet> m_Sheet;
    std::unique_ptr<Sheet> m_NextSheet;
    std::size_t m_MenuTab{0};
    NewGameTab m_NewTab{NewGameTab::Engine};

    // game screen
    std::unique_ptr<Panel::PlayerCard> m_TopCard, m_BottomCard;
    std::unique_ptr<Panel::EvalGraph> m_Graph;
    std::unique_ptr<UI::Button> m_OptionsButton, m_FlipButton, m_HintButton, m_UndoButton, m_InspectButton, m_RematchButton, m_AnalyseButton;
    std::unique_ptr<UI::Button> m_Accept, m_Decline;
    std::unique_ptr<UI::Countdown> m_Countdown; // time left on an offer
    std::vector<UI::Button*> m_Bottom;

    // home screen
    std::unique_ptr<UI::Button> m_EngineCard, m_LocalCard, m_HostCard, m_JoinCard, m_ImportCard;
    std::unique_ptr<BoardView> m_Thumbnail;
    sf::Texture m_Logo;
    bool m_HasLogo{false};

    // options sheet, kept to follow what is possible
    UI::Button* m_BestMoveOption{nullptr};
    UI::Button* m_InspectOption{nullptr};
    UI::Button* m_DrawOption{nullptr};
    UI::Button* m_ResignOption{nullptr};

    sf::FloatRect m_Header, m_EvalArea, m_BoardArea, m_OpeningArea, m_StripArea, m_GraphArea, m_BannerArea;
    sf::FloatRect m_NewArea, m_TitleArea, m_MenuArea, m_PrevArea, m_NextArea, m_ContinueArea;
    bool m_GraphReplacesCard{false};

    // the move strip, widths are measured once per move
    std::vector<std::string> m_Moves;
    bool m_StripBadges{false}; // every move keeps room for one, so nothing shifts
    std::vector<float> m_MoveLeft; // where each move starts, one more for the end
    float m_StripScroll{0.f};
    std::size_t m_StripView{0};

    // touch
    Gesture m_Gesture{Gesture::None};
    sf::Vector2f m_Start, m_Finger{-1.f, -1.f};
    float m_HeldFor{0.f};
    float m_Fling{0.f}, m_Moved{0.f};
    bool m_ScrollingStrip{false};

    UI::TextField* m_Field{nullptr};
    bool m_FieldOpened{false};
    sf::IntRect m_FieldArea;
};
