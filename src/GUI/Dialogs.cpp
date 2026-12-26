#include <random>
#include <cstdio>

#include "GUI/Application.hpp"
#include "GUI/Tables.hpp"

namespace Limits = Tables::Limits;
using Tables::Widgets::DialogHeight;

// the step grows 5x with every decade past 20 * base
static UI::StepFunction ScaledStep(int base) {
    return [base](int value, bool up) {
        const int probe = up ? value : value - 1;

        int step = base;
        for (int tier = probe / (20 * base); tier >= 1; tier /= 10) step *= 5;

        return up ? value + step : value - step;
        };
}

static std::string FormatTime(int ms) {
    if (ms < 1000) return std::to_string(ms) + " ms";

    char buffer[32];
    (void)std::snprintf(buffer, sizeof(buffer), "%.2f", static_cast<double>(ms) / 1000.0);

    std::string seconds = buffer;
    while (seconds.back() == '0') seconds.pop_back();
    if (seconds.back() == '.') seconds.pop_back();

    return seconds + " s";
}

static int HashStep(int value, bool up) {
    return up ? value * 2 : value / 2;
}

static std::string FormatHash(int mb) {
    return mb >= 1024 && mb % 1024 == 0 ? std::to_string(mb / 1024) + " GB" : std::to_string(mb) + " MB";
}

static int PlusMinusOne(int value, bool up) {
    return up ? value + 1 : value - 1;
}

static int PlusMinusTen(int value, bool up) {
    return up ? value + 10 : value - 10;
}

static std::string Plain(int value) {
    return std::to_string(value);
}

