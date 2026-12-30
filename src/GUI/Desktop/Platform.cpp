#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <type_traits>

#include "GUI/Desktop/Window.hpp"
#include "GUI/Shared/Platform.hpp"
#include "GUI/Shared/Tables.hpp"

// system headers last, their macros must not reach the headers above
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CGGeometry.h>
#include <dlfcn.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <sys/sysctl.h>
#else
#include <unistd.h>
#if defined(__linux__) && __has_include(<X11/Xlib.h>)
#include <dlfcn.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#define CHESS_X11_WINDOWS
#endif
#endif

static constexpr uint64_t FallbackMemoryMB = 2048; // guess when the query fails

// every platform below provides these eight:
//   PhysicalMemoryMB, IsZoomedWindow, CreateMaximized, UseDarkTitleBar, KeepMinAspect, KeepDrawing,
//   PollCloseRequest, DestroyOwnedWindow

// draws a frame at a size, for systems that stall the main loop during a drag
static std::function<void(sf::Vector2u)> s_Redraw;

// drawing may resize the window, which must not start another frame inside this one
static void RedrawAt(unsigned int width, unsigned int height) {
    static bool drawing = false;

    if (drawing || !s_Redraw || width == 0 || height == 0) return;

    drawing = true;
    s_Redraw({width, height});
    drawing = false;
}

// a drag in progress, in client pixels
struct DragSize {
    int Width;
    int Height;
};

// for a corner, or where the dragged edge isn't known: the axis moved further leads
[[maybe_unused]]
static bool WidthLeads(DragSize size, DragSize start, float aspect) {
    return static_cast<float>(std::abs(size.Width - start.Width)) > static_cast<float>(std::abs(size.Height - start.Height)) * aspect;
}

// keeps the leading dimension as the user has it and moves the other one, only when too narrow
[[maybe_unused]]
static DragSize FitMinAspect(DragSize size, float aspect, bool widthLeads, int maxWidth) {
    const int minWidth = static_cast<int>(std::ceil(aspect * static_cast<float>(size.Height)));

    if (size.Width >= minWidth) return size;

    // the screen may not be wide enough for this height, then the width leads after all
    if (!widthLeads && minWidth <= maxWidth) return {minWidth, size.Height};

    const int width = widthLeads ? size.Width : maxWidth;

    return {width, static_cast<int>(static_cast<float>(width) / aspect)};
}

#if defined(_WIN32) // ---- Windows

static uint64_t PhysicalMemoryMB() noexcept {
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status)) return status.ullTotalPhys / (1024ull * 1024ull);
    return FallbackMemoryMB;
}

static bool IsZoomedWindow(sf::WindowHandle handle) {
    return IsZoomed(static_cast<HWND>(handle)) != 0;
}

// SFML creates its window already visible, so it is cloaked (kept off screen by the
// compositor) from inside its creation, maximized, and only then revealed
static void SetDwmFlag(HWND window, DWORD attribute, BOOL value) {
    using SetAttributeFn = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);

    static const HMODULE library = LoadLibraryW(L"dwmapi.dll");
    static const auto setAttribute = library
        ? reinterpret_cast<SetAttributeFn>(reinterpret_cast<void*>(GetProcAddress(library, "DwmSetWindowAttribute")))
        : nullptr;

    if (setAttribute) setAttribute(window, attribute, &value, sizeof value);
}

static constexpr DWORD DwmTransitionsDisabled = 3; // DWMWA_TRANSITIONS_FORCEDISABLED
static constexpr DWORD DwmCloak = 13;              // DWMWA_CLOAK

static LRESULT CALLBACK CloakNewWindow(int code, WPARAM wParam, LPARAM lParam) {
    if (code == HCBT_CREATEWND) {
        const CREATESTRUCTW* info = reinterpret_cast<const CBT_CREATEWNDW*>(lParam)->lpcs;

        // only the game window, not the hidden helpers SFML makes for OpenGL
        if (!info->hwndParent && (info->style & WS_VISIBLE)) SetDwmFlag(reinterpret_cast<HWND>(wParam), DwmCloak, TRUE);
    }

    return CallNextHookEx(nullptr, code, wParam, lParam);
}

