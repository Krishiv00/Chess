#pragma once

#include <cstdint>
#include <functional>
#include <optional>

#include "SFML/Graphics.hpp"

// everything that differs between operating systems, implemented in Platform.cpp
namespace Platform {
    [[nodiscard]]
    unsigned int TotalThreads() noexcept;

    [[nodiscard]]
    unsigned int MaxHashMB() noexcept;

    // what SFML can't do with a window itself, one per sf::RenderWindow and declared
    // before it, so that it outlives it
    class NativeWindow final {
    private:
        std::optional<sf::WindowHandle> m_Owned; // set when the window is ours to destroy

    public:
        NativeWindow() = default;
        ~NativeWindow();

        NativeWindow(const NativeWindow&) = delete;
        NativeWindow& operator=(const NativeWindow&) = delete;

        void Create(sf::RenderWindow& window, sf::VideoMode mode, const char* title, std::uint32_t style, bool maximized);

        [[nodiscard]]
        bool IsMaximized(const sf::RenderWindow& window) const;

        // holds width / height at or above this while the user drags, where the system can.
        // call after the window's size limits are set
        void SetMinAspect(sf::RenderWindow& window, float aspect);

        // called to draw a frame while a drag holds up the main loop
        void SetRedraw(sf::RenderWindow& window, std::function<void(sf::Vector2u)> redraw);

        // a close request that doesn't arrive as an SFML event
        [[nodiscard]]
        bool PollCloseRequest();

        // call after the sf::RenderWindow has been closed
        void Destroy();
    };
}
