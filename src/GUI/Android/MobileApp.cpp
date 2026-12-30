#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

#include "GUI/Android/MobileApp.hpp"
#include "GUI/Android/System.hpp"
#include "GUI/Shared/Platform.hpp"
#include "GUI/Shared/Tables.hpp"

namespace {
    // design units, the screen is 400 of them wide
    constexpr float HeaderHeight = 52.f, CardHeight = 56.f, OpeningHeight = 20.f, StripHeight = 44.f;
    constexpr float ControlsHeight = 60.f, BottomPad = 12.f, EvalWidth = 18.f, ArrowWidth = 44.f;
    constexpr float Slop = 8.f, HoldDelay = 0.4f;

    const sf::Vector2f Away{-10000.f, -10000.f};

    sf::FloatRect Rect(float x, float y, float w, float h) {
        return sf::FloatRect({x, y}, {w, h});
    }
}

bool MobileApp::Load() {
    if (!loadGame()) return false;

    m_Ctx.OnTextFocus = [this](UI::TextField& field) {
        m_Field = &field;
        m_FieldOpened = false;
    };

    m_HasLogo = m_Logo.loadFromFile(Platform::AssetPath("icon.png"));
    if (m_HasLogo) {
        m_Logo.setSmooth(true);
        (void)m_Logo.generateMipmap();
    }

    buildControls();
    startFirstGame();

    if (m_FirstRun) openSheet(Kind::Welcome, welcomeForm());

    return true;
}

void MobileApp::buildControls() {
    using namespace UI;

    const auto make = [this](const std::string& label, ButtonKind kind, std::optional<Icon> icon, std::function<void()> onClick) {
        return std::make_unique<Button>(m_Ctx, label, kind, icon, std::move(onClick));
        };

    m_TopCard = std::make_unique<Panel::PlayerCard>(m_Ctx);
    m_BottomCard = std::make_unique<Panel::PlayerCard>(m_Ctx);
    m_Graph = std::make_unique<Panel::EvalGraph>(m_Ctx);
    m_Graph->OnPick = [this](std::size_t ply) { pickFromGraph(ply); };

    m_OptionsButton = make("Options", ButtonKind::Tool, Icon::Options, [this]() { openOptions(); });
    m_FlipButton = make("Flip", ButtonKind::Tool, Icon::Flip, [this]() { m_BoardView.SetFlipped(!m_BoardView.Flipped()); });
    m_HintButton = make("Hint", ButtonKind::Tool, Icon::Hint, [this]() { startSearch(true); });
    m_UndoButton = make("Undo", ButtonKind::Tool, Icon::Undo, [this]() { requestUndo(); });
    m_InspectButton = make("Inspect", ButtonKind::Tool, Icon::Inspect, [this]() { toggleInspection(); });
    m_RematchButton = make("Rematch", ButtonKind::Tool, Icon::Resume, [this]() { rematch(); });
    m_AnalyseButton = make("Analyse", ButtonKind::Tool, Icon::Inspect, [this]() { analyseGame(); });
    m_Accept = make("Accept", ButtonKind::Primary, std::nullopt, [this]() { answerOffer(true); });
    m_Decline = make("Decline", ButtonKind::Standard, std::nullopt, [this]() { answerOffer(false); });

    m_Countdown = std::make_unique<Countdown>(m_Ctx, [this]() {
        return std::clamp(m_Offer.Left / m_Offer.Total, 0.f, 1.f);
    });

    const auto card = [&](const std::string& title, const std::string& note, Icon icon, std::function<void()> onClick) {
        auto button = make(title, ButtonKind::Card, icon, std::move(onClick));
        button->Note(note);
        return button;
        };

    m_EngineCard = card("Engine", "Play the computer", Icon::Cpu, [this]() { leaveOnlineFirst([this]() { openNewGame(NewGameTab::Engine); }); });
    m_LocalCard = card("Local", "Two on one phone", Icon::Users, [this]() { leaveOnlineFirst([this]() { openNewGame(NewGameTab::Local); }); });
    m_HostCard = card("Host", "Invite a friend", Icon::Host, [this]() { leaveOnlineFirst([this]() { openNewGame(NewGameTab::Host); }); });
    m_JoinCard = card("Join", "Enter a code", Icon::Join, [this]() { leaveOnlineFirst([this]() { openNewGame(NewGameTab::Join); }); });
    m_ImportCard = card("Import PGN", "Review a saved game", Icon::Import, [this]() { leaveOnlineFirst([this]() { openSheet(Kind::Import, importForm()); }); });

    m_Thumbnail = std::make_unique<BoardView>(m_Game, m_PieceTexture);
    m_Thumbnail->SetShowCoordinates(false);
    m_Thumbnail->SetSmooth(false);
}

void MobileApp::SetScreen(sf::Vector2u size) {
    m_Screen = size;
    layout();
}

void MobileApp::onGameShown() {
    m_Moves.clear();
    m_MoveLeft.clear();
    m_Fling = 0.f;
    layout();
}

