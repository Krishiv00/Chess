#include <random>
#include <cstdio>

#include "GUI/Desktop/Application.hpp"
#include "GUI/Shared/Platform.hpp"
#include "GUI/Shared/Tables.hpp"

namespace Limits = Tables::Limits;
using Tables::Widgets::DialogHeight;

// the step grows 5x with every decade past 20 * base
void Application::openMenu(std::size_t tab) {
    using namespace UI;

    auto tabs = std::make_unique<TabView>(m_Ctx, [this]() { closeDialog(); });

    tabs->AddPage("Engine", engineSettings());
    tabs->AddPage("Display", displaySettings());
    tabs->AddPage("Sound", soundSettings());
    tabs->AddPage("Online", onlineSettings());

    tabs->SetOnReset([this, sections = settingsSections()](std::size_t index) {
        const SettingsSection& section = sections[index];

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
    m_NewGameMinutes = m_Settings.Minutes;

    using namespace UI;

    auto tabs = std::make_unique<TabView>(m_Ctx, [this]() { closeDialog(); });
    tabs->SetSidebar("NEW GAME", 210.f);

    m_NewGameFen.clear();

    // the position is shared, so every field shows the same text
    const auto fields = std::make_shared<std::vector<TextField*>>();
    // what the start button does on each tab
    std::vector<std::function<void()>> actions;

    const auto makePage = [&](NewGameTab kind) {
        std::function<void()> submit;
        std::unique_ptr<Column> page = newGameForm(kind, fields, submit);

        actions.push_back(std::move(submit));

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
    showDialog(std::make_unique<UI::Dialog>(m_Ctx, importForm(), 520.f));
}

void Application::openOnlineWait() {
    auto dialog = std::make_unique<UI::Dialog>(m_Ctx, waitForm(), 480.f);

    m_WaitDialog = dialog.get();
    showDialog(std::move(dialog));
}

void Application::openShare() {
    showDialog(std::make_unique<UI::Dialog>(m_Ctx, shareForm(), 520.f));
}

void Application::openWelcome() {
    showDialog(std::make_unique<UI::Dialog>(m_Ctx, welcomeForm(), 460.f));
}

void Application::openConfirm(std::string title, std::string text, std::string confirmLabel, std::function<void()> onConfirm, std::function<void()> onCancel) {
    showDialog(std::make_unique<UI::Dialog>(
        m_Ctx, confirmForm(std::move(title), std::move(text), std::move(confirmLabel), std::move(onConfirm), std::move(onCancel)), 420.f
    ));
}

#pragma region Showing and closing

void Application::showDialog(std::unique_ptr<UI::Dialog> dialog) {
    stopPlayback();
    m_NextDialog = std::move(dialog);
    closeDialog();
}

void Application::closeDialog() {
    if (m_Dialog) m_Dialog->Close();
}

// dialogs only get destroyed here, never inside their own callbacks
void Application::reapDialogs() {
    if (m_Dialog && m_Dialog->Closed()) {
        if (m_Dialog.get() == m_WaitDialog) {
            m_WaitDialog = nullptr;
            m_WaitCode = m_WaitStatus = nullptr;
            m_WaitHeader = nullptr;

            if (!m_NetBegun) m_Net.Close();
        }

        m_Dialog.reset();

        if (m_ConfigDirty) {
            applyEngineConfig();
            afterPositionChanged();
        }

        saveSettings();
    }

    if (m_NextDialog) {
        m_Dialog = std::move(m_NextDialog);
        m_Dialog->SetWindow(sf::Vector2f(m_WindowSize));
    }
}

void Application::askConfirm(std::string title, std::string text, std::string confirmLabel, std::function<void()> onConfirm) {
    openConfirm(std::move(title), std::move(text), std::move(confirmLabel), std::move(onConfirm));
}

void Application::hideOnlineWait() {
    if (m_WaitDialog && m_Dialog.get() == m_WaitDialog) closeDialog();
}
