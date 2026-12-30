#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "SFML/Graphics/Color.hpp"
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

    // how the app draws a field, so the phone's box can look the same, in pixels
    struct TextStyle {
        int TextSize{0}, PadX{0}, PadY{0}, Radius{0}, Stroke{0};
        sf::Color Fill, Border, Text, Hint;
    };

    // the phone's own text box, one at a time
    void OpenTextBox(sf::IntRect area, std::string_view text, std::string_view hint, bool multiline, int maxLength, const TextStyle& style);
    // true once it is on screen and in place
    [[nodiscard]]
    bool TextBoxShown();
    void MoveTextBox(sf::IntRect area);
    // empty once the player has closed it
    [[nodiscard]]
    std::optional<std::string> TextBoxText();
    void CloseTextBox();

    // lets searches from the local network reach a hosted game
    void SetLanVisible(bool visible);

    // the whole screen on a phone, a phone-shaped window in the preview
    [[nodiscard]]
    sf::VideoMode WindowMode();
    // keys reach the text box by themselves on a phone, the preview passes them on
    void Typed(char32_t unicode);
}