void MobileApp::layout() {
    // the size arrives before anything exists to place
    if (!m_Thumbnail) return;

    const float width = static_cast<float>(m_Screen.x), height = static_cast<float>(m_Screen.y);
    const Android::Insets safe = Android::SafeInsets();

    // sized by the width, but a short screen tightens everything so it still fits
    const float tall = height - static_cast<float>(safe.Top + safe.Bottom);
    m_Ctx.Scale = std::max(0.1f, std::min(width / 400.f, tall / 690.f));

    const float top = static_cast<float>(safe.Top), bottom = height - static_cast<float>(safe.Bottom);

    // ---- game screen, the board sits in the middle and never moves
    const float above = unit(HeaderHeight + CardHeight);
    const float below = unit(CardHeight + OpeningHeight + StripHeight + ControlsHeight + BottomPad);
    const float space = std::max(0.f, bottom - top - above - below);
    const float side = std::floor(std::min(width - unit(EvalWidth), space) / 8.f) * 8.f;

    const float boardY = std::floor(std::clamp((height - side) / 2.f, top + above, std::max(top + above, bottom - below - side)));
    const float boardX = std::floor((width - unit(EvalWidth) - side) / 2.f + unit(EvalWidth));

    m_Header = Rect(0.f, top, width, unit(HeaderHeight));
    m_NewArea = Rect(unit(8.f), top + unit(4.f), unit(44.f), unit(44.f));
    m_MenuArea = Rect(width - unit(52.f), top + unit(4.f), unit(44.f), unit(44.f));
    m_TitleArea = Rect(width / 2.f - unit(80.f), top + unit(4.f), unit(160.f), unit(44.f));
    m_BoardArea = Rect(boardX, boardY, side, side);
    m_EvalArea = Rect(boardX - unit(EvalWidth), boardY, unit(EvalWidth), side);
    m_BoardView.SetGeometry({boardX, boardY}, side / Chess::Ranks);

    const float pad = unit(12.f), inner = width - 2.f * pad;

    m_TopCard->SetRect(Rect(pad, boardY - unit(CardHeight), inner, unit(CardHeight)));
    m_BottomCard->SetRect(Rect(pad, boardY + side, inner, unit(CardHeight)));

    const float gapTop = top + unit(HeaderHeight), gap = boardY - unit(CardHeight) - gapTop;
    m_GraphReplacesCard = gap < unit(44.f);
    const float graphHeight = m_GraphReplacesCard ? unit(CardHeight - 8.f) : std::min(gap - unit(8.f), unit(72.f));
    const float graphY = m_GraphReplacesCard ? boardY - unit(CardHeight - 4.f) : gapTop + (gap - graphHeight) / 2.f;
    m_GraphArea = Rect(pad, graphY, inner, graphHeight);
    m_Graph->SetRect(m_GraphArea);

    float y = boardY + side + unit(CardHeight);
    m_OpeningArea = Rect(pad, y, inner, unit(OpeningHeight));
    y += unit(OpeningHeight);
    m_StripArea = Rect(unit(ArrowWidth), y, width - unit(2.f * ArrowWidth), unit(StripHeight));
    m_PrevArea = Rect(0.f, y, unit(ArrowWidth), unit(StripHeight));
    m_NextArea = Rect(width - unit(ArrowWidth), y, unit(ArrowWidth), unit(StripHeight));
    m_BannerArea = Rect(unit(6.f), y - unit(OpeningHeight), width - unit(12.f), unit(OpeningHeight + StripHeight));

    m_Accept->SetRect(Rect(width - unit(188.f), y + unit(2.f), unit(86.f), unit(38.f)));
    m_Decline->SetRect(Rect(width - unit(96.f), y + unit(2.f), unit(84.f), unit(38.f)));

    const float cell = inner / 4.f;
    for (std::size_t i = 0; i < m_Bottom.size(); ++i) {
        m_Bottom[i]->SetRect(Rect(pad + static_cast<float>(i) * cell + unit(3.f), bottom - unit(ControlsHeight + BottomPad), cell - unit(6.f), unit(ControlsHeight)));
    }

    // ---- home screen: a large board first, then the ways to play
    float at = top + unit(HeaderHeight + 70.f);

    // a tall phone gives the spare room to the board and the cards, not to a gap at the bottom
    const float spare = std::max(0.f, bottom - top - unit(650.f));
    const float hero = unit(176.f) + std::min(spare * 0.4f, unit(28.f));

    m_ContinueArea = Rect(pad, at, inner, hero);
    at += hero + unit(36.f);

    const float half = (inner - unit(10.f)) / 2.f, tile = unit(94.f) + std::min(spare * 0.3f, unit(30.f));
    m_EngineCard->SetRect(Rect(pad, at, half, tile));
    m_LocalCard->SetRect(Rect(pad + half + unit(10.f), at, half, tile));
    at += tile + unit(10.f);
    m_HostCard->SetRect(Rect(pad, at, half, tile));
    m_JoinCard->SetRect(Rect(pad + half + unit(10.f), at, half, tile));
    at += tile + unit(10.f);
    m_ImportCard->SetRect(Rect(pad, at, inner, unit(64.f)));

    const float thumb = std::floor((hero - unit(28.f)) / 8.f);
    const float inset = (hero - thumb * 8.f) / 2.f;
    m_Thumbnail->SetGeometry({pad + inset, m_ContinueArea.position.y + inset}, thumb);

    layoutSheet();
}

void MobileApp::layoutSheet() {
    if (!m_Sheet) return;

    const float width = static_cast<float>(m_Screen.x), height = static_cast<float>(m_Screen.y);
    const Android::Insets safe = Android::SafeInsets();
    const float pad = unit(16.f);

    // the sheet rides above the keyboard
    const float bottom = height - static_cast<float>(std::max(safe.Bottom, Android::KeyboardHeight()));
    const float room = std::max(0.f, bottom - static_cast<float>(safe.Top) - unit(8.f));

    m_Sheet->Height = m_Sheet->Body->PreferredHeight(width - 2.f * pad);

    const float tall = std::min(room, m_Sheet->Height + 2.f * pad);
    m_Sheet->Frame = Rect(0.f, bottom - tall, width, tall);
    m_Sheet->Scroll = std::clamp(m_Sheet->Scroll, 0.f, std::max(0.f, m_Sheet->Height + 2.f * pad - tall));
    m_Sheet->Body->SetRect(Rect(pad, m_Sheet->Frame.position.y + pad - m_Sheet->Scroll, width - 2.f * pad, m_Sheet->Height));
}

#pragma region Sheets

void MobileApp::openSheet(Kind kind, std::unique_ptr<UI::Widget> body) {
    stopPlayback();

    m_NextSheet = std::make_unique<Sheet>(Sheet{kind, std::move(body)});
}