void Application::openMenu(std::size_t tab) {
    using namespace UI;

    auto tabs = std::make_unique<TabView>(m_Ctx, [this]() { closeDialog(); });

    const auto addRow = [this](Column& page, const std::string& title, const std::string& description, std::unique_ptr<Widget> control) -> FormRow& {
        return page.Add<FormRow>(title, description, std::move(control));
        };

    const auto addToggle = [&](Column& page, const std::string& title, const std::string& description, bool& value, std::function<void()> onChange = {}) -> FormRow& {
        return addRow(page, title, description, std::make_unique<Toggle>(m_Ctx, value, std::move(onChange)));
        };

    const auto makeChoices = [this](std::vector<Choice> choices, std::function<int()> get, std::function<void(int)> set) {
        return std::make_unique<ChoiceBar>(m_Ctx, std::move(choices), std::move(get), std::move(set), 200.f);
        };

    // engine
    {
        auto page = std::make_unique<Column>(m_Ctx);

        std::vector<Choice> profiles;
        for (const char* name : ProfileNames) profiles.push_back({name, "", std::nullopt});

        Column& picker = page->Add<Column>(8.f);

        picker.Add<Label>("PROFILE", 11.5f, Tone::Dim, true);
        picker.Add<ChoiceBar>(
            std::move(profiles),
            [this]() { return static_cast<int>(m_Settings.ActiveProfile); },
            [this](int index) {
                m_Settings.ActiveProfile = static_cast<std::size_t>(index);
                m_Engine.StopPonder();
                scheduleEngineConfig();
            }
        );

        page->Add<Spacer>(8.f);

        // builds a row per profile, only the active one shows
        const auto forProfiles = [this](const auto& build) {
            for (std::size_t i = 0; i < ProfileCount; ++i) {
                build(m_Settings.Profiles[i], [this, i]() { return m_Settings.ActiveProfile == i; });
            }
            };

        forProfiles([&](EngineProfile& profile, const auto& shown) {
            addRow(*page, "Search limit", "Think for a set time or to a set depth", makeChoices(
                {{"Time", "", std::nullopt}, {"Depth", "", std::nullopt}},
                [&profile]() { return profile.LimitByDepth ? 1 : 0; },
                [&profile](int index) { profile.LimitByDepth = index == 1; }
            )).ShowIf(shown);

            addRow(*page, "Think time", "About how long the engine thinks per move", MakeIntStepper(
                m_Ctx, profile.ThinkTimeMs, Limits::ThinkTimeMin, Limits::ThinkTimeMax, ScaledStep(Limits::ThinkTimeStep), FormatTime, {}
            )).ShowIf([&profile, shown]() { return shown() && !profile.LimitByDepth; });

            addRow(*page, "Search depth", "Depth the engine searches to on every move", MakeIntStepper(
                m_Ctx, profile.SearchDepth, Limits::DepthMin, Limits::DepthMax, PlusMinusOne, Plain, {}
            )).ShowIf([&profile, shown]() { return shown() && profile.LimitByDepth; });
        });

        forProfiles([&](EngineProfile& profile, const auto& shown) {
            addToggle(*page, "Opening book", "Use the engine's own opening book", profile.OwnBook).ShowIf(shown);
        });

        addToggle(*page, "Ponder", "Keeps thinking while it's your turn", m_Settings.Ponder, [this]() {
            m_Engine.StopPonder();
            afterPositionChanged();
        });

        addRow(*page, "Ponder limit", "How much engine ponders for", MakeIntStepper(
            m_Ctx, m_Settings.PonderFactor, 0, Chess::MaxPonderFactor, PlusMinusOne,
            [](int value) { return value == 0 ? std::string("Infinite") : std::to_string(value) + "x"; },
            [this]() { scheduleEngineConfig(); }
        )).ShowIf([this]() { return m_Settings.Ponder; });

        addRow(*page, "Evaluation depth", "How far the evaluation bar looks into the position", MakeIntStepper(
            m_Ctx, m_Settings.EvalDepth, Tables::Analysis::MinDepth, Tables::Analysis::MaxDepth, PlusMinusOne, Plain, {}
        )).ShowIf([this]() { return m_Settings.ShowEvalBar; });

        addToggle(*page, "Gotta Catch'em All!", "Captures all your pieces before mating", m_Settings.CatchAll, [this]() { scheduleEngineConfig(); });

        forProfiles([&](EngineProfile& profile, const auto& shown) {
            addRow(*page, "Hash size", "Memory for the transposition table", MakeIntStepper(
                m_Ctx, profile.HashMB, 1, static_cast<int>(Platform::MaxHashMB()), HashStep, FormatHash, [this]() { scheduleEngineConfig(); }
            )).ShowIf(shown);
        });

        addRow(*page, "Threads", "Search threads, up to " + std::to_string(Platform::TotalThreads()), MakeIntStepper(
            m_Ctx, m_Settings.Threads, 1, static_cast<int>(Platform::TotalThreads()), PlusMinusOne, Plain, [this]() { scheduleEngineConfig(); }
        ));

        tabs->AddPage("Engine", std::move(page));
    }

    // display
    {
        auto page = std::make_unique<Column>(m_Ctx, 8.f);

        const auto addPicker = [&](const std::string& title, TileGrid::Model model) {
            constexpr float TileGap = 8.f, VisibleRows = 3.3f;

            const float height = VisibleRows * (model.TileHeight + TileGap);

            page->Add<Label>(title, 11.5f, Tone::Dim, true);
            page->Add<ScrollView>(std::make_unique<TileGrid>(m_Ctx, std::move(model)), height);
            page->Add<Spacer>(6.f);
            };

        TileGrid::Model themes;
        themes.Count = Themes::Count;
        themes.Columns = 2;
        themes.TileHeight = 52.f;
        themes.PreviewSize = {36.f, 36.f};
        themes.Name = [](std::size_t i) { return Themes::List()[i].Name; };
        themes.Selected = [this]() { return m_ThemeIdx; };
        themes.Select = [this](std::size_t i) { setTheme(i); };
        themes.DrawPreview = [](const Painter& painter, sf::FloatRect rect, std::size_t i) {
            const auto& colors = Themes::List()[i].Checkerboard;
            const float half = rect.size.x * 0.5f;

            painter.Fill(sf::FloatRect({rect.position.x, rect.position.y}, {half, half}), colors[0]);
            painter.Fill(sf::FloatRect({rect.position.x + half, rect.position.y}, {half, half}), colors[1]);
            painter.Fill(sf::FloatRect({rect.position.x, rect.position.y + half}, {half, half}), colors[1]);
            painter.Fill(sf::FloatRect({rect.position.x + half, rect.position.y + half}, {half, half}), colors[0]);
            };

        TileGrid::Model pieces;
        pieces.Count = m_PieceSets.Count();
        pieces.Columns = 2;
        pieces.TileHeight = 52.f;
        pieces.PreviewSize = {72.f, 36.f};
        pieces.Name = [this](std::size_t i) { return m_PieceSets.At(i).Name; };
        pieces.Selected = [this]() { return m_PieceIdx; };
        pieces.Select = [this](std::size_t i) { (void)setPieceSet(i); };
        pieces.DrawPreview = [this](const Painter& painter, sf::FloatRect rect, std::size_t i) {
            const sf::Texture* preview = m_PieceSets.Preview(i);

            if (!preview) return;

            const float w = static_cast<float>(preview->getSize().x), h = static_cast<float>(preview->getSize().y);
            const float left = rect.position.x, top = rect.position.y;
            const float right = left + rect.size.x, bottom = top + rect.size.y;

            const sf::Vertex vertices[] = {
                sf::Vertex(sf::Vector2f(left, top), sf::Color::White, sf::Vector2f(0.f, 0.f)),
                sf::Vertex(sf::Vector2f(right, top), sf::Color::White, sf::Vector2f(w, 0.f)),
                sf::Vertex(sf::Vector2f(left, bottom), sf::Color::White, sf::Vector2f(0.f, h)),
                sf::Vertex(sf::Vector2f(right, bottom), sf::Color::White, sf::Vector2f(w, h))
            };

            painter.Target.draw(vertices, 4, sf::PrimitiveType::TriangleStrip, preview);
            };

        addPicker("BOARD THEME", std::move(themes));
        addPicker("PIECES", std::move(pieces));

        addToggle(*page, "Evaluation bar", "Show the bar beside the board", m_Settings.ShowEvalBar, [this]() { layout(); });
        addToggle(*page, "Move list", "Show played moves in the side panel", m_Settings.ShowMoveList);
        addToggle(*page, "Coordinates", "Rank and file labels on the board", m_Settings.ShowCoordinates);

        tabs->AddPage("Display", std::move(page));
    }

    // sound
    {
        auto page = std::make_unique<Column>(m_Ctx);

        addToggle(*page, "Sound effects", "Play sounds for moves and results", m_Settings.SoundEnabled, [this]() { applySound(); });

        addRow(*page, "Volume", "How loud the sound effects are", MakeIntStepper(
            m_Ctx, m_Settings.Volume, Limits::VolumeMin, Limits::VolumeMax, PlusMinusTen,
            [](int value) { return std::to_string(value) + "%"; }, [this]() { applySound(); }
        ));

        tabs->AddPage("Sound", std::move(page));
    }

    // online
    {
        auto page = std::make_unique<Column>(m_Ctx);

        const auto makeField = [this](const std::string& placeholder, std::string& setting) {
            auto field = std::make_unique<TextField>(m_Ctx, placeholder);
            TextField* raw = field.get();

            field->SetValue(setting);
            field->SetOnChange([raw, &setting]() { setting = raw->Value(); });
            field->Width(220.f);
            field->MaxLength(Limits::PlayerNameMax);

            return field;
            };

        addRow(*page, "Player name", "Shown to your opponent", makeField("Player", m_Settings.PlayerName));

        tabs->AddPage("Online", std::move(page));
    }

    struct Section {
        std::string Name;
        std::string Text;
        std::function<void()> Reset;
    };

    std::vector<Section> sections = {
        {"Engine", "All three profiles and the other engine options go back to their defaults.", [this]() {
            m_Settings.ResetEngine();
            m_Engine.StopPonder();
            scheduleEngineConfig();
        }},
        {"Display", "Theme, pieces and board options go back to their defaults.", [this]() {
            m_Settings.ResetDisplay();
            setTheme(Themes::IndexOf(m_Settings.Theme));
            (void)setPieceSet(m_PieceSets.IndexOf(m_Settings.PieceSet));
            layout();
        }},
        {"Sound", "Sound effects and volume go back to their defaults.", [this]() {
            m_Settings.ResetSound();
            applySound();
        }},
        {"Online", "Your player name goes back to Player.", [this]() { m_Settings.ResetOnline(); }}
    };

    tabs->SetOnReset([this, sections = std::move(sections)](std::size_t index) {
        const Section& section = sections[index];

        openConfirm(
            "Restore " + section.Name + " defaults?", section.Text, "Restore",
            [this, index, reset = section.Reset]() {
                reset();
                openMenu(index);
            },
            [this, index]() { openMenu(index); }
        );
    });

    tabs->SetActive(tab);

    showDialog(std::make_unique<Dialog>(m_Ctx, std::move(tabs), 720.f, DialogHeight, 0.f));
}

