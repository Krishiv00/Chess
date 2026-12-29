#include "GUI/Desktop/Application.hpp"

#include <algorithm>

#include "GUI/Shared/Tables.hpp"

using namespace Tables::Panel;

#pragma region Setup

void Application::onGameShown() {
    m_Previewing = false;
    m_HoverTime = 0.f;
    layout();
}

bool Application::LoadResources() {
    if (!loadGame()) return false;

    buildPanel();
    layout();
    startFirstGame();

    if (m_FirstRun) openWelcome();

    return true;
}

void Application::SetTargetSize(sf::Vector2u size) {
    m_WindowSize = size;
    layout();
}

void Application::SetWindowState(sf::Vector2u restoredSize, bool maximized) {
    m_Settings.WindowWidth = static_cast<int>(restoredSize.x);
    m_Settings.WindowHeight = static_cast<int>(restoredSize.y);
    m_Settings.WindowMaximized = maximized;

    saveSettings();
}

void Application::layout() {
    const float width = static_cast<float>(m_WindowSize.x);
    const float height = static_cast<float>(m_WindowSize.y);

    m_Ctx.Scale = height / 800.f;

    const float evalWidth = evalBarVisible() ? height * EvalBarWidth : 0.f;

    m_EvalBarRect = sf::FloatRect({0.f, 0.f}, {evalWidth, height});
    m_BoardView.SetGeometry({evalWidth, 0.f}, height / Chess::Ranks);

    // panel takes what the board leaves, hiding the eval bar widens it
    m_PanelRect = sf::FloatRect({evalWidth + height, 0.f}, {std::max(0.f, width - evalWidth - height), height});

    if (m_Panel) m_Panel->SetRect(m_PanelRect);
    if (m_Dialog) m_Dialog->SetWindow(sf::Vector2f(m_WindowSize));
}

void Application::setPreview(bool shown) {
    if (shown == m_Previewing) return;

    // parked: the game is in memory, saved: it was replayed from the file
    const Game& offered = m_Parked ? m_Game : *m_Preview;
    const Game& resting = m_Parked ? m_HomeBoard : m_Game;

    const Chess::Board before = m_BoardView.Source().ViewBoard();

    // the board stays turned the way it is
    m_BoardView.NewGame();
    m_BoardView.SetSource(shown ? offered : resting);
    m_BoardView.AnimateJump(before);
    m_Previewing = shown;
}

#pragma region Frame

void Application::Update(float deltaTime, sf::Vector2i mousePosition) {
    reapDialogs();
    updateGame(deltaTime);

    // only a pointer that stays, so passing over the button shows nothing
    const bool hovering = m_Home && (m_Parked || m_Saved) && !m_Dialog && m_ContinueButton->Hovered();
    m_HoverTime = hovering ? m_HoverTime + deltaTime : 0.f;
    setPreview(m_HoverTime >= Tables::App::ContinueHoverDelay);

    updateBoard(deltaTime);

    const sf::Vector2f mouse(mousePosition);

    // widgets come and go, relayout the panel every frame
    syncGraph(*m_Graph);
    syncPanel();
    m_Panel->SetRect(m_PanelRect);
    m_Panel->Update(deltaTime, m_Dialog ? UI::NoMouse : mouse);

    if (m_Dialog) m_Dialog->Update(deltaTime, mouse);

    reapDialogs();
}

void Application::Render(sf::RenderTarget& target, sf::Vector2i mousePosition) const {
    const UI::Painter painter(target, m_Ctx);

    target.clear(m_Ctx.Pal.Window);

    if (evalBarVisible()) {
        m_EvalBar.Render(painter, m_EvalBarRect.position, m_EvalBarRect.size, m_BoardView.Flipped(), m_Theme->GetEvaluationBar());
    }

    m_BoardView.Render(painter, m_Dialog ? sf::Vector2i(-1, -1) : mousePosition);

    painter.Fill(m_PanelRect, m_Ctx.Pal.Panel);
    m_Panel->Render(painter);

    if (m_Dialog) m_Dialog->Render(painter);
}

#pragma region Input

void Application::HandleKeyPressed(sf::Keyboard::Scancode key, bool control, bool shift) {
    if (m_Dialog) {
        m_Dialog->OnKey(key, control, shift);
        reapDialogs();
    } else if (key == sf::Keyboard::Scancode::Escape) {
        // first out of whatever is half done on the board, then home
        if (!m_BoardView.CancelPending()) goHome();
    } else if (!m_Home) {
        const std::size_t ply = m_Game.ViewPly();

        if (key == sf::Keyboard::Scancode::Left && ply) browseTo(ply - 1);
        else if (key == sf::Keyboard::Scancode::Right) browseTo(ply + 1);
        else if (key == sf::Keyboard::Scancode::Home) browseTo(0);
        else if (key == sf::Keyboard::Scancode::End) browseTo(m_Game.History().size());
        else if (key == sf::Keyboard::Scancode::Z && control) requestUndo();
    }
}

void Application::HandleTextEntered(char32_t unicode) {
    if (m_Dialog) m_Dialog->OnText(unicode);
}

void Application::HandleMouseButtonPressed(sf::Mouse::Button button, sf::Vector2i position) {
    const sf::Vector2f point(position);

    if (m_Dialog) {
        if (button == sf::Mouse::Button::Left) m_Dialog->OnPressed(point);

        reapDialogs();
        return;
    }

    if (button == sf::Mouse::Button::Left && m_PanelRect.contains(point)) {
        (void)m_Panel->OnPressed(point);
        return;
    }

    // touching the board holds it still, to move or draw on
    stopPlayback();
    m_BoardView.HandlePressed(button, position);
}

void Application::HandleMouseButtonReleased(sf::Mouse::Button button, sf::Vector2i position) {
    const sf::Vector2f point(position);

    if (m_Dialog) {
        if (button == sf::Mouse::Button::Left) m_Dialog->OnReleased(point);

        reapDialogs();
        return;
    }

    if (button == sf::Mouse::Button::Left) m_Panel->OnReleased(point);

    m_BoardView.HandleReleased(button, position);

    // a panel button may have asked for a dialog
    reapDialogs();
}

UI::CursorKind Application::CursorAt(sf::Vector2i position) const {
    const sf::Vector2f point(position);

    if (m_Dialog) return m_Dialog->CursorAt(point);
    if (m_PanelRect.contains(point)) return m_Panel->CursorAt(point);

    return m_BoardView.CursorAt(position);
}

void Application::HandleMouseMoved(sf::Vector2i position) {
    if (!m_Dialog) m_BoardView.HandleMoved(position);
}

void Application::HandleMouseWheel(sf::Vector2i position, float delta) {
    const sf::Vector2f point(position);

    if (m_Dialog) m_Dialog->OnScroll(point, delta);
    else (void)m_Panel->OnScroll(point, delta);
}