void MobileApp::dismissModal() {
    if (m_Sheet) m_Sheet->Closed = true;
}

void MobileApp::reapSheets() {
    const bool replaced = m_Sheet && (m_Sheet->Closed || m_NextSheet);

    if (replaced) {
        if (m_Sheet->What == Kind::Wait) {
            m_WaitCode = m_WaitStatus = nullptr;
            m_WaitHeader = nullptr;

            if (!m_NetBegun) m_Net.Close();
        }

        closeTextBox();

        m_BestMoveOption = m_InspectOption = m_DrawOption = m_ResignOption = nullptr;
        m_Sheet.reset();
        m_Fling = 0.f;

        if (m_ConfigDirty) {
            applyEngineConfig();
            afterPositionChanged();
        }

        saveSettings();
    }

    if (m_NextSheet) {
        m_Sheet = std::move(m_NextSheet);

        // options hand out pointers to their buttons once they are showing
        if (m_Sheet->What == Kind::Options) {
            auto& column = static_cast<UI::Column&>(*m_Sheet->Body);
            UI::Button** slots[] = {&m_BestMoveOption, &m_InspectOption, &m_DrawOption, &m_ResignOption};

            const auto add = [&](UI::Button** slot, const std::string& label, UI::ButtonKind kind, std::function<void()> onClick) {
                *slot = &column.Add<UI::Button>(label, kind, std::nullopt, std::move(onClick));
                };

            add(slots[0], "Best Move", UI::ButtonKind::Standard, [this]() { dismissModal(); playBestMove(); });
            if (!m_Home) add(slots[1], "Inspect", UI::ButtonKind::Standard, [this]() { dismissModal(); toggleInspection(); });
            if (!review()) add(slots[2], "Offer Draw", UI::ButtonKind::Standard, [this]() { dismissModal(); offerDraw(); });
            column.Add<UI::Button>("Share", UI::ButtonKind::Standard, std::nullopt, [this]() { openShare(); });
            if (!review()) add(slots[3], "Resign", UI::ButtonKind::Danger, [this]() { dismissModal(); resign(); });
        }

        layoutSheet();
    }
}

void MobileApp::askConfirm(std::string title, std::string text, std::string confirmLabel, std::function<void()> onConfirm) {
    openSheet(Kind::Confirm, confirmForm(std::move(title), std::move(text), std::move(confirmLabel), std::move(onConfirm)));
}

void MobileApp::showOnlineWait() {
    auto content = waitForm();

    content->Add<UI::Button>("Share Code", UI::ButtonKind::Standard, std::nullopt, [this]() {
        Platform::ShareText(Net::FormatCode(m_Net.Code()));
    }).ShowIf([this]() { return m_NetHost; });

    openSheet(Kind::Wait, std::move(content));
}

void MobileApp::hideOnlineWait() {
    if (m_NextSheet && m_NextSheet->What == Kind::Wait) {
        m_NextSheet.reset();
        m_WaitCode = m_WaitStatus = nullptr;
        m_WaitHeader = nullptr;
    } else if (m_Sheet && m_Sheet->What == Kind::Wait) {
        dismissModal();
    }
}

void MobileApp::openShare() {
    auto content = shareForm();

    content->Add<UI::Button>("Send PGN...", UI::ButtonKind::Primary, std::nullopt, [this]() { Platform::ShareText(buildPgn()); });

    openSheet(Kind::Share, std::move(content));
}

void MobileApp::openOptions() {
    auto content = std::make_unique<UI::Column>(m_Ctx, 10.f);

    content->Add<UI::Header>("Options", [this]() { dismissModal(); });

    openSheet(Kind::Options, std::move(content));
}

void MobileApp::openMenu(std::size_t tab) {
    using namespace UI;

    m_MenuTab = tab;

    auto content = std::make_unique<Column>(m_Ctx, 12.f);

    content->Add<Header>("Settings", [this]() { dismissModal(); });
    content->Add<ChoiceBar>(
        std::vector<Choice>{{"Engine", "", std::nullopt}, {"Display", "", std::nullopt}, {"Sound", "", std::nullopt}, {"Online", "", std::nullopt}},
        [this]() { return static_cast<int>(m_MenuTab); },
        [this](int index) {
            if (static_cast<std::size_t>(index) != m_MenuTab) openMenu(static_cast<std::size_t>(index));
        }
    );

    content->Adopt(tab == 0 ? engineSettings() : tab == 1 ? displaySettings() : tab == 2 ? soundSettings() : onlineSettings());

    content->Add<Button>("Restore defaults", ButtonKind::Standard, std::nullopt, [this, tab]() {
        const SettingsSection section = settingsSections()[tab];

        openSheet(Kind::Confirm, confirmForm(
            "Restore " + section.Name + " defaults?", section.Text, "Restore",
            [this, tab, reset = section.Reset]() {
                reset();
                openMenu(tab);
            },
            [this, tab]() { openMenu(tab); }
        ));
    });

    openSheet(Kind::Menu, std::move(content));
}

void MobileApp::openNewGame(NewGameTab tab) {
    using namespace UI;

    m_NewTab = tab;
    m_NewGameMinutes = m_Settings.Minutes;
    m_NewGameFen.clear();

    auto content = std::make_unique<Column>(m_Ctx, 12.f);

    content->Add<Header>("New Game", [this]() { dismissModal(); });
    content->Add<ChoiceBar>(
        std::vector<Choice>{{"Engine", "", std::nullopt}, {"Local", "", std::nullopt}, {"Host", "", std::nullopt}, {"Join", "", std::nullopt}},
        [this]() { return static_cast<int>(m_NewTab); },
        [this](int index) {
            if (index != static_cast<int>(m_NewTab)) openNewGame(static_cast<NewGameTab>(index));
        }
    );

    std::function<void()> submit;
    content->Adopt(newGameForm(tab, std::make_shared<std::vector<TextField*>>(), submit));

    const char* label = tab == NewGameTab::Host ? "Host Game" : tab == NewGameTab::Join ? "Join Game" : "Start Game";
    content->Add<Button>(label, ButtonKind::Primary, std::nullopt, std::move(submit));

    openSheet(Kind::NewGame, std::move(content));
}

