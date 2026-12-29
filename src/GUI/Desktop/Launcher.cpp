#include "GUI/Desktop/Launcher.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "GUI/Shared/App/Settings.hpp"
#include "GUI/Shared/Platform.hpp"

#include "GUI/Shared/Tables.hpp"

using namespace Tables::Window;

// sheet holds two cursors side by side
[[nodiscard]]
static std::optional<sf::Cursor> CursorFromSheet(const sf::Image& sheet, unsigned int column) {
    const unsigned int width = sheet.getSize().x / 2, height = sheet.getSize().y;

    std::vector<uint8_t> pixels;
    pixels.reserve(static_cast<std::size_t>(width) * height * 4);

    for (unsigned int y = 0; y < height; ++y) {
        for (unsigned int x = 0; x < width; ++x) {
            const sf::Color color = sheet.getPixel({column * width + x, y});

            pixels.insert(pixels.end(), {color.r, color.g, color.b, color.a});
        }
    }

    return sf::Cursor::createFromPixels(pixels.data(), {width, height}, {width / 2, height / 2});
}

[[nodiscard]]
static std::optional<sf::Cursor> MakeCursor(UI::CursorKind kind) {
    switch (kind) {
    case UI::CursorKind::Grab:
    case UI::CursorKind::Grabbing:
    case UI::CursorKind::Hand: return sf::Cursor::createFromSystem(sf::Cursor::Type::Hand);
    case UI::CursorKind::Text: return sf::Cursor::createFromSystem(sf::Cursor::Type::Text);
    case UI::CursorKind::NotAllowed: return sf::Cursor::createFromSystem(sf::Cursor::Type::NotAllowed);
    default: return sf::Cursor::createFromSystem(sf::Cursor::Type::Arrow);
    }
}

[[nodiscard]]
static sf::Vector2u ClampSize(sf::Vector2u size) {
    const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;

    unsigned int height = std::clamp(size.y, MinHeight, std::max(MinHeight, desktop.y));
    unsigned int width = std::max(size.x, static_cast<unsigned int>(std::ceil(MinAspect * static_cast<float>(height))));

    if (width > desktop.x) {
        width = desktop.x;
        height = std::min(height, static_cast<unsigned int>(static_cast<float>(width) / MinAspect));
    }

    return sf::Vector2u(width, std::max(1u, height));
}

Launcher::Launcher(const Config& config) {
    Settings saved;
    saved.Load(Tables::App::SettingsFile);

    const sf::Vector2u defaultSize(
        static_cast<unsigned int>(std::ceil(MinAspect * static_cast<float>(config.WindowSize))), config.WindowSize
    );

    const bool hasSavedSize = saved.WindowWidth > 0 && saved.WindowHeight > 0;

    m_RestoredSize = ClampSize(
        hasSavedSize ? sf::Vector2u(static_cast<unsigned int>(saved.WindowWidth), static_cast<unsigned int>(saved.WindowHeight)) : defaultSize
    );

    m_Native.Create(m_Window, sf::VideoMode(m_RestoredSize), config.WindowTitle, config.WindowStyle, saved.WindowMaximized);

    if (saved.WindowMaximized) {
        // some systems report the new size only a moment later
        m_AwaitingResize = m_Window.getSize() == m_RestoredSize;
        m_StateTimer = StateDelay;
    }

    m_Window.setMinimumSize(sf::Vector2u(static_cast<unsigned int>(std::ceil(MinAspect * MinHeight)), MinHeight));
    m_Window.setMaximumSize(sf::VideoMode::getDesktopMode().size);

    m_Window.clear();
    m_Window.display();

    m_Window.setFramerateLimit(config.Fps);

    m_Application.SetTargetSize(m_Window.getSize());
}

void Launcher::closeWindow() {
    m_Window.close();
    m_Native.Destroy();
}

// SFML holds its resize event back until the drag ends, so the size is brought up to date here
void Launcher::redrawAt(sf::Vector2u size) {
    m_Window.setSize(size);
    m_Window.setView(sf::View(sf::FloatRect(sf::Vector2f(), sf::Vector2f(m_Window.getSize()))));
    m_Application.SetTargetSize(m_Window.getSize());

    Update();
    Render();
}

void Launcher::Update() {
    // capped, a stall must not skip animations
    const float deltaTime = std::min(1.f / 60.f, m_Clock.restart().asSeconds());

    if (m_StateTimer > 0.f && (m_StateTimer -= deltaTime) <= 0.f) commitWindowState();

    m_Application.Update(deltaTime, sf::Mouse::getPosition(m_Window));

    applyCursor(false);
}