void Application::openNewGame(std::optional<NewGameTab> tab) {
    using namespace UI;

    auto tabs = std::make_unique<TabView>(m_Ctx, [this]() { closeDialog(); });
    tabs->SetSidebar("NEW GAME", 210.f);

    m_NewGameFen.clear();

    // the position is shared, so every field shows the same text
    const auto fields = std::make_shared<std::vector<TextField*>>();
    // what the start button does on each tab
    std::vector<std::function<void()>> actions;

    // 0 white, 1 random, 2 black
    const auto playsBlack = [](int side) {
        std::random_device device;
        return side == 2 || (side == 1 && std::uniform_int_distribution<int>(0, 1)(device) == 1);
        };

    const auto makePage = [&](NewGameTab kind) {
        auto page = std::make_unique<Column>(m_Ctx, 12.f);

        TextField* code = nullptr;

        if (kind == NewGameTab::Join) {
            // the host's position and options apply, so only the code is asked for
            page->Add<Label>("GAME CODE", 11.5f, Tone::Dim, true);

            Row& codeRow = page->Add<Row>(8.f);
            TextField& field = codeRow.Add<TextField>("Enter the code, like K7Q-M2X");
            codeRow.Add<Button>("Paste", ButtonKind::Standard, std::nullopt, [&field]() { field.Paste(); }).Width(90.f);

            if (!m_JoinCode.empty()) field.SetValue(Net::FormatCode(m_JoinCode));
            code = &field;

            page->Add<Label>("Ask your friend for their code. They choose the colours and game options.", 13.f, Tone::Dim);
        } else {
            page->Add<Label>("STARTING POSITION", 11.5f, Tone::Dim, true);

            Row& position = page->Add<Row>(8.f);
            TextField& fen = position.Add<TextField>("Standard position, or paste a FEN");
            position.Add<Button>("Paste", ButtonKind::Standard, std::nullopt, [&fen]() { fen.Paste(); }).Width(90.f);

            fields->push_back(&fen);
            fen.SetOnChange([this, &fen, fields]() {
                m_NewGameFen = fen.Value();
                for (TextField* other : *fields) other->SetValue(m_NewGameFen);
            });
        }

        if (kind == NewGameTab::Engine) {
            // the same settings as in the menu
            std::vector<Choice> profiles;
            for (const char* name : ProfileNames) profiles.push_back({name, "", std::nullopt});

            page->Add<Label>("ENGINE PROFILE", 11.5f, Tone::Dim, true);
            page->Add<ChoiceBar>(
                std::move(profiles),
                [this]() { return static_cast<int>(m_Settings.ActiveProfile); },
                [this](int index) {
                    m_Settings.ActiveProfile = static_cast<std::size_t>(index);
                    m_Engine.StopPonder();
                    scheduleEngineConfig();
                }
            );

            page->Add<Label>("PLAY AS", 11.5f, Tone::Dim, true);
            page->Add<SidePicker>(m_EngineSide);

            page->Add<FormRow>("Gotta Catch'em All!", "Captures all your pieces before mating",
                std::make_unique<Toggle>(m_Ctx, m_Settings.CatchAll, [this]() { scheduleEngineConfig(); }));
        }

        if (kind == NewGameTab::Host) {
            page->Add<Label>("PLAY AS", 11.5f, Tone::Dim, true);
            page->Add<SidePicker>(m_HostSide);

            page->Add<FormRow>("Evaluation bar", "Shown to both players", std::make_unique<Toggle>(m_Ctx, m_NewGameEval));
            page->Add<FormRow>("Use engine", "Hint and Best Move for both players", std::make_unique<Toggle>(m_Ctx, m_NewGameAssist));
        }

        Label& error = page->Add<Label>("", 12.5f, Tone::Danger);

        actions.emplace_back([this, kind, code, &error, playsBlack]() {
            if (kind == NewGameTab::Join) {
                const std::string normalized = Net::NormalizeCode(code->Value());

                if (normalized.empty()) {
                    error.SetText("Codes are 6 letters and numbers, like K7Q-M2X.");
                    return;
                }

                closeDialog();
                startJoining(normalized);
                return;
            }

            if (!m_NewGameFen.empty()) {
                const std::optional<Chess::Placement> placement = Chess::Notation::ParseFen(m_NewGameFen);

                if (!placement || !Chess::Notation::IsPlausible(*placement)) {
                    error.SetText("That position can't be played. Check the FEN.");
                    return;
                }
            }

            closeDialog();

            if (kind == NewGameTab::Host) {
                startHosting(m_NewGameFen, playsBlack(m_HostSide), m_NewGameEval, m_NewGameAssist);
                return;
            }

            // a changed setting has to reach the engine before it moves
            if (m_ConfigDirty) applyEngineConfig();

            const bool engine = kind == NewGameTab::Engine;
            (void)startNewGame(engine ? GameMode::Engine : GameMode::Local, engine && playsBlack(m_EngineSide), m_NewGameFen);
        });

        return page;
        };

    tabs->AddSection("OFFLINE");
    tabs->AddPage("Engine", makePage(NewGameTab::Engine), Icon::Cpu);
    tabs->AddPage("Local", makePage(NewGameTab::Local), Icon::Users);
    tabs->AddSection("ONLINE");
    tabs->AddPage("Host", makePage(NewGameTab::Host), Icon::Host);
    tabs->AddPage("Join", makePage(NewGameTab::Join), Icon::Join);

    // without a pick, opens on the kind of game being played
    NewGameTab current = NewGameTab::Local;
    if (m_Mode == GameMode::Engine) current = NewGameTab::Engine;
    else if (online()) current = m_NetHost ? NewGameTab::Host : NewGameTab::Join;

    tabs->SetActive(static_cast<std::size_t>(tab.value_or(current)));

    TabView* view = tabs.get();
    tabs->SetAction(
        [view]() -> std::string {
            switch (static_cast<NewGameTab>(view->Active())) {
            case NewGameTab::Host: return "Host Game";
            case NewGameTab::Join: return "Join Game";
            default: return "Start Game";
            }
        },
        [actions = std::move(actions)](std::size_t index) { actions[index](); }
    );

    showDialog(std::make_unique<Dialog>(m_Ctx, std::move(tabs), 720.f, DialogHeight, 0.f));
}