#pragma region Frame

void MobileApp::closeTextBox() {
    if (!m_Field) return;

    m_Field->SetExternal(false);
    m_Field = nullptr;
    Android::CloseTextBox();
}

sf::IntRect MobileApp::fieldArea() const {
    sf::FloatRect area = m_Field->Rect();

    // a tall field can reach past the sheet, the box stays inside it
    if (m_Sheet) {
        const float bottom = m_Sheet->Frame.position.y + m_Sheet->Frame.size.y - unit(8.f);
        area.size.y = std::max(unit(32.f), std::min(area.size.y, bottom - area.position.y));
    }

    return sf::IntRect(sf::Vector2i(area.position), sf::Vector2i(area.size));
}

void MobileApp::syncTextBox() {
    if (!m_Field) return;

    // scrolls the sheet until the field shows above the keyboard
    if (m_Sheet) {
        const sf::FloatRect field = m_Field->Rect();
        const float top = m_Sheet->Frame.position.y, bottom = top + m_Sheet->Frame.size.y;
        const float past = field.position.y + field.size.y - bottom;

        if (past > 0.f && field.position.y - past >= top) {
            m_Sheet->Scroll += past + unit(8.f);
            layoutSheet();
        }
    }

    const sf::IntRect area = fieldArea();

    if (!m_FieldOpened) {
        const UI::Palette& pal = m_Ctx.Pal;
        // the same measures a text field draws itself with
        const Android::TextStyle style{
            static_cast<int>(m_Ctx.FontPx(14.f)),
            static_cast<int>(unit(12.f)), static_cast<int>(m_Field->IsMultiline() ? unit(10.f) : 0.f),
            static_cast<int>(unit(8.f)), std::max(1, static_cast<int>(unit(2.f))),
            pal.Inset, pal.Accent, pal.Text, pal.TextDim
        };

        Android::OpenTextBox(area, m_Field->Value(), m_Field->Placeholder(), m_Field->IsMultiline(), static_cast<int>(m_Field->Limit()), style);
        m_FieldOpened = true;
        m_FieldArea = area;
        return;
    }

    const std::optional<std::string> text = Android::TextBoxText();

    if (!text) {
        m_Field->SetExternal(false);
        m_Field = nullptr;
        return;
    }

    m_Field->Type(*text);
    // one box on screen, ours steps aside once the phone's is in place
    m_Field->SetExternal(Android::TextBoxShown());

    if (area != m_FieldArea) {
        Android::MoveTextBox(area);
        m_FieldArea = area;
    }
}

void MobileApp::syncStrip() {
    const auto& history = m_Game.History();
    const unsigned int size = m_Ctx.FontPx(15.f);

    if (m_StripBadges != review()) {
        m_StripBadges = review();
        m_Moves.clear();
        m_MoveLeft.clear();
    }

    // keeps what still matches, so only new moves get measured
    std::size_t same = 0;
    while (same < m_Moves.size() && same < history.size() && m_Moves[same].ends_with(history[same].San)) ++same;

    if (same != m_Moves.size() || same != history.size() || m_MoveLeft.empty()) {
        m_Moves.resize(same);
        m_MoveLeft.resize(same + 1);
        if (same == 0) m_MoveLeft[0] = 0.f;

        const std::size_t first = m_Game.FirstSide() == Chess::PieceColor::Black ? 1u : 0u;

        for (std::size_t i = same; i < history.size(); ++i) {
            const std::size_t ply = i + first;
            const std::string number = std::to_string(m_Game.FirstMoveNumber() + ply / 2);

            std::string text = ply % 2 == 0 ? number + ". " : i == 0 ? number + "... " : "";
            text += history[i].San;

            m_MoveLeft.push_back(m_MoveLeft.back() + m_Ctx.TextWidth(text, size, true) + unit(m_StripBadges ? 38.f : 16.f));
            m_Moves.push_back(std::move(text));
        }

        m_StripView = static_cast<std::size_t>(-1);
    }

    const float limit = std::max(0.f, m_MoveLeft.back() - m_StripArea.size.x);

    // follows the shown move whenever it changes
    if (const std::size_t view = m_Game.ViewPly(); view != m_StripView) {
        m_StripView = view;

        if (view == 0) m_StripScroll = 0.f;
        else if (view <= m_Moves.size()) {
            const float left = m_MoveLeft[view - 1], right = m_MoveLeft[view];
            m_StripScroll = std::clamp(m_StripScroll, right - m_StripArea.size.x, left);
        }
    }

    m_StripScroll = std::clamp(m_StripScroll, 0.f, limit);
}

void MobileApp::syncControls() {
    const Controls can = controls();

    std::vector<UI::Button*> wanted{m_OptionsButton.get(), m_FlipButton.get()};

    if (review()) {
        wanted.push_back(m_Game.Inspecting() ? m_UndoButton.get() : m_HintButton.get());
        wanted.push_back(m_InspectButton.get());
    } else if (canRematch()) {
        wanted.push_back(m_RematchButton.get());
        wanted.push_back(m_AnalyseButton.get());
    } else {
        wanted.push_back(m_HintButton.get());
        wanted.push_back(m_UndoButton.get());
    }

    const bool moved = wanted != m_Bottom;
    if (moved) m_Bottom = std::move(wanted);

    m_HintButton->SetEnabled(can.Hint);
    m_UndoButton->SetEnabled(can.Undo);
    m_InspectButton->SetLabel(can.Inspecting ? "Exit" : "Inspect");
    m_InspectButton->SetActive(can.Inspecting);
    m_InspectButton->SetEnabled(can.Inspect);
    m_RematchButton->SetEnabled(can.Rematch);
    m_AnalyseButton->SetEnabled(can.Analyse);

    if (m_BestMoveOption) {
        m_BestMoveOption->SetLabel(can.Thinking ? "Skip" : "Best Move");
        m_BestMoveOption->SetEnabled(can.BestMove);
    }
    if (m_InspectOption) {
        m_InspectOption->SetLabel(can.Inspecting ? "Exit Inspect" : "Inspect");
        m_InspectOption->SetEnabled(can.Inspect);
    }
    if (m_DrawOption) m_DrawOption->SetEnabled(can.Draw);
    if (m_ResignOption) m_ResignOption->SetEnabled(can.Resign);

    if (moved) layout();
}

