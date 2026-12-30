#pragma once

#include <filesystem>
#include <iostream>
#include <utility>
#include <optional>

#include "SFML/Audio.hpp"

enum class Sfx {
    Capture,
    Check,
    GameEnd,
    Promotion,
    Notify,
    MoveSelf,
    MoveOpponent,
    SpecialMove,
    Illegal,
    GameStart,
    TimeLow,
    Count,

    // reuses

    Invalid = Illegal,
    Castle = SpecialMove,
    Undo = MoveSelf,
    PromotionMenu = Notify,
    Copy = Notify,
    TakebackRequest = Notify,
    DrawOffer = Notify,
    RematchOffer = Notify
};

class SfxPlayer final {
private:
    std::optional<sf::Sound> m_Sounds[static_cast<std::size_t>(Sfx::Count)];
    sf::SoundBuffer m_Buffers[static_cast<std::size_t>(Sfx::Count)];

    bool m_Enabled{true};
    bool m_Muted{false}; // in the background, whatever the setting says
    float m_Volume{100.f};

public:
    // a sound that fails to load stays silent, the rest still play
    inline void Load(const std::filesystem::path& directory) {
        constexpr std::pair<Sfx, const char*> Files[] = {
            {Sfx::Capture, "Capture.wav"}, {Sfx::Check, "Check.wav"}, {Sfx::GameEnd, "Game End.wav"},
            {Sfx::MoveSelf, "Move Self.wav"}, {Sfx::MoveOpponent, "Move Opp.wav"}, {Sfx::Promotion, "Promotion.wav"},
            {Sfx::Notify, "Notify.wav"}, {Sfx::Illegal, "Illegal.wav"}, {Sfx::SpecialMove, "Special Move.wav"}, {Sfx::GameStart, "Game Start.wav"},
            {Sfx::TimeLow, "Time Low.wav"}
        };

        for (const auto& [sfx, file] : Files) {
            const std::size_t index = static_cast<std::size_t>(sfx);

            if (!m_Buffers[index].loadFromFile(directory / file)) [[unlikely]] {
                std::cerr << "Failed to load sound " << file << std::endl;
                continue;
            }

            m_Sounds[index].emplace(m_Buffers[index]);
        }
    }

    inline void SetEnabled(bool enabled) noexcept {
        m_Enabled = enabled;
    }

    inline void SetVolume(float volume) noexcept {
        m_Volume = volume;
    }

    inline void SetMuted(bool muted) noexcept {
        m_Muted = muted;

        if (!muted) return;

        for (std::optional<sf::Sound>& sound : m_Sounds) {
            if (sound) sound->stop();
        }
    }

    inline void Play(Sfx sfx) {
        if (!m_Enabled || m_Muted) return;

        if (std::optional<sf::Sound>& sound = m_Sounds[static_cast<std::size_t>(sfx)]) [[likely]] {
            sound->setVolume(m_Volume);
            sound->play();
        }
    }
};
