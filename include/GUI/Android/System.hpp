#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "SFML/Graphics/Rect.hpp"
#include "SFML/Window/VideoMode.hpp"

// what only the Android frontend asks of the phone, all in screen pixels
namespace Android {
    // the parts of the screen under the status bar, camera hole and navigation bar
    struct Insets {
        int Left{0}, Top{0}, Right{0}, Bottom{0};
    };

    [[nodiscard]]
    Insets SafeInsets();

    // measured from the bottom of the screen, 0 while hidden
    [[nodiscard]]
    int KeyboardHeight();

    // the phone's own text box, one at a time
    void OpenTextBox(sf::IntRect area, std::string_view text, bool multiline, int maxLength);
    void MoveTextBox(sf::IntRect area);
    // empty once the player has closed it
    [[nodiscard]]
    std::optional<std::string> TextBoxText();
    void CloseTextBox();

    // the whole screen on a phone, a phone-shaped window in the preview
    [[nodiscard]]
    sf::VideoMode WindowMode();
    // keys reach the text box by themselves on a phone, the preview passes them on
    void Typed(char32_t unicode);
}