void MobileApp::Update(float deltaTime) {
    reapSheets();
    updateGame(deltaTime);
    updateBoard(deltaTime);
    // the insets and the keyboard can change at any time
    layout();

    const sf::Vector2f pointer = m_Gesture == Gesture::Held ? m_Finger : Away;

    // a finger that rests becomes a press, which is what lets steppers repeat
    if (m_Gesture == Gesture::Pending && (m_HeldFor += deltaTime) >= HoldDelay) {
        m_Gesture = Gesture::Held;
        press(m_Start);
        reapSheets();
    }

    if (m_Sheet) m_Sheet->Body->Update(deltaTime, pointer);

    if (m_Home) {
        // the waiting game, or a fresh board when there is none
        m_Thumbnail->SetSource(m_Parked ? m_Game : m_Saved ? *m_Preview : m_HomeBoard);
        m_Thumbnail->SetTheme(*m_Theme);
        m_Thumbnail->SetFlipped(
            m_Parked ? (review() ? m_ParkedFlipped : m_Mode != GameMode::Local && m_PlayerColor == Chess::PieceColor::Black)
                     : m_Saved && m_Saved->Mode != GameMode::Local && m_Saved->PlayAsBlack
        );
        m_Thumbnail->Update(deltaTime);
    } else {
        syncControls();
        syncStrip();
        syncGraph(*m_Graph);

        const Chess::PieceColor bottom = m_BoardView.Flipped() ? Chess::PieceColor::Black : Chess::PieceColor::White;
        m_TopCard->Set(playerInfo(Chess::InvertColor(bottom)));
        m_BottomCard->Set(playerInfo(bottom));

        for (UI::Button* button : m_Bottom) button->Update(deltaTime, pointer);
    }

    if (m_Gesture == Gesture::None && m_Fling != 0.f) {
        if (m_ScrollingStrip) m_StripScroll -= m_Fling * deltaTime;
        else if (m_Sheet) m_Sheet->Scroll -= m_Fling * deltaTime;

        m_Fling *= std::exp(-4.f * deltaTime);
        if (std::abs(m_Fling) < unit(30.f)) m_Fling = 0.f;
    }

    syncTextBox();
    reapSheets();

    // only while this phone hosts, the radio saves power otherwise
    const bool visible = m_NetHost && (online() || (m_Sheet && m_Sheet->What == Kind::Wait));

    if (visible != m_LanVisible) {
        m_LanVisible = visible;
        Android::SetLanVisible(visible);
    }
}

#pragma region Touch

std::vector<UI::Button*> MobileApp::buttons() const {
    if (m_Home) {
        return {m_EngineCard.get(), m_LocalCard.get(), m_HostCard.get(), m_JoinCard.get(), m_ImportCard.get()};
    }

    if (bannerVisible() && answerable()) {
        std::vector<UI::Button*> all{m_Accept.get(), m_Decline.get()};
        all.insert(all.end(), m_Bottom.begin(), m_Bottom.end());
        return all;
    }

    return m_Bottom;
}

void MobileApp::press(sf::Vector2f position) {
    if (m_Sheet) {
        if (m_Sheet->Frame.contains(position)) (void)m_Sheet->Body->OnPressed(position);
        return;
    }

    for (UI::Button* button : buttons()) {
        if (button->Rect().contains(position)) {
            (void)button->OnPressed(position);
            return;
        }
    }
}

void MobileApp::release(sf::Vector2f position) {
    if (m_Sheet) {
        m_Sheet->Body->OnReleased(position);
        return;
    }

    for (UI::Button* button : buttons()) {
        if (button->Rect().contains(position)) {
            button->OnReleased(position);
            return;
        }
    }

    // ---- what the screen draws itself
    std::vector<Tap> taps;

    if (m_Home) {
        taps.push_back({m_MenuArea, [this]() { openMenu(); }});
        taps.push_back({m_ContinueArea, [this]() {
            if (m_Parked || m_Saved) continueSaved();
            else openNewGame(NewGameTab::Engine);
        }});
    } else {
        taps.push_back({m_NewArea, [this]() { leaveOnlineFirst([this]() { openNewGame(NewGameTab::Engine); }); }});
        taps.push_back({m_TitleArea, [this]() { goHome(); }});
        taps.push_back({m_MenuArea, [this]() { openMenu(); }});

        if (!bannerVisible() && m_Settings.ShowMoveList) {
            const std::size_t view = m_Game.ViewPly();

            taps.push_back({m_PrevArea, [this, view]() { if (view > 0) browseTo(view - 1); }});
            taps.push_back({m_NextArea, [this, view]() { if (view < m_Game.History().size()) browseTo(view + 1); }});

            for (std::size_t i = 0; i < m_Moves.size(); ++i) {
                const float left = m_StripArea.position.x + m_MoveLeft[i] - m_StripScroll;

                if (m_StripArea.contains(position) && position.x >= left && position.x < left + m_MoveLeft[i + 1] - m_MoveLeft[i]) {
                    taps.push_back({m_StripArea, [this, i]() { browseTo(i + 1); }});
                }
            }
        }
    }

    for (const Tap& tap : taps) {
        if (tap.Area.contains(position)) {
            tap.Action();
            return;
        }
    }

    if (!m_Home && review() && m_GraphArea.contains(position)) (void)m_Graph->OnPressed(position);
}