static void CreateMaximized(sf::RenderWindow& window, sf::VideoMode mode, const char* title, std::uint32_t style, std::optional<sf::WindowHandle>&) {
    const HHOOK hook = SetWindowsHookExW(WH_CBT, CloakNewWindow, nullptr, GetCurrentThreadId());

    window.create(mode, title, style, sf::State::Windowed);

    if (hook) UnhookWindowsHookEx(hook);

    const auto handle = static_cast<HWND>(window.getNativeHandle());

    SetDwmFlag(handle, DwmTransitionsDisabled, TRUE);
    ShowWindow(handle, SW_MAXIMIZE);

    window.clear();
    window.display();

    SetDwmFlag(handle, DwmCloak, FALSE);
    SetDwmFlag(handle, DwmTransitionsDisabled, FALSE);
}

static WNDPROC s_PreviousProc = nullptr;
static float s_MinAspect = 0.f;
static DragSize s_DragStart{};

// WM_SIZING proposes the window's rectangle for every step of a drag, before it is applied
static void ConstrainDrag(HWND window, WPARAM edge, RECT& rect) {
    RECT outer, client;
    if (!GetWindowRect(window, &outer) || !GetClientRect(window, &client)) return;

    const int frameWidth = (outer.right - outer.left) - client.right;
    const int frameHeight = (outer.bottom - outer.top) - client.bottom;

    const DragSize size{rect.right - rect.left - frameWidth, rect.bottom - rect.top - frameHeight};

    const bool side = edge == WMSZ_LEFT || edge == WMSZ_RIGHT;
    const bool vertical = edge == WMSZ_TOP || edge == WMSZ_BOTTOM;
    const bool widthLeads = side || (!vertical && WidthLeads(size, s_DragStart, s_MinAspect));

    const DragSize fitted = FitMinAspect(size, s_MinAspect, widthLeads, GetSystemMetrics(SM_CXSCREEN));

    // the edge opposite the dragged one stays where it is
    if (edge == WMSZ_LEFT || edge == WMSZ_TOPLEFT || edge == WMSZ_BOTTOMLEFT) rect.left = rect.right - fitted.Width - frameWidth;
    else rect.right = rect.left + fitted.Width + frameWidth;

    if (edge == WMSZ_TOP || edge == WMSZ_TOPLEFT || edge == WMSZ_TOPRIGHT) rect.top = rect.bottom - fitted.Height - frameHeight;
    else rect.bottom = rect.top + fitted.Height + frameHeight;
}

static constexpr UINT_PTR RedrawTimer = 0x43485353;

static void RedrawClient(HWND window) {
    RECT client;
    if (GetClientRect(window, &client)) RedrawAt(static_cast<unsigned int>(client.right), static_cast<unsigned int>(client.bottom));
}

static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    static bool dragging = false;

    if (message == WM_ENTERSIZEMOVE) {
        RECT client;
        if (GetClientRect(window, &client)) s_DragStart = {client.right, client.bottom};

        // Windows runs its own loop until the drag ends, the timer draws while the mouse rests
        dragging = true;
        SetTimer(window, RedrawTimer, 16, nullptr);
    } else if (message == WM_EXITSIZEMOVE) {
        dragging = false;
        KillTimer(window, RedrawTimer);
    } else if (message == WM_TIMER && wParam == RedrawTimer) {
        RedrawClient(window);
        return 0;
    } else if (message == WM_SIZING && s_MinAspect > 0.f) {
        ConstrainDrag(window, wParam, *reinterpret_cast<RECT*>(lParam));
        return TRUE;
    }

    const LRESULT result = CallWindowProcW(s_PreviousProc, window, message, wParam, lParam);

    if (message == WM_SIZE && dragging) RedrawClient(window);

    return result;
}

// placed in front of SFML's own procedure, which still gets everything else
static void HookWindow(HWND window) {
    if (!s_PreviousProc) {
        s_PreviousProc = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&WindowProc)));
    }
}

static void KeepMinAspect(sf::WindowHandle handle, float aspect) {
    s_MinAspect = aspect;
    HookWindow(static_cast<HWND>(handle));
}

static void KeepDrawing(sf::WindowHandle handle) {
    HookWindow(static_cast<HWND>(handle));
}

