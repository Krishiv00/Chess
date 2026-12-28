#include "GUI/Launcher.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "GUI/Settings.hpp"

#include "GUI/Tables.hpp"

using namespace Tables::Window;

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(__linux__) && __has_include(<X11/Xlib.h>)
#include <dlfcn.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#define CHESS_X11_WINDOWS
#endif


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

#if defined(_WIN32)
static bool IsMaximized(sf::WindowHandle handle) {
    return IsZoomed(static_cast<HWND>(handle)) != 0;
}

static bool Maximize(sf::WindowHandle handle) {
    ShowWindow(static_cast<HWND>(handle), SW_MAXIMIZE);
    return true;
}
#elif defined(CHESS_X11_WINDOWS)
// loaded at runtime, so there is no link dependency
class X11 final {
private:
    using OpenDisplayFn = Display * (*)(const char*);
    using InternAtomFn = Atom(*)(Display*, const char*, Bool);
    using GetPropertyFn = int (*)(Display*, Window, Atom, long, long, Bool, Atom, Atom*, int*, unsigned long*, unsigned long*, unsigned char**);
    using SendEventFn = Status(*)(Display*, Window, Bool, long, XEvent*);
    using RootWindowFn = Window(*)(Display*);
    using FlushFn = int (*)(Display*);
    using FreeFn = int (*)(void*);

    Display* m_Display{nullptr};
    InternAtomFn m_InternAtom{nullptr};
    GetPropertyFn m_GetProperty{nullptr};
    SendEventFn m_SendEvent{nullptr};
    RootWindowFn m_RootWindow{nullptr};
    FlushFn m_Flush{nullptr};
    FreeFn m_Free{nullptr};

    X11() {
        void* lib = dlopen("libX11.so.6", RTLD_LAZY);

        if (!lib) return;

        const auto open = reinterpret_cast<OpenDisplayFn>(dlsym(lib, "XOpenDisplay"));
        m_InternAtom = reinterpret_cast<InternAtomFn>(dlsym(lib, "XInternAtom"));
        m_GetProperty = reinterpret_cast<GetPropertyFn>(dlsym(lib, "XGetWindowProperty"));
        m_SendEvent = reinterpret_cast<SendEventFn>(dlsym(lib, "XSendEvent"));
        m_RootWindow = reinterpret_cast<RootWindowFn>(dlsym(lib, "XDefaultRootWindow"));
        m_Flush = reinterpret_cast<FlushFn>(dlsym(lib, "XFlush"));
        m_Free = reinterpret_cast<FreeFn>(dlsym(lib, "XFree"));

        if (open && m_InternAtom && m_GetProperty && m_SendEvent && m_RootWindow && m_Flush && m_Free) {
            m_Display = open(nullptr);
        }
    }

public:
    static X11& Get() {
        static X11 instance;
        return instance;
    }

    bool IsMaximized(Window window) const {
        if (!m_Display) return false;

        const Atom state = m_InternAtom(m_Display, "_NET_WM_STATE", False);
        const Atom horizontal = m_InternAtom(m_Display, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
        const Atom vertical = m_InternAtom(m_Display, "_NET_WM_STATE_MAXIMIZED_VERT", False);

        Atom type;
        int format;
        unsigned long count = 0, remaining = 0;
        unsigned char* data = nullptr;

        if (m_GetProperty(m_Display, window, state, 0, 1024, False, XA_ATOM, &type, &format, &count, &remaining, &data) != Success || !data) {
            return false;
        }

        bool horz = false, vert = false;
        const Atom* atoms = reinterpret_cast<const Atom*>(data);

        for (unsigned long i = 0; i < count; ++i) {
            horz |= atoms[i] == horizontal;
            vert |= atoms[i] == vertical;
        }

        m_Free(data);

        return horz && vert;
    }

    bool Maximize(Window window) const {
        if (!m_Display) return false;

        XEvent event{};
        event.xclient.type = ClientMessage;
        event.xclient.window = window;
        event.xclient.message_type = m_InternAtom(m_Display, "_NET_WM_STATE", False);
        event.xclient.format = 32;
        event.xclient.data.l[0] = 1; // _NET_WM_STATE_ADD
        event.xclient.data.l[1] = static_cast<long>(m_InternAtom(m_Display, "_NET_WM_STATE_MAXIMIZED_HORZ", False));
        event.xclient.data.l[2] = static_cast<long>(m_InternAtom(m_Display, "_NET_WM_STATE_MAXIMIZED_VERT", False));
        event.xclient.data.l[3] = 1; // source: application

        m_SendEvent(m_Display, m_RootWindow(m_Display), False, SubstructureNotifyMask | SubstructureRedirectMask, &event);
        m_Flush(m_Display);
        return true;
    }
};

static bool IsMaximized(sf::WindowHandle handle) {
    return X11::Get().IsMaximized(static_cast<Window>(handle));
}

static bool Maximize(sf::WindowHandle handle) {
    return X11::Get().Maximize(static_cast<Window>(handle));
}
#else
static bool IsMaximized(sf::WindowHandle) {
    return false;
}

static bool Maximize(sf::WindowHandle) {
    return false;
}
#endif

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

    m_Window.create(
        sf::VideoMode(m_RestoredSize),
        config.WindowTitle,
        config.WindowStyle,
        sf::State::Windowed
    );

    m_Window.setMinimumSize(sf::Vector2u(static_cast<unsigned int>(std::ceil(MinAspect * MinHeight)), MinHeight));
    m_Window.setMaximumSize(sf::VideoMode::getDesktopMode().size);

    m_Window.clear();
    m_Window.display();

    m_Window.setFramerateLimit(config.Fps);

    if (saved.WindowMaximized) m_AwaitingResize = Maximize(m_Window.getNativeHandle());

    m_Application.SetTargetSize(m_Window.getSize());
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
    while (const std::optional<sf::Event> event = m_Window.pollEvent()) {
        onEvent(event.value());
    }
}

bool Launcher::LoadResources(const std::filesystem::path& root) {
    if (!m_Application.LoadResources(root)) [[unlikely]] {
        m_Window.close();

        return false;
    }

    // on screen as soon as it can be drawn, what follows doesn't change the picture
    settleWindowSize();
    Update();
    Render();

    m_Application.LoadDeferred(root);
    m_Window.setIcon(sf::Image(root / "icon.png"));

    sf::Image sheet;

    if (sheet.loadFromFile(root / "Textures" / "Cursor" / "grab.png") && sheet.getSize().x >= 2) {
        m_Cursors[static_cast<std::size_t>(UI::CursorKind::Grab)] = CursorFromSheet(sheet, 0);
        m_Cursors[static_cast<std::size_t>(UI::CursorKind::Grabbing)] = CursorFromSheet(sheet, 1);
    }

    // the first frame may have made a system cursor in their place
    applyCursor(true);

    return true;
}

void Launcher::settleWindowSize() {
    // Windows has the resize queued already, an X11 window manager may still be working on it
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

    if (!IsMaximized(m_Window.getNativeHandle())) {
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
    const bool maximized = IsMaximized(m_Window.getNativeHandle());

    if (!maximized) m_RestoredSize = m_Window.getSize();

    m_Application.SetWindowState(m_RestoredSize, maximized);
}

void Launcher::onEvent(const sf::Event& event) {
    if (event.is<sf::Event::Closed>()) {
        m_Window.close();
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