void Application::openImport() {
    using namespace UI;

    constexpr float BoxHeight = 220.f;

    auto content = std::make_unique<Column>(m_Ctx, 12.f);

    content->Add<Header>("Import PGN", [this]() { closeDialog(); });

    // what was pasted, shared by both buttons
    const auto pgn = std::make_shared<std::string>();

    // laid out like the Share dialog, with Paste where Copy is
    Row& heading = content->Add<Row>(8.f);
    heading.Add<Label>("PGN", 11.5f, Tone::Dim, true).Middle();
    Button& paste = heading.Add<Button>("Paste", ButtonKind::Small);

    auto text = std::make_unique<TextBlock>(m_Ctx, "", 13.f);
    TextBlock& preview = *text;
    preview.Placeholder("Copy a game's PGN, then paste it here.").MinHeight(BoxHeight);

    Column& box = content->Add<Column>(0.f, 12.f, 12.f);
    box.Background(m_Ctx.Pal.Inset, std::nullopt, 8.f);
    box.Add<ScrollView>(std::move(text), BoxHeight);

    // the error sits beside the button, so showing one moves nothing
    Row& footer = content->Add<Row>(12.f);
    Label& error = footer.Add<Label>("", 12.5f, Tone::Danger);
    error.Middle();
    Button& import = footer.Add<Button>("Import", ButtonKind::Primary);
import.Width(120.f);
import.SetEnabled(false);

    paste.SetOnClick([pgn, &preview, &error, &import]() {
        *pgn = sf::Clipboard::getString().toAnsiString();
        std::erase(*pgn, '\r');

        preview.SetText(*pgn);
        error.SetText("");
    import.SetEnabled(!pgn->empty());
        });

import.SetOnClick([this, pgn, &error]() {
    std::string problem;
    const auto parsed = Chess::Notation::ParsePgn(*pgn, problem);

    if (!parsed) {
        m_Sfx.Play(Sfx::Illegal);
        error.SetText(problem);
        return;
    }

    closeDialog();
    loadPgn(*parsed);
    });

        showDialog(std::make_unique<Dialog>(m_Ctx, std::move(content), 520.f));
}

