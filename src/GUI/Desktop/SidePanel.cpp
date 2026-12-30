#include <algorithm>

#include "GUI/Desktop/Application.hpp"
#include "GUI/Shared/Tables.hpp"

using namespace Tables::Panel;

void Application::buildPanel() {
    using namespace UI;

    m_Panel = std::make_unique<Column>(m_Ctx, 12.f, 16.f, 16.f);

    const auto playing = [this]() { return !m_Home; };
    const auto atHome = [this]() { return m_Home; };

    // start screen
    m_Panel->AddFlex<Spacer>().ShowIf(atHome);
    // greeting, the text follows the time of day and the player's name, see syncGreeting
    Column& welcome = m_Panel->Add<Column>(4.f);
    welcome.ShowIf(atHome);
    m_GreetingText = &welcome.Add<Label>("", 20.f, Tone::Normal, true);
    m_HomeHint = &welcome.Add<Label>("", 13.f, Tone::Dim);

    const auto card = [&](const std::string& title, const std::string& note, Icon icon, std::function<void()> onClick) {
        Button& button = m_Panel->Add<Button>(title, ButtonKind::Card, icon, std::move(onClick));
        button.Note(note).ShowIf(atHome);
        };

    m_ContinueButton = &m_Panel->Add<Button>("Continue", ButtonKind::Card, Icon::Resume, [this]() { continueSaved(); });
    m_ContinueButton->ShowIf([this]() { return m_Home && (m_Parked || m_Saved.has_value()); });
    m_ContinueButton->SetActive(true);

    card("Engine", "Play the computer", Icon::Cpu, [this]() { leaveOnlineFirst([this]() { openNewGame(NewGameTab::Engine); }); });
    card("Local", "Two players, one screen", Icon::Users, [this]() { leaveOnlineFirst([this]() { openNewGame(NewGameTab::Local); }); });
    card("Host", "Invite a friend with a code", Icon::Host, [this]() { leaveOnlineFirst([this]() { openNewGame(NewGameTab::Host); }); });
    card("Join", "Enter a friend's code", Icon::Join, [this]() { leaveOnlineFirst([this]() { openNewGame(NewGameTab::Join); }); });
    card("Import PGN", "Review a saved game", Icon::Import, [this]() { leaveOnlineFirst([this]() { openImport(); }); });

    m_Panel->AddFlex<Spacer>().ShowIf(atHome);

    Grid& homeTools = m_Panel->Add<Grid>(2, 8.f);
    homeTools.ShowIf(atHome);
    homeTools.Add<Button>("Flip", ButtonKind::Tool, Icon::Flip, [this]() { m_BoardView.SetFlipped(!m_BoardView.Flipped()); });
    homeTools.Add<Button>("Menu", ButtonKind::Tool, Icon::Menu, [this]() { openMenu(); });

    m_TopCard = &m_Panel->Add<Panel::PlayerCard>();
    m_TopCard->ShowIf(playing);

    m_MoveList = &m_Panel->AddFlex<Panel::MoveList>(m_Game, m_Settings.ShowOpening, [this](std::size_t ply) { browseTo(ply); });
    m_MoveList->SetMarks(&m_ReviewClasses, &m_BadgeTexture);
    m_MoveList->ShowIf([this]() { return !m_Home && m_Settings.ShowMoveList; });

    m_Panel->AddFlex<Spacer>().ShowIf([this]() { return !m_Home && !m_Settings.ShowMoveList; });

    m_Graph = &m_Panel->Add<Panel::EvalGraph>();
    m_Graph->OnPick = [this](std::size_t ply) { pickFromGraph(ply); };
    m_Graph->ShowIf([this]() { return !m_Home && review(); });

    // an open offer, or a short message like a declined draw
    Column& banner = m_Panel->Add<Column>(10.f, 12.f, 12.f);
    banner.Background(m_Ctx.Pal.WarningBackground, m_Ctx.Pal.Warning, 8.f);
    banner.ShowIf([this]() { return bannerVisible(); });

    m_BannerText = &banner.Add<Label>("", 14.f, Tone::Warning, true);

    Row& answers = banner.Add<Row>(8.f);
    answers.ShowIf([this]() { return answerable(); });

    answers.Add<Button>("Accept", ButtonKind::Primary, std::nullopt, [this]() { answerOffer(true); });
    answers.Add<Button>("Decline", ButtonKind::Standard, std::nullopt, [this]() { answerOffer(false); });

    // time left on an offer
    banner.Add<Countdown>([this]() {
        return std::clamp(m_Offer.Left / m_Offer.Total, 0.f, 1.f);
    }).ShowIf([this]() { return m_Offer.Kind != OfferKind::None && m_Offer.Total > 0.f; });

    Grid& tools = m_Panel->Add<Grid>(3, 8.f);
    tools.ShowIf(playing);
    tools.Add<Button>("Flip", ButtonKind::Tool, Icon::Flip, [this]() { m_BoardView.SetFlipped(!m_BoardView.Flipped()); });
    m_HintButton = &tools.Add<Button>("Hint", ButtonKind::Tool, Icon::Hint, [this]() { startSearch(true); });
    m_BestMoveButton = &tools.Add<Button>("Best Move", ButtonKind::Tool, Icon::Bolt, [this]() { playBestMove(); });
    m_InspectButton = &tools.Add<Button>("Inspect", ButtonKind::Tool, Icon::Inspect, [this]() { toggleInspection(); });
    tools.Add<Button>("New", ButtonKind::Tool, Icon::NewGame, [this]() { openNewGame(); });
    tools.Add<Button>("Menu", ButtonKind::Tool, Icon::Menu, [this]() { openMenu(); });

    Grid& actions = m_Panel->Add<Grid>(2, 8.f);
    // stays put, greyed out, unless Rematch takes its place
    actions.ShowIf([this]() { return !m_Home && !review() && !canRematch(); });
    m_DrawButton = &actions.Add<Button>("Offer Draw", ButtonKind::Standard, std::nullopt, [this]() { offerDraw(); });
    m_ResignButton = &actions.Add<Button>("Resign", ButtonKind::Danger, std::nullopt, [this]() { resign(); });

    Grid& finished = m_Panel->Add<Grid>(2, 8.f);
    finished.ShowIf([this]() { return !m_Home && !review() && canRematch(); });
    m_RematchButton = &finished.Add<Button>("Rematch", ButtonKind::Primary, std::nullopt, [this]() {
        rematch();
    });
    m_AnalyseButton = &finished.Add<Button>("Analyse", ButtonKind::Standard, std::nullopt, [this]() { analyseGame(); });

    m_BottomCard = &m_Panel->Add<Panel::PlayerCard>();
    m_BottomCard->ShowIf(playing);

    Row& strip = m_Panel->Add<Row>(4.f);
    strip.ShowIf(playing);
    strip.Add<Button>("Share", ButtonKind::Small, Icon::Share, [this]() { openShare(); });
    strip.Add<Button>("Import", ButtonKind::Small, Icon::Import, [this]() { openImport(); });
    strip.AddFlex<Spacer>();
    m_UndoButton = &strip.Add<Button>("Undo", ButtonKind::Small, Icon::Undo, [this]() { requestUndo(); });
    m_UndoButton->ShowIf([this]() { return !review() || m_Game.Inspecting(); });
    m_FirstButton = &strip.Add<Button>("First", ButtonKind::Small, Icon::First, [this]() { browseTo(0); });
    m_PrevButton = &strip.Add<Button>("Back", ButtonKind::Small, Icon::Prev, [this]() { if (m_Game.ViewPly()) browseTo(m_Game.ViewPly() - 1); });
    m_PlayButton = &strip.Add<Button>("Play", ButtonKind::Small, Icon::Play, [this]() { togglePlayback(); });
    m_NextButton = &strip.Add<Button>("Forward", ButtonKind::Small, Icon::Next, [this]() { browseTo(m_Game.ViewPly() + 1); });
    m_LastButton = &strip.Add<Button>("Live", ButtonKind::Small, Icon::Last, [this]() { browseTo(m_Game.History().size()); });
}

