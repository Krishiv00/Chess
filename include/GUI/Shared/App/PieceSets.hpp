#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "SFML/Graphics.hpp"

class PieceSets final {
public:
    struct Entry {
        std::string Id;
        std::string Name;
        std::filesystem::path Path;
    };

private:
    std::vector<Entry> m_Entries;
    mutable std::vector<std::optional<sf::Texture>> m_Previews;
    mutable std::vector<bool> m_PreviewTried;

public:
    void Scan();

    [[nodiscard]]
    inline std::size_t Count() const noexcept {
        return m_Entries.size();
    }

    [[nodiscard]]
    inline const Entry& At(std::size_t index) const {
        return m_Entries[index];
    }

    [[nodiscard]]
    std::size_t IndexOf(const std::string& id) const;

    [[nodiscard]]
    const sf::Texture* Preview(std::size_t index) const;
};