void Application::openOnlineWait() {
    using namespace UI;

    auto content = std::make_unique<Column>(m_Ctx, 14.f);

    m_WaitHeader = &content->Add<Header>("Online Game", [this]() { closeDialog(); });
    m_WaitHeader->SetDot(m_Ctx.Pal.StatusConnecting, true);

    const auto hosting = [this]() { return m_NetHost; };

    content->Add<Label>("Share this code with your opponent", 14.f, Tone::Dim).ShowIf(hosting);

    Label& code = content->Add<Label>("", 44.f, Tone::Normal, true);
    code.ShowIf(hosting);
    m_WaitCode = &code;

    content->Add<Button>("Copy Code", ButtonKind::Standard, std::nullopt, [this]() {
        sf::Clipboard::setString(Net::FormatCode(m_Net.Code()));
        m_Sfx.Play(Sfx::Notify);
    }).ShowIf(hosting);

    m_WaitStatus = &content->Add<Label>("", 15.f, Tone::Normal, true);

    Row& footer = content->Add<Row>(10.f);
    footer.Add<Button>("Cancel", ButtonKind::Standard, std::nullopt, [this]() { closeDialog(); });
    footer.Add<Button>("Try Again", ButtonKind::Primary, std::nullopt, [this]() {
        if (m_NetHost) m_Net.Host(Net::GenerateCode(), netConfig());
        else m_Net.Join(m_JoinCode, netConfig());
    }).ShowIf([this]() { return m_Net.GetState() == Net::Session::State::Closed; });

    auto dialog = std::make_unique<Dialog>(m_Ctx, std::move(content), 480.f);

    m_WaitDialog = dialog.get();
    showDialog(std::move(dialog));
}