void Application::syncPanel() {
    if (m_Home) {
        const float width = std::max(0.f, m_PanelRect.size.x - m_Ctx.Px(32.f));

        m_GreetingText->SetText(greeting(width));
        // the home board is held while a game is waiting
        m_HomeHint->SetText(m_Parked ? "Your game is waiting. Continue it, or start another." : "Ready for a game? Pick a mode, or just move a piece.");

        if (m_Parked || m_Saved) m_ContinueButton->Note(continueNote());
    }

    const Controls can = controls();

    m_HintButton->SetEnabled(can.Hint);

    m_BestMoveButton->SetEnabled(can.BestMove);
    m_BestMoveButton->SetLabel(can.Thinking ? "Skip" : "Best Move");
    m_BestMoveButton->SetIcon(can.Thinking ? UI::Icon::Skip : UI::Icon::Bolt);

    m_InspectButton->SetActive(can.Inspecting);
    m_InspectButton->SetLabel(can.Inspecting ? "Exit" : "Inspect");
    m_InspectButton->SetEnabled(can.Inspect);

    m_DrawButton->SetEnabled(can.Draw);
    m_ResignButton->SetEnabled(can.Resign);

    m_UndoButton->SetEnabled(can.Undo);
    m_LastButton->SetLabel(review() ? "End" : "Live");
    m_FirstButton->SetEnabled(can.Back);
    m_PrevButton->SetEnabled(can.Back);
    m_PlayButton->SetEnabled(can.Play);
    m_PlayButton->SetActive(can.Playing);
    m_PlayButton->SetIcon(can.Playing ? UI::Icon::Pause : UI::Icon::Play);
    m_NextButton->SetEnabled(can.Forward);
    m_LastButton->SetEnabled(can.Forward);

    m_RematchButton->SetEnabled(can.Rematch);
    m_AnalyseButton->SetEnabled(can.Analyse);

    m_BannerText->SetText(bannerText());

    const Chess::PieceColor bottom = m_BoardView.Flipped() ? Chess::PieceColor::Black : Chess::PieceColor::White;

    m_TopCard->Set(playerInfo(Chess::InvertColor(bottom)));
    m_BottomCard->Set(playerInfo(bottom));
}