void MobileApp::TouchDown(sf::Vector2i position) {
    const sf::Vector2f point(position);

    m_Start = m_Finger = point;
    m_HeldFor = 0.f;
    m_Moved = 0.f;

    // the first touch on a gliding list only stops it
    if (m_Fling != 0.f) {
        m_Fling = 0.f;
        m_Gesture = Gesture::Stop;
        return;
    }

    m_ScrollingStrip = !m_Sheet && !m_Home && m_StripArea.contains(point);

    if (!m_Sheet && !m_Home && m_BoardArea.contains(point)) {
        // touching the board holds it still
        stopPlayback();
        m_Gesture = Gesture::Board;
        m_BoardView.SetTouch(true, 1.f);
        m_BoardView.HandlePressed(sf::Mouse::Button::Left, position);
        return;
    }

    m_Gesture = Gesture::Pending;
}

void MobileApp::TouchMove(sf::Vector2i position) {
    const sf::Vector2f point(position);
    const sf::Vector2f step = point - m_Finger;

    m_Finger = point;

    if (m_Gesture == Gesture::Board) {
        m_BoardView.HandleMoved(position);
        return;
    }

    const sf::Vector2f total = point - m_Start;

    if (m_Gesture == Gesture::Pending && std::hypot(total.x, total.y) > unit(Slop)) m_Gesture = Gesture::Scroll;
    if (m_Gesture != Gesture::Scroll) return;

    closeTextBox();

    if (m_ScrollingStrip) {
        m_StripScroll -= step.x;
        m_Moved = step.x;
    } else if (m_Sheet) {
        // a list inside the sheet scrolls first
        if (!m_Sheet->Body->OnScroll(m_Start, step.y / unit(56.f))) {
            m_Sheet->Scroll -= step.y;
            m_Moved = step.y;
            layoutSheet();
        }
    }
}

void MobileApp::TouchUp(sf::Vector2i position) {
    const sf::Vector2f point(position);

    switch (std::exchange(m_Gesture, Gesture::None)) {
    case Gesture::Board:
        m_BoardView.HandleReleased(sf::Mouse::Button::Left, position);
        m_BoardView.SetTouch(false, 0.f);
        break;
    case Gesture::Pending:
        // above an open sheet closes it, but not the one holding an online game open
        if (m_Sheet && !m_Sheet->Frame.contains(point)) {
            if (m_Sheet->What != Kind::Wait) dismissModal();
            break;
        }

        // a tap anywhere else puts the keyboard away
        if (m_Field && !m_Field->Rect().contains(point)) closeTextBox();

        press(point);
        release(point);
        break;
    case Gesture::Held:
        release(point);
        break;
    case Gesture::Scroll:
        // carries on at the speed of the last movement, taken as one frame's
        if (std::abs(m_Moved) > unit(3.f)) m_Fling = m_Moved * 60.f;
        break;
    default:
        break;
    }

    reapSheets();
}

bool MobileApp::Back() {
    if (m_Field) {
        closeTextBox();
        return true;
    }

    if (m_Sheet) {
        dismissModal();
        reapSheets();
        return true;
    }

    if (m_Home) return false;

    // a piece left selected shouldn't cost a press, only the promotion menu does
    if (m_BoardView.PromotionOpen()) (void)m_BoardView.CancelPending();
    else goHome();

    return true;
}

void MobileApp::Pause() {
    m_Gesture = Gesture::None;
    m_Fling = 0.f;
    m_BoardView.CancelInput();
    m_BoardView.SetTouch(false, 0.f);
    closeTextBox();
    suspendGame();
}

void MobileApp::Resume() {
    resumeGame();
}

void MobileApp::Background(float deltaTime) {
    updateSuspended(deltaTime);
}

#pragma region Drawing

void MobileApp::Render(sf::RenderTarget& target) const {
    const UI::Painter painter(target, m_Ctx);
    const UI::Palette& pal = m_Ctx.Pal;

    target.clear(pal.Window);

    if (m_Home) renderHome(painter);
    else renderGame(painter);

    if (bannerVisible()) {
        const sf::FloatRect box = m_Home ? Rect(m_BannerArea.position.x, m_Header.position.y + unit(4.f), m_BannerArea.size.x, unit(64.f)) : m_BannerArea;
        const bool ask = !m_Home && answerable();

        painter.Round(box, pal.WarningBackground, unit(8.f));
        painter.Ring(box, pal.Warning, unit(8.f), unit(1.f));

        const sf::FloatRect text = ask ? Rect(box.position.x + unit(8.f), box.position.y + unit(2.f), box.size.x - unit(16.f), unit(18.f)) : box;
        painter.Text(m_Ctx.Fit(bannerText(), m_Ctx.FontPx(13.f), text.size.x - unit(8.f), true), text, m_Ctx.FontPx(13.f), pal.WarningText, UI::Align::Center, true);

        if (ask) {
            m_Accept->Render(painter);
            m_Decline->Render(painter);
        }

        // along the foot of the banner, wherever that is showing
        if (m_Offer.Kind != OfferKind::None && m_Offer.Total > 0.f) {
            m_Countdown->SetRect(Rect(box.position.x + unit(8.f), box.position.y + box.size.y - unit(4.f), box.size.x - unit(16.f), unit(3.f)));
            m_Countdown->Render(painter);
        }
    }

    if (m_Sheet) {
        const sf::FloatRect& frame = m_Sheet->Frame;

        painter.Fill(Rect(0.f, 0.f, static_cast<float>(m_Screen.x), static_cast<float>(m_Screen.y)), pal.Scrim);
        // the corners below the screen's edge stay hidden
        painter.Round(Rect(frame.position.x, frame.position.y, frame.size.x, static_cast<float>(m_Screen.y) - frame.position.y + unit(16.f)), pal.Window, unit(16.f));

        const UI::Painter::Clip clip(painter, frame);
        m_Sheet->Body->Render(painter);
    }
}

