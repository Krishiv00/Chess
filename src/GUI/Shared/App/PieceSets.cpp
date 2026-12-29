#include "GUI/Shared/App/PieceSets.hpp"

#include <algorithm>
#include <cctype>

#include "GUI/Shared/Platform.hpp"

// "neo-wood" -> "Neo Wood"
static std::string DisplayName(const std::string& id) {
    std::string name = id;
    bool wordStart = true;

    for (char& c : name) {
        if (c == '-' || c == '_') c = ' ';

        if (wordStart && std::isalpha(static_cast<unsigned char>(c))) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));

        wordStart = c == ' ';
    }

    return name;
}

void PieceSets::Scan() {
    m_Entries.clear();

    for (const std::string& file : Platform::ListAssets("Textures/Pieces")) {
        const std::filesystem::path path(file);

        std::string extension = path.extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(),
            [](unsigned char c) -> int {
                return std::tolower(c);
            }
        );

        if (extension != ".png") continue;

        const std::string id = path.stem().string();
        m_Entries.push_back({id, DisplayName(id), Platform::AssetPath("Textures/Pieces/" + file)});
    }

    std::sort(m_Entries.begin(), m_Entries.end(),
        [](const Entry& a, const Entry& b) -> bool {
            return a.Id < b.Id;
        }
    );

    m_Previews.assign(m_Entries.size(), std::nullopt);
    m_PreviewTried.assign(m_Entries.size(), false);
}

std::size_t PieceSets::IndexOf(const std::string& id) const {
    for (std::size_t i = 0; i < m_Entries.size(); ++i) {
        if (m_Entries[i].Id == id) return i;
    }

    return 0;
}

const sf::Texture* PieceSets::Preview(std::size_t index) const {
    if (index >= m_Entries.size()) return nullptr;

    if (!m_PreviewTried[index]) {
        m_PreviewTried[index] = true;

        sf::Image image;

        if (image.loadFromFile(m_Entries[index].Path)) {
            const unsigned int cellWidth = image.getSize().x / 6;
            const unsigned int cellHeight = image.getSize().y / 2;

            // the knights sit in the third column, white on top
            constexpr unsigned int KnightColumn = 2;

            sf::Image preview(sf::Vector2u(cellWidth * 2, cellHeight), sf::Color::Transparent);

            (void)preview.copy(image, {0, 0}, sf::IntRect({static_cast<int>(cellWidth * KnightColumn), 0}, {static_cast<int>(cellWidth), static_cast<int>(cellHeight)}));
            (void)preview.copy(image, {cellWidth, 0}, sf::IntRect({static_cast<int>(cellWidth * KnightColumn), static_cast<int>(cellHeight)}, {static_cast<int>(cellWidth), static_cast<int>(cellHeight)}));

            sf::Texture texture;

            if (texture.loadFromImage(preview)) {
                texture.setSmooth(true);
                (void)texture.generateMipmap();

                m_Previews[index] = std::move(texture);
            }
        }
    }

    return m_Previews[index] ? &*m_Previews[index] : nullptr;
}