static void UseDarkTitleBar(sf::WindowHandle handle) {
    const auto window = static_cast<HWND>(handle);

    // DWMWA_USE_IMMERSIVE_DARK_MODE, numbered 19 before Windows 10 20H1
    SetDwmFlag(window, 20, TRUE);
    SetDwmFlag(window, 19, TRUE);
    SetWindowPos(window, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

static bool PollCloseRequest(sf::WindowHandle) {
    return false;
}

static void DestroyOwnedWindow(sf::WindowHandle) {}

#elif defined(__APPLE__) // ---- macOS

static uint64_t PhysicalMemoryMB() noexcept {
    uint64_t bytes = 0;
    std::size_t size = sizeof(bytes);
    if (sysctlbyname("hw.memsize", &bytes, &size, nullptr, 0) == 0) return bytes / (1024ull * 1024ull);
    return FallbackMemoryMB;
}

// the Objective-C runtime is used directly, so this stays a C++ file, and it is
// looked up at runtime, so there is no link dependency
template <typename Function>
static Function Runtime(const char* name) {
    return reinterpret_cast<Function>(dlsym(RTLD_DEFAULT, name));
}

static SEL Selector(const char* name) {
    static const auto registerName = Runtime<decltype(&sel_registerName)>("sel_registerName");

    return registerName(name);
}

template <typename Result, typename... Args>
static Result Send(id target, const char* selector, Args... args) {
    static const auto send = Runtime<void*>("objc_msgSend");

    return reinterpret_cast<Result(*)(id, SEL, Args...)>(send)(target, Selector(selector), args...);
}

static bool IsZoomedWindow(sf::WindowHandle handle) {
    return Send<BOOL>(reinterpret_cast<id>(handle), "isZoomed");
}

// zoom: toggles, so a window that is already zoomed is left alone
static void Zoom(id window) {
    if (!Send<BOOL>(window, "isZoomed")) Send<void>(window, "zoom:", static_cast<id>(nullptr));
}

using OrderFrontFn = void (*)(id, SEL, id);
static OrderFrontFn s_OrderFront = nullptr;

// zooming a window that is not on screen yet has nothing to animate
static void ZoomThenOrderFront(id window, SEL selector, id sender) {
    Zoom(window);
    s_OrderFront(window, selector, sender);
}

static void CreateMaximized(sf::RenderWindow& window, sf::VideoMode mode, const char* title, std::uint32_t style, std::optional<sf::WindowHandle>&) {
    // SFML shows its window inside create(), this steps in just before that
    static const auto getClass = Runtime<decltype(&objc_getClass)>("objc_getClass");
    static const auto getMethod = Runtime<decltype(&class_getInstanceMethod)>("class_getInstanceMethod");
    static const auto setImplementation = Runtime<decltype(&method_setImplementation)>("method_setImplementation");

    const Method method = getMethod(getClass("NSWindow"), Selector("makeKeyAndOrderFront:"));

    if (method) {
        s_OrderFront = reinterpret_cast<OrderFrontFn>(setImplementation(method, reinterpret_cast<IMP>(&ZoomThenOrderFront)));
    }

    window.create(mode, title, style, sf::State::Windowed);

    if (method) setImplementation(method, reinterpret_cast<IMP>(s_OrderFront));

    Zoom(reinterpret_cast<id>(window.getNativeHandle()));
}

// calls a method that takes or returns a struct, which objc_msgSend can't do on every Mac
template <typename Result, typename... Args>
static Result SendStruct(id target, const char* selector, Args... args) {
    static const auto getClass = Runtime<decltype(&object_getClass)>("object_getClass");
    static const auto getImplementation = Runtime<decltype(&class_getMethodImplementation)>("class_getMethodImplementation");

    const SEL name = Selector(selector);

    return reinterpret_cast<Result(*)(id, SEL, Args...)>(getImplementation(getClass(target), name))(target, name, args...);
}

static float s_MinAspect = 0.f;
static CGRect s_DragStart{};

static void StartDrag(id, SEL, id notification) {
    s_DragStart = SendStruct<CGRect>(Send<id>(notification, "object"), "frame");
}

// AppKit asks this for every step of a drag, and itself keeps the opposite edge in place
static CGSize ConstrainDrag(id, SEL, id window, CGSize proposed) {
    // the sizes here include the title bar, the aspect doesn't
    const CGRect chrome = SendStruct<CGRect>(window, "frameRectForContentRect:", CGRect{});

    const auto content = [&chrome](CGSize frame) {
        return DragSize{static_cast<int>(frame.width - chrome.size.width), static_cast<int>(frame.height - chrome.size.height)};
        };

    const DragSize size = content(proposed);
    const CGRect screen = SendStruct<CGRect>(Send<id>(window, "screen"), "visibleFrame");

    const DragSize fitted = FitMinAspect(
        size, s_MinAspect, WidthLeads(size, content(s_DragStart.size), s_MinAspect), static_cast<int>(screen.size.width)
    );

    return CGSize{fitted.Width + chrome.size.width, fitted.Height + chrome.size.height};
}

static void KeepMinAspect(sf::WindowHandle handle, float aspect) {
    static const auto getClass = Runtime<decltype(&object_getClass)>("object_getClass");
    static const auto addMethod = Runtime<decltype(&class_addMethod)>("class_addMethod");

    s_MinAspect = aspect;

    const id window = reinterpret_cast<id>(handle);
    const id delegate = Send<id>(window, "delegate");

    if (!delegate) return;

    // SFML's delegate doesn't implement these two, so they are added to it
    addMethod(getClass(delegate), Selector("windowWillStartLiveResize:"), reinterpret_cast<IMP>(&StartDrag), "v@:@");
    addMethod(getClass(delegate), Selector("windowWillResize:toSize:"), reinterpret_cast<IMP>(&ConstrainDrag), "{CGSize=dd}@:@{CGSize=dd}");

    // AppKit looks at what a delegate implements when it is set
    Send<void>(window, "setDelegate:", static_cast<id>(nullptr));
    Send<void>(window, "setDelegate:", delegate);
}

static id s_Window = nullptr;

static void OnRedrawTimer(CFRunLoopTimerRef, void*) {
    if (!s_Redraw || !Send<BOOL>(s_Window, "inLiveResize")) return;

    const CGRect view = SendStruct<CGRect>(Send<id>(s_Window, "contentView"), "frame");

    RedrawAt(static_cast<unsigned int>(view.size.width), static_cast<unsigned int>(view.size.height));
}

// a timer in the common modes keeps firing while AppKit tracks a drag
static void KeepDrawing(sf::WindowHandle handle) {
    static const auto create = Runtime<decltype(&CFRunLoopTimerCreate)>("CFRunLoopTimerCreate");
    static const auto add = Runtime<decltype(&CFRunLoopAddTimer)>("CFRunLoopAddTimer");
    static const auto mainLoop = Runtime<decltype(&CFRunLoopGetMain)>("CFRunLoopGetMain");
    static const auto now = Runtime<decltype(&CFAbsoluteTimeGetCurrent)>("CFAbsoluteTimeGetCurrent");
    static const auto commonModes = Runtime<const CFStringRef*>("kCFRunLoopCommonModes");

    static bool started = false;

    s_Window = reinterpret_cast<id>(handle);

    if (started) return;
    started = true;

    add(mainLoop(), create(nullptr, now(), 1.0 / 60.0, 0, 0, &OnRedrawTimer, nullptr), *commonModes);
}

static void UseDarkTitleBar(sf::WindowHandle handle) {
    static const auto getClass = Runtime<decltype(&objc_getClass)>("objc_getClass");

    const id name = Send<id>(reinterpret_cast<id>(getClass("NSString")), "stringWithUTF8String:", "NSAppearanceNameDarkAqua");
    const id appearance = Send<id>(reinterpret_cast<id>(getClass("NSAppearance")), "appearanceNamed:", name);

    Send<void>(reinterpret_cast<id>(handle), "setAppearance:", appearance);
}

static bool PollCloseRequest(sf::WindowHandle) {
    return false;
}

static void DestroyOwnedWindow(sf::WindowHandle) {}

#else // ---- Linux and others

static uint64_t PhysicalMemoryMB() noexcept {
    const long pages = sysconf(_SC_PHYS_PAGES);
    const long pageSize = sysconf(_SC_PAGE_SIZE);
    if (pages > 0 && pageSize > 0) {
        return static_cast<uint64_t>(pages) * static_cast<uint64_t>(pageSize) / (1024ull * 1024ull);
    }
    return FallbackMemoryMB;
}

#if defined(CHESS_X11_WINDOWS)
// loaded at runtime, so there is no link dependency
class X11 final {
private:
    Display* m_Display{nullptr};

    decltype(&XOpenDisplay) m_Open{nullptr};
    decltype(&XInternAtom) m_InternAtom{nullptr};
    decltype(&XGetWindowProperty) m_GetProperty{nullptr};
    decltype(&XSendEvent) m_SendEvent{nullptr};
    decltype(&XDefaultRootWindow) m_RootWindow{nullptr};
    decltype(&XDefaultScreen) m_DefaultScreen{nullptr};
    decltype(&XDisplayWidth) m_DisplayWidth{nullptr};
    decltype(&XDisplayHeight) m_DisplayHeight{nullptr};
    decltype(&XBlackPixel) m_BlackPixel{nullptr};
    decltype(&XCreateSimpleWindow) m_CreateWindow{nullptr};
    decltype(&XDestroyWindow) m_DestroyWindow{nullptr};
    decltype(&XChangeProperty) m_ChangeProperty{nullptr};
    decltype(&XStoreName) m_StoreName{nullptr};
    decltype(&XSetClassHint) m_SetClassHint{nullptr};
    decltype(&XSetWMNormalHints) m_SetNormalHints{nullptr};
    decltype(&XGetWMNormalHints) m_GetNormalHints{nullptr};
    decltype(&XSync) m_Sync{nullptr};
    decltype(&XCheckTypedWindowEvent) m_CheckEvent{nullptr};
    decltype(&XFree) m_Free{nullptr};

    X11() {
        void* lib = dlopen("libX11.so.6", RTLD_LAZY);

        if (!lib) return;

        bool complete = true;

        const auto load = [lib, &complete](auto& function, const char* name) {
            function = reinterpret_cast<std::remove_reference_t<decltype(function)>>(dlsym(lib, name));
            complete = complete && function;
            };

        load(m_Open, "XOpenDisplay");
        load(m_InternAtom, "XInternAtom");
        load(m_GetProperty, "XGetWindowProperty");
        load(m_SendEvent, "XSendEvent");
        load(m_RootWindow, "XDefaultRootWindow");
        load(m_DefaultScreen, "XDefaultScreen");
        load(m_DisplayWidth, "XDisplayWidth");
        load(m_DisplayHeight, "XDisplayHeight");
        load(m_BlackPixel, "XBlackPixel");
        load(m_CreateWindow, "XCreateSimpleWindow");
        load(m_DestroyWindow, "XDestroyWindow");
        load(m_ChangeProperty, "XChangeProperty");
        load(m_StoreName, "XStoreName");
        load(m_SetClassHint, "XSetClassHint");
        load(m_SetNormalHints, "XSetWMNormalHints");
        load(m_GetNormalHints, "XGetWMNormalHints");
        load(m_Sync, "XSync");
        load(m_CheckEvent, "XCheckTypedWindowEvent");
        load(m_Free, "XFree");

        if (complete) m_Display = m_Open(nullptr);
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

    // a window manager reads the state when a window is first mapped, so it is set
    // here, on a window that SFML has not been given yet
    [[nodiscard]]
    std::optional<Window> CreateMaximized(sf::Vector2u size, const char* title) const {
        if (!m_Display) return std::nullopt;

        const int screen = m_DefaultScreen(m_Display);
        const unsigned long black = m_BlackPixel(m_Display, screen);

        // centred, this is where it goes when unmaximized
        const int x = (m_DisplayWidth(m_Display, screen) - static_cast<int>(size.x)) / 2;
        const int y = (m_DisplayHeight(m_Display, screen) - static_cast<int>(size.y)) / 2;

        const Window window = m_CreateWindow(m_Display, m_RootWindow(m_Display), x, y, size.x, size.y, 0, black, black);

        const Atom states[] = {
            m_InternAtom(m_Display, "_NET_WM_STATE_MAXIMIZED_HORZ", False),
            m_InternAtom(m_Display, "_NET_WM_STATE_MAXIMIZED_VERT", False),
        };
        m_ChangeProperty(m_Display, window, m_InternAtom(m_Display, "_NET_WM_STATE", False), XA_ATOM, 32,
            PropModeReplace, reinterpret_cast<const unsigned char*>(states), 2);

        // SFML leaves the naming of a window it did not create to us
        m_StoreName(m_Display, window, title);
        m_ChangeProperty(m_Display, window, m_InternAtom(m_Display, "_NET_WM_NAME", False), m_InternAtom(m_Display, "UTF8_STRING", False),
            8, PropModeReplace, reinterpret_cast<const unsigned char*>(title), static_cast<int>(std::strlen(title)));

        XClassHint classHint{const_cast<char*>(title), const_cast<char*>(title)};
        m_SetClassHint(m_Display, window, &classHint);

        XSizeHints sizeHints{};
        sizeHints.flags = PPosition | PSize;
        m_SetNormalHints(m_Display, window, &sizeHints);

        // must exist on the server before SFML's own connection uses it
        m_Sync(m_Display, False);

        return window;
    }

    // the window manager enforces this itself while dragging, and picks the edges that move
    void KeepMinAspect(Window window, float aspect) const {
        if (!m_Display) return;

        XSizeHints hints{};
        long supplied = 0;

        // added to the size limits SFML has set
        if (!m_GetNormalHints(m_Display, window, &hints, &supplied)) hints = {};

        hints.flags |= PAspect;
        hints.min_aspect = {static_cast<int>(std::lround(aspect * 1000.f)), 1000};
        hints.max_aspect = {1000, 1}; // effectively none

        m_SetNormalHints(m_Display, window, &hints);
        m_Sync(m_Display, False);
    }

    // read by GTK based window managers, others keep their own decoration
    void UseDarkTitleBar(Window window) const {
        if (!m_Display) return;

        m_ChangeProperty(m_Display, window, m_InternAtom(m_Display, "_GTK_THEME_VARIANT", False), m_InternAtom(m_Display, "UTF8_STRING", False),
            8, PropModeReplace, reinterpret_cast<const unsigned char*>("dark"), 4);
        m_Sync(m_Display, False);
    }

    // messages sent straight to a window go to the connection that created it, so
    // for our own window the close request arrives here and not in SFML's events
    [[nodiscard]]
    bool PollCloseRequest(Window window) const {
        if (!m_Display) return false;

        const Atom protocols = m_InternAtom(m_Display, "WM_PROTOCOLS", False);
        const Atom deleteWindow = m_InternAtom(m_Display, "WM_DELETE_WINDOW", False);
        const Atom ping = m_InternAtom(m_Display, "_NET_WM_PING", False);

        bool close = false;
        XEvent event;

        while (m_CheckEvent(m_Display, window, ClientMessage, &event)) {
            if (event.xclient.message_type != protocols) continue;

            const Atom protocol = static_cast<Atom>(event.xclient.data.l[0]);

            if (protocol == deleteWindow) close = true;

            // unanswered, the window manager would call the game unresponsive
            else if (protocol == ping) {
                event.xclient.window = m_RootWindow(m_Display);
                m_SendEvent(m_Display, event.xclient.window, False, SubstructureNotifyMask | SubstructureRedirectMask, &event);
            }
        }

        m_Sync(m_Display, False);

        return close;
    }

    void Destroy(Window window) const {
        if (!m_Display) return;

        m_DestroyWindow(m_Display, window);
        m_Sync(m_Display, False);
    }
};

static bool IsZoomedWindow(sf::WindowHandle handle) {
    return X11::Get().IsMaximized(static_cast<Window>(handle));
}

static void CreateMaximized(sf::RenderWindow& window, sf::VideoMode mode, const char* title, std::uint32_t style, std::optional<sf::WindowHandle>& owned) {
    if (const std::optional<Window> native = X11::Get().CreateMaximized(mode.size, title)) {
        owned = static_cast<sf::WindowHandle>(*native);
        window.create(*owned);
    } else {
        window.create(mode, title, style, sf::State::Windowed);
    }
}

static void KeepMinAspect(sf::WindowHandle handle, float aspect) {
    X11::Get().KeepMinAspect(static_cast<Window>(handle), aspect);
}

static void UseDarkTitleBar(sf::WindowHandle handle) {
    X11::Get().UseDarkTitleBar(static_cast<Window>(handle));
}

// the main loop keeps running during a drag here
static void KeepDrawing(sf::WindowHandle) {}

static bool PollCloseRequest(sf::WindowHandle handle) {
    return X11::Get().PollCloseRequest(static_cast<Window>(handle));
}

static void DestroyOwnedWindow(sf::WindowHandle handle) {
    X11::Get().Destroy(static_cast<Window>(handle));
}
#else
static bool IsZoomedWindow(sf::WindowHandle) {
    return false;
}

static void CreateMaximized(sf::RenderWindow& window, sf::VideoMode mode, const char* title, std::uint32_t style, std::optional<sf::WindowHandle>&) {
    window.create(mode, title, style, sf::State::Windowed);
}

static void KeepMinAspect(sf::WindowHandle, float) {}

static void UseDarkTitleBar(sf::WindowHandle) {}

static void KeepDrawing(sf::WindowHandle) {}

static bool PollCloseRequest(sf::WindowHandle) {
    return false;
}

static void DestroyOwnedWindow(sf::WindowHandle) {}
#endif

#endif

#pragma region Shared

unsigned int Platform::TotalThreads() noexcept {
    return std::max(1u, std::thread::hardware_concurrency());
}

unsigned int Platform::MaxHashMB() noexcept {
    return static_cast<unsigned int>(std::clamp<uint64_t>(PhysicalMemoryMB() / 2, 16, Tables::Limits::HashMaxMB));
}

Platform::NativeWindow::~NativeWindow() {
    Destroy();
}

void Platform::NativeWindow::Create(sf::RenderWindow& window, sf::VideoMode mode, const char* title, std::uint32_t style, bool maximized) {
    if (maximized && (style & sf::Style::Resize)) {
        CreateMaximized(window, mode, title, style, m_Owned);
    } else {
        window.create(mode, title, style, sf::State::Windowed);
    }

    UseDarkTitleBar(window.getNativeHandle());
}

bool Platform::NativeWindow::IsMaximized(const sf::RenderWindow& window) const {
    return IsZoomedWindow(window.getNativeHandle());
}

void Platform::NativeWindow::SetMinAspect(sf::RenderWindow& window, float aspect) {
    KeepMinAspect(window.getNativeHandle(), aspect);
}

void Platform::NativeWindow::SetRedraw(sf::RenderWindow& window, std::function<void(sf::Vector2u)> redraw) {
    s_Redraw = std::move(redraw);
    KeepDrawing(window.getNativeHandle());
}

bool Platform::NativeWindow::PollCloseRequest() {
    return m_Owned && ::PollCloseRequest(*m_Owned);
}

void Platform::NativeWindow::Destroy() {
    s_Redraw = nullptr;

    if (m_Owned) DestroyOwnedWindow(*m_Owned);
    m_Owned.reset();
}

#pragma endregion

bool Platform::LowPower() noexcept {
    return false;
}

std::filesystem::path Platform::DataPath(std::string_view name) {
    return std::filesystem::path(name);
}

std::filesystem::path Platform::AssetPath(std::string_view name) {
    return std::filesystem::path("Resources") / name;
}

std::vector<std::string> Platform::ListAssets(std::string_view directory) {
    std::vector<std::string> names;
    std::error_code error;

    for (const auto& item : std::filesystem::directory_iterator(AssetPath(directory), error)) {
        if (item.is_regular_file()) names.push_back(item.path().filename().string());
    }

    std::sort(names.begin(), names.end());

    return names;
}

std::string Platform::ClipboardText() {
    const auto text = sf::Clipboard::getString().toUtf8();

    return std::string(text.begin(), text.end());
}

void Platform::SetClipboardText(std::string_view text) {
    sf::Clipboard::setString(sf::String::fromUtf8(text.begin(), text.end()));
}

// desktops have no share sheet, the clipboard is how text leaves the app
void Platform::ShareText(std::string_view text) {
    SetClipboardText(text);
}
