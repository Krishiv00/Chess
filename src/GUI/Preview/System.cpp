// stands in for the phone in "make preview": fixed bars, and typing goes straight in
#include <optional>
#include <string>

#include "GUI/Android/System.hpp"

#include "SFML/System/String.hpp"

namespace {
    std::optional<std::string> s_Text;
    bool s_Multiline = false;
}

Android::Insets Android::SafeInsets() {
    return {0, 32, 0, 24};
}

int Android::KeyboardHeight() {
    return 0;
}

void Android::OpenTextBox(sf::IntRect, std::string_view text, std::string_view, bool multiline, int, const TextStyle&) {
    s_Text = std::string(text);
    s_Multiline = multiline;
}

void Android::MoveTextBox(sf::IntRect) {}

// there is no box of its own here, the app keeps drawing its field
bool Android::TextBoxShown() {
    return false;
}

std::optional<std::string> Android::TextBoxText() {
    return s_Text;
}

void Android::CloseTextBox() {
    s_Text.reset();
}

void Android::SetLanVisible(bool) {}

sf::VideoMode Android::WindowMode() {
    const unsigned int height = sf::VideoMode::getDesktopMode().size.y;
    const unsigned int tall = height > 960 ? 860 : height * 9 / 10;

    return sf::VideoMode({tall * 400 / 860, tall});
}

void Android::Typed(char32_t unicode) {
    if (!s_Text) return;

    if (unicode == U'\b') {
        // a whole character, not one byte of it
        while (!s_Text->empty() && (static_cast<unsigned char>(s_Text->back()) & 0xC0) == 0x80) s_Text->pop_back();
        if (!s_Text->empty()) s_Text->pop_back();
    } else if (unicode == U'\r' && s_Multiline) {
        *s_Text += '\n';
    } else if (unicode >= 32 && unicode != 127) {
        const sf::String character(unicode);
        const auto bytes = character.toUtf8();
        s_Text->append(bytes.begin(), bytes.end());
    }
}
