#include "SFML/Graphics.hpp"
#include "SFML/Main.hpp"

#include "GUI/Android/MobileApp.hpp"
#include "GUI/Android/System.hpp"

int main() {
    sf::RenderWindow window(Android::WindowMode(), "Chess++");
    window.setFramerateLimit(60);

    // the splash screen's color, so nothing flashes while the app loads
    window.clear(UI::Palette().Window);
    window.display();

    MobileApp app;
    app.SetScreen(window.getSize());

    if (!app.Load()) return 1;

    bool visible = true, pointer = false;
    bool deferred = false;
    sf::Clock clock;

    while (window.isOpen()) {
        while (const std::optional<sf::Event> event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                app.Pause();
                window.close();
            } else if (event->is<sf::Event::FocusLost>()) {
                app.Pause();
                visible = false;
                (void)window.setActive(false);
            } else if (event->is<sf::Event::FocusGained>()) {
                visible = true;
                (void)window.setActive(true);
                app.Resume();
            } else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                window.setView(sf::View(sf::FloatRect({0.f, 0.f}, sf::Vector2f(resized->size))));
                app.SetScreen(resized->size);
            } else if (const auto* began = event->getIf<sf::Event::TouchBegan>()) {
                if (began->finger == 0) app.TouchDown(began->position);
            } else if (const auto* moved = event->getIf<sf::Event::TouchMoved>()) {
                if (moved->finger == 0) app.TouchMove(moved->position);
            } else if (const auto* ended = event->getIf<sf::Event::TouchEnded>()) {
                if (ended->finger == 0) app.TouchUp(ended->position);
            } else if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                // a mouse stands in for the finger in the desktop preview
                if (pressed->button == sf::Mouse::Button::Left) {
                    pointer = true;
                    app.TouchDown(pressed->position);
                }
            } else if (const auto* dragged = event->getIf<sf::Event::MouseMoved>()) {
                if (pointer) app.TouchMove(dragged->position);
            } else if (const auto* released = event->getIf<sf::Event::MouseButtonReleased>()) {
                if (pointer && released->button == sf::Mouse::Button::Left) {
                    pointer = false;
                    app.TouchUp(released->position);
                }
            } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                // the back button arrives as Escape
                if (key->code == sf::Keyboard::Key::Escape && !app.Back()) {
                    app.Pause();
                    window.close();
                }
            } else if (const auto* typed = event->getIf<sf::Event::TextEntered>()) {
                Android::Typed(typed->unicode);
            }
        }

        const float delta = std::min(clock.restart().asSeconds(), 0.1f);

        // nothing to draw on in the background
        if (!visible || !window.isOpen()) {
            if (window.isOpen()) app.Background(delta);
            sf::sleep(sf::milliseconds(50));
            continue;
        }

        app.Update(delta);
        app.Render(window);
        window.display();

        // loaded once something is on screen
        if (!deferred) {
            app.LoadDeferred();
            deferred = true;
        }
    }

    return 0;
}