void MobileApp::renderHome(const UI::Painter& painter) const {
    const UI::Palette& pal = m_Ctx.Pal;
    const float width = static_cast<float>(m_Screen.x), top = m_Header.position.y;
    const float pad = unit(12.f);
    const bool waiting = m_Parked || m_Saved;
    const bool touching = m_Gesture == Gesture::Pending || m_Gesture == Gesture::Held;

    const auto pressed = [&](const sf::FloatRect& area) {
        return !m_Sheet && touching && area.contains(m_Finger);
    };
    sf::Color soft = pal.Accent;
    soft.a = 40;

    // a board fading out behind the top of the screen
    const float cell = width / 8.f;
    for (int row = 0; row < 4; ++row) {
        for (int file = row % 2; file < 8; file += 2) {
            sf::Color square = pal.Accent;
            square.a = static_cast<std::uint8_t>(20 - row * 5);
            painter.Fill(Rect(static_cast<float>(file) * cell, static_cast<float>(row) * cell, cell, cell), square);
        }
    }

    // ---- header, laid out like the game screen's
    float x = pad + unit(4.f);
    if (m_HasLogo) {
        sf::Sprite logo(m_Logo);
        const float scale = unit(28.f) / static_cast<float>(m_Logo.getSize().x);
        logo.setScale({scale, scale});
        logo.setPosition({x, top + unit(12.f)});
        painter.Target.draw(logo);
        x += unit(36.f);
    }
    painter.Display("Chess++", Rect(x, top + unit(4.f), width, unit(44.f)), m_Ctx.FontPx(20.f), pal.Text);

    painter.Round(m_MenuArea, pal.Raised, unit(12.f));
    painter.Icon(UI::Icon::Menu, Rect(m_MenuArea.position.x + unit(11.f), m_MenuArea.position.y + unit(11.f), unit(22.f), unit(22.f)), pal.Text);

    const float y = top + unit(HeaderHeight + 8.f);
    painter.Text(m_Ctx.Fit(greeting(width - 2.f * pad), m_Ctx.FontPx(24.f), width - 2.f * pad, true), Rect(pad + unit(4.f), y, width, unit(32.f)), m_Ctx.FontPx(24.f), pal.Text, UI::Align::Left, true);
    painter.Text(waiting ? "Your game is waiting." : "Ready for a game?", Rect(pad + unit(4.f), y + unit(32.f), width, unit(20.f)), m_Ctx.FontPx(14.f), pal.TextDim);

    // ---- the large card: the board and what to do with it
    painter.Round(m_ContinueArea, pressed(m_ContinueArea) ? pal.RaisedHover : pal.Panel, unit(18.f));
    painter.Ring(m_ContinueArea, pal.Border, unit(18.f), unit(1.f));
    m_Thumbnail->Render(painter, {-1, -1});

    // the words sit beside the board, centred on it
    const float hero = m_ContinueArea.size.y;
    const float left = m_ContinueArea.position.x + hero, room = m_ContinueArea.size.x - hero - unit(12.f);
    const float at = m_ContinueArea.position.y + (hero - unit(176.f)) / 2.f;

    painter.Text(waiting ? "Continue" : "New game", Rect(left, at + unit(30.f), room, unit(26.f)), m_Ctx.FontPx(20.f), pal.Text, UI::Align::Left, true);

    // "Engine game, move 12" reads better over two lines than cut short
    const std::string note = waiting ? continueNote() : "Against the engine";
    const std::size_t comma = note.find(", ");
    const auto line = [&](const std::string& text, float down) {
        painter.Text(m_Ctx.Fit(text, m_Ctx.FontPx(13.f), room), Rect(left, at + unit(down), room, unit(18.f)), m_Ctx.FontPx(13.f), pal.TextDim);
    };
    line(note.substr(0, comma), 60.f);
    if (comma != std::string::npos) line(note.substr(comma + 2), 79.f);

    const sf::FloatRect action = Rect(left, at + unit(116.f), std::min(room, unit(132.f)), unit(40.f));
    painter.Round(action, pal.Accent, unit(20.f));
    painter.Text(waiting ? "Resume" : "Play", action, m_Ctx.FontPx(15.f), pal.OnAccent, UI::Align::Center, true);

    painter.Text("PLAY", Rect(pad + unit(4.f), m_ContinueArea.position.y + hero + unit(14.f), width, unit(16.f)), m_Ctx.FontPx(11.f), pal.TextDim, UI::Align::Left, true);

    // ---- the ways to play
    const auto badge = [&](UI::Icon icon, float badgeX, float badgeY) {
        painter.Round(Rect(badgeX, badgeY, unit(38.f), unit(38.f)), soft, unit(12.f));
        painter.Icon(icon, Rect(badgeX + unit(7.f), badgeY + unit(7.f), unit(24.f), unit(24.f)), pal.Accent);
    };
    const auto tile = [&](const UI::Button& button, UI::Icon icon, const char* title, const char* text, bool wide) {
        const sf::FloatRect& area = button.Rect();
        const float ax = area.position.x, ay = area.position.y;

        painter.Round(area, pressed(area) ? pal.RaisedHover : pal.Panel, unit(16.f));
        painter.Ring(area, pal.Border, unit(16.f), unit(1.f));
        badge(icon, ax + unit(12.f), ay + unit(wide ? 13.f : 12.f));

        // icon at the top, words at the foot
        const float textX = ax + unit(wide ? 62.f : 14.f), textY = wide ? ay + unit(13.f) : ay + area.size.y - unit(44.f);
        const float fit = area.size.x - (textX - ax) - unit(10.f);

        painter.Text(title, Rect(textX, textY, fit, unit(20.f)), m_Ctx.FontPx(15.f), pal.Text, UI::Align::Left, true);
        painter.Text(m_Ctx.Fit(text, m_Ctx.FontPx(12.f), fit), Rect(textX, textY + unit(20.f), fit, unit(18.f)), m_Ctx.FontPx(12.f), pal.TextDim);
    };

    tile(*m_EngineCard, UI::Icon::Cpu, "Engine", "Play the computer", false);
    tile(*m_LocalCard, UI::Icon::Users, "Local", "Two on one phone", false);
    tile(*m_HostCard, UI::Icon::Host, "Host", "Invite a friend", false);
    tile(*m_JoinCard, UI::Icon::Join, "Join", "Enter a code", false);
    tile(*m_ImportCard, UI::Icon::Import, "Import PGN", "Review a saved game", true);
}