void Application::openShare() {
    using namespace UI;

    auto content = std::make_unique<Column>(m_Ctx, 12.f);

    content->Add<Header>("Share", [this]() { closeDialog(); });

    // titled box with a copy button
    const auto addSection = [&](const std::string& title, std::string text, float height) {
        Row& heading = content->Add<Row>(8.f);
        heading.Add<Label>(title, 11.5f, Tone::Dim, true).Middle();
        heading.Add<Button>("Copy", ButtonKind::Small, std::nullopt, [this, text]() {
            sf::Clipboard::setString(text);
            m_Sfx.Play(Sfx::Notify);
        });

        Column& box = content->Add<Column>(0.f, 12.f, 12.f);
        box.Background(m_Ctx.Pal.Inset, std::nullopt, 8.f);
        box.Add<ScrollView>(std::make_unique<TextBlock>(m_Ctx, std::move(text), 13.f), height);
        };

    addSection("FEN", Chess::Notation::ToFen(m_Game.ViewBoard()), 40.f);
    addSection("PGN", buildPgn(), 220.f);

    showDialog(std::make_unique<Dialog>(m_Ctx, std::move(content), 520.f));
}

void Application::openWelcome() {
    using namespace UI;

    auto content = std::make_unique<Column>(m_Ctx, 14.f);

    content->Add<Header>("Welcome", [this]() { closeDialog(); });
    content->Add<Label>("What should we call you? Your opponents see this name in online games.", 14.f, Tone::Dim);

    TextField& name = content->Add<TextField>("Player");
    name.MaxLength(Limits::PlayerNameMax);
    name.Focus();

    const auto confirm = [this, &name]() {
        m_Settings.PlayerName = name.Value().empty() ? "Player" : name.Value();
        closeDialog();
        };

    name.SetOnSubmit(confirm);

    Row& footer = content->Add<Row>(10.f);
    footer.Add<Button>("Cancel", ButtonKind::Standard, std::nullopt, [this]() { closeDialog(); });
    footer.Add<Button>("Confirm", ButtonKind::Primary, std::nullopt, confirm);

    showDialog(std::make_unique<Dialog>(m_Ctx, std::move(content), 460.f));
}

void Application::openConfirm(std::string title, std::string text, std::string confirmLabel, std::function<void()> onConfirm, std::function<void()> onCancel) {
    using namespace UI;

    auto content = std::make_unique<Column>(m_Ctx, 14.f);

    content->Add<Header>(std::move(title), [this]() { closeDialog(); });
    content->Add<Label>(std::move(text), 14.f, Tone::Dim);

    Row& footer = content->Add<Row>(10.f);
    footer.Add<Button>("Cancel", ButtonKind::Standard, std::nullopt, [this, onCancel = std::move(onCancel)]() {
        closeDialog();
        if (onCancel) onCancel();
    });
    footer.Add<Button>(std::move(confirmLabel), ButtonKind::Danger, std::nullopt, [this, onConfirm = std::move(onConfirm)]() {
        closeDialog();
        onConfirm();
    });

    showDialog(std::make_unique<Dialog>(m_Ctx, std::move(content), 420.f));
}