void Launcher::applyCursor(bool force) {
    const auto kind = static_cast<int>(m_Application.CursorAt(sf::Mouse::getPosition(m_Window)));

    if (kind == m_CursorKind && !force) return;

    auto& slot = m_Cursors[static_cast<std::size_t>(kind)];

    if (!slot) slot = MakeCursor(static_cast<UI::CursorKind>(kind));
    if (!slot) return;

    m_Window.setMouseCursor(*slot);
    m_CursorKind = kind;
}

void Launcher::Render() const {
    m_Window.clear();

    const sf::Vector2i mousePosition = sf::Mouse::getPosition(m_Window);

    m_Application.Render(m_Window, mousePosition);

    m_Window.display();
}

void Launcher::HandleEvents() {
    if (m_Native.PollCloseRequest()) closeWindow();

    while (const std::optional<sf::Event> event = m_Window.pollEvent()) {
        onEvent(event.value());
    }
}

bool Launcher::LoadResources() {
    if (!m_Application.LoadResources()) [[unlikely]] {
        closeWindow();

        return false;
    }

    // on screen as soon as it can be drawn, what follows doesn't change the picture
    settleWindowSize();
    Update();
    Render();

    m_Application.LoadDeferred();
    m_Window.setIcon(sf::Image(Platform::AssetPath("icon.png")));

    sf::Image sheet;

    if (sheet.loadFromFile(Platform::AssetPath("Textures/Cursor/grab.png")) && sheet.getSize().x >= 2) {
        m_Cursors[static_cast<std::size_t>(UI::CursorKind::Grab)] = CursorFromSheet(sheet, 0);
        m_Cursors[static_cast<std::size_t>(UI::CursorKind::Grabbing)] = CursorFromSheet(sheet, 1);
    }

    // the first frame may have made a system cursor in their place
    applyCursor(true);

    // this late, SFML's own size hints have long reached the window manager
    m_Native.SetMinAspect(m_Window, MinAspect);
    m_Native.SetRedraw(m_Window, [this](sf::Vector2u size) { redrawAt(size); });

    return true;
}

void Launcher::settleWindowSize() {
    // the resize may be queued already, or an X11 window manager may still be working on it
    const sf::Clock waited;

    while (m_AwaitingResize && waited.getElapsedTime() < sf::milliseconds(200)) {
        if (const std::optional<sf::Event> event = m_Window.waitEvent(sf::milliseconds(10))) onEvent(*event);
    }

    HandleEvents();
}

void Launcher::onResized(sf::Vector2u size) {
    if (size.x == 0 || size.y == 0) return;

    // creating the window reports its first size too, that isn't the one being waited for
    if (size != m_RestoredSize) m_AwaitingResize = false;

    if (!m_Native.IsMaximized(m_Window)) {
        const sf::Vector2u clamped = ClampSize(size);

        if (clamped != size) {
            m_Window.setSize(clamped);
            size = clamped;
        }
    }

    m_Window.setView(sf::View(sf::FloatRect(sf::Vector2f(), sf::Vector2f(size))));

    m_Application.SetTargetSize(size);
    m_Clock.restart();

    m_StateTimer = StateDelay;
}

void Launcher::commitWindowState() {
    const bool maximized = m_Native.IsMaximized(m_Window);

    if (!maximized) m_RestoredSize = m_Window.getSize();

    m_Application.SetWindowState(m_RestoredSize, maximized);
}

void Launcher::onEvent(const sf::Event& event) {
    if (event.is<sf::Event::Closed>()) {
        closeWindow();
    }

    else if (event.is<sf::Event::MouseEntered>()) {
        applyCursor(true);
    }

    else if (const auto* resize = event.getIf<sf::Event::Resized>()) {
        onResized(resize->size);
    }

    else if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        m_Application.HandleKeyPressed(key->scancode, key->control, key->shift);
    }

    else if (const auto* text = event.getIf<sf::Event::TextEntered>()) {
        m_Application.HandleTextEntered(text->unicode);
    }

    else if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
        m_Application.HandleMouseWheel(wheel->position, wheel->delta);
    }

    else if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>()) {
        m_Application.HandleMouseButtonPressed(pressed->button, pressed->position);
    }

    else if (const auto* released = event.getIf<sf::Event::MouseButtonReleased>()) {
        m_Application.HandleMouseButtonReleased(released->button, released->position);
    }

    else if (const auto* move = event.getIf<sf::Event::MouseMoved>()) {
        m_Application.HandleMouseMoved(move->position);
    }
}