void MobileApp::renderGame(const UI::Painter& painter) const {
    const UI::Palette& pal = m_Ctx.Pal;

    const auto iconButton = [&](const sf::FloatRect& area, UI::Icon icon) {
        painter.Round(area, pal.Raised, unit(10.f));
        painter.Icon(icon, Rect(area.position.x + unit(11.f), area.position.y + unit(11.f), unit(22.f), unit(22.f)), pal.Text);
        };

    iconButton(m_NewArea, UI::Icon::NewGame);
    iconButton(m_MenuArea, UI::Icon::Menu);

    // the name in the middle is the way home
    const unsigned int size = m_Ctx.FontPx(20.f);
    const float logo = m_HasLogo ? unit(28.f) : 0.f;
    const float total = logo + unit(8.f) + m_Ctx.DisplayWidth("Chess++", size);
    const float x = static_cast<float>(m_Screen.x) / 2.f - total / 2.f;

    if (m_HasLogo) {
        sf::Sprite sprite(m_Logo);
        const float scale = logo / static_cast<float>(m_Logo.getSize().x);
        sprite.setScale({scale, scale});
        sprite.setPosition({x, m_TitleArea.position.y + unit(8.f)});
        painter.Target.draw(sprite);
    }

    painter.Display("Chess++", Rect(x + logo + unit(8.f), m_TitleArea.position.y, total, m_TitleArea.size.y), size, pal.Text);

    if (evalBarVisible()) {
        m_EvalBar.Render(painter, m_EvalArea.position, m_EvalArea.size, m_BoardView.Flipped(), m_Theme->GetEvaluationBar());
    }

    if (!(review() && m_GraphReplacesCard)) m_TopCard->Render(painter);
    m_BottomCard->Render(painter);
    if (review()) m_Graph->Render(painter);

    if (m_Settings.ShowOpening) {
        const std::string name(m_Game.ViewOpening());
        painter.Text(m_Ctx.Fit(name, m_Ctx.FontPx(12.5f), m_OpeningArea.size.x), m_OpeningArea, m_Ctx.FontPx(12.5f), pal.TextDim, UI::Align::Center);
    }

    if (m_Settings.ShowMoveList) renderStrip(painter);

    for (const UI::Button* button : m_Bottom) button->Render(painter);

    // last, so a dragged piece and the promotion menu pass over everything
    const sf::Vector2i finger = m_Gesture == Gesture::Board ? sf::Vector2i(m_Finger) : sf::Vector2i(-1, -1);
    m_BoardView.Render(painter, finger);
}

void MobileApp::renderStrip(const UI::Painter& painter) const {
    const UI::Palette& pal = m_Ctx.Pal;
    const unsigned int size = m_Ctx.FontPx(15.f);

    const auto arrow = [&](const sf::FloatRect& area, UI::Icon icon) {
        painter.Icon(icon, Rect(area.position.x + unit(12.f), area.position.y + unit(12.f), unit(20.f), unit(20.f)), pal.Text);
        };

    painter.Fill(Rect(0.f, m_StripArea.position.y, static_cast<float>(m_Screen.x), m_StripArea.size.y), pal.Panel);
    arrow(m_PrevArea, UI::Icon::Prev);
    arrow(m_NextArea, UI::Icon::Next);

    if (m_Moves.empty()) return;

    const UI::Painter::Clip clip(painter, m_StripArea);

    // only the moves in view are drawn, however long the game is
    const auto start = std::upper_bound(m_MoveLeft.begin(), m_MoveLeft.end(), m_StripScroll);
    std::size_t i = static_cast<std::size_t>(std::max<std::ptrdiff_t>(0, start - m_MoveLeft.begin() - 1));

    for (; i < m_Moves.size() && m_MoveLeft[i] - m_StripScroll < m_StripArea.size.x; ++i) {
        const sf::FloatRect cell = Rect(
            m_StripArea.position.x + m_MoveLeft[i] - m_StripScroll, m_StripArea.position.y + unit(6.f),
            m_MoveLeft[i + 1] - m_MoveLeft[i], m_StripArea.size.y - unit(12.f)
        );
        const bool shown = i + 1 == m_Game.ViewPly();

        if (shown) painter.Round(cell, pal.RaisedActive, unit(6.f));

        sf::FloatRect label = cell;
        if (m_StripBadges) label.size.x -= unit(22.f);

        painter.Text(m_Moves[i], label, size, shown ? pal.Text : pal.TextDim, UI::Align::Center, true);

        if (i < m_ReviewClasses.size()) {
            const float dot = unit(20.f);
            painter.Tile(m_BadgeTexture, static_cast<int>(m_ReviewClasses[i]),
                sf::FloatRect({label.position.x + label.size.x - unit(2.f), cell.position.y + (cell.size.y - dot) * 0.5f}, {dot, dot}));
        }
    }
}
