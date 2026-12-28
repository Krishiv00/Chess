#pragma once

#include <filesystem>
#include <optional>

#include "SFML/Graphics.hpp"

#include "GUI/Application.hpp"
#include "GUI/Platform.hpp"

class Launcher final {
private:
    void onResized(sf::Vector2u size);
    void commitWindowState();
    void onEvent(const sf::Event& event);
    void applyCursor(bool force);
    void settleWindowSize();
    void closeWindow();
    void redrawAt(sf::Vector2u size);

    Platform::NativeWindow m_Native; // before the window
    mutable sf::RenderWindow m_Window;

    sf::Clock m_Clock;

    std::optional<sf::Cursor> m_Cursors[6];
    int m_CursorKind{-1};

    Application m_Application;

    sf::Vector2u m_RestoredSize;
    float m_StateTimer{0.f};
    bool m_AwaitingResize{false};

public:
    struct Config {
        unsigned int WindowSize; // default window height, width follows
        unsigned int Fps;
        const char* WindowTitle;
        unsigned int WindowStyle;
    };

    explicit Launcher(const Config& config);

    [[nodiscard]]
    bool LoadResources(const std::filesystem::path& root);

    void HandleEvents();
    void Update();
    void Render() const;

    [[nodiscard]]
    inline bool IsRunning() const noexcept {
        return m_Window.isOpen();
    }
};
