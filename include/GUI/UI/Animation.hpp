#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

#include "SFML/Graphics/Color.hpp"

#include "Chess/Chess.hpp"

namespace Utils {
    inline constexpr float Pi = std::numbers::pi_v<float>;
    inline constexpr float TwoPi = 2.f * Pi;

    [[nodiscard]]
    constexpr inline float Smooth(float t) noexcept {
        t = std::clamp(t, 0.f, 1.f);
        return t * t * (3.f - 2.f * t);
    }

    [[nodiscard]]
    constexpr inline float Smoother(float t) noexcept {
        t = std::clamp(t, 0.f, 1.f);
        return t * t * t * (t * (t * 6.f - 15.f) + 10.f);
    }

    [[nodiscard]]
    constexpr inline float EaseOut(float t) noexcept {
        t = 1.f - std::clamp(t, 0.f, 1.f);
        return 1.f - t * t;
    }

    [[nodiscard]]
    constexpr inline float Pop(float t, float amount) noexcept {
        constexpr float Peak = 0.2f;
        return 1.f + amount * (t < Peak ? Smooth(t / Peak) : 1.f - Smooth((t - Peak) / (1.f - Peak)));
    }

    class Stopwatch final {
    private:
        float m_Seconds{0.f};

    public:
        inline void Restart() noexcept {
            m_Seconds = 0.f;
        }

        inline void Update(float deltaTime) noexcept {
            m_Seconds += deltaTime;
        }

        [[nodiscard]]
        inline float Seconds() const noexcept {
            return m_Seconds;
        }

        [[nodiscard]]
        inline float Progress(float duration) const noexcept {
            return std::clamp(m_Seconds / duration, 0.f, 1.f);
        }

        [[nodiscard]]
        inline bool Finished(float duration) const noexcept {
            return m_Seconds >= duration;
        }
    };
}

struct PieceTransform {
    float Angle{0.f};
    float Scale{1.f};
    sf::Color Tint{255, 255, 255};

    [[nodiscard]]
    constexpr PieceTransform Then(const PieceTransform& other) const noexcept {
        return {Angle + other.Angle, Scale * other.Scale, Tint};
    }
};

struct SquareEffect {
    uint8_t Square{Chess::NullPos};
    Utils::Stopwatch Watch;

    inline void Start(uint8_t square) noexcept {
        Square = square;
        Watch.Restart();
    }

    inline void Stop() noexcept {
        Square = Chess::NullPos;
    }

    [[nodiscard]]
    inline bool Playing() const noexcept {
        return Square != Chess::NullPos;
    }

    inline void Update(float deltaTime, float duration) noexcept {
        if (!Playing()) return;

        Watch.Update(deltaTime);

        if (Watch.Finished(duration)) Stop();
    }

    [[nodiscard]]
    inline float ProgressAt(int idx, float duration) const noexcept {
        return Square == idx ? Watch.Progress(duration) : 1.f;
    }
};

namespace KingEffects {
    inline constexpr sf::Color AlertColor(235, 75, 60);
    inline constexpr float PeakAlpha = 0.7f;

    inline constexpr float PulsePeriod = 1.f;
    inline constexpr float MatePulseIn = 0.5f;

    inline constexpr float WiggleDuration = 0.9f;
    inline constexpr float WiggleHz = 5.f;
    inline constexpr float WiggleAngle = 0.08f;
    inline constexpr float Swell = 0.1f;
    inline constexpr float SwellRise = 0.05f;
    inline constexpr float SwellFall = 0.13f;

    inline constexpr float Rear = 0.15f;
    inline constexpr float RearAngle = 0.15f;
    inline constexpr float Fall = 0.75f;
    inline constexpr float Landing = 0.7f;
    inline constexpr float Rebound = 0.25f;
    inline constexpr float RestScale = 0.92f;

    [[nodiscard]]
    inline sf::Color Pulse(float seconds, bool mate) noexcept {
        const float strength = (
            mate ? Utils::Smooth(seconds / MatePulseIn)
            : 0.5f - 0.5f * std::cos(Utils::TwoPi * seconds / PulsePeriod)
        );

        sf::Color color = AlertColor;
        color.a = static_cast<uint8_t>(255.f * PeakAlpha * strength);

        return color;
    }

    [[nodiscard]]
    inline PieceTransform Wiggle(float seconds) noexcept {
        const float envelope = Utils::Smooth(std::min(seconds / SwellRise, (WiggleDuration - seconds) / SwellFall));

        return {
            .Angle = std::sin(Utils::TwoPi * WiggleHz * seconds) * WiggleAngle * envelope,
            .Scale = 1.f + Swell * envelope
        };
    }

    [[nodiscard]]
    inline float Topple(float t) noexcept {
        t = std::clamp(t, 0.f, 1.f);

        if (t < Landing) {
            const float fall = t / Landing;
            return fall * fall;
        }

        const float rebound = (t - Landing) / (1.f - Landing);

        return 1.f - Rebound * std::sin(Utils::Pi * rebound) * (1.f - rebound);
    }

    [[nodiscard]]
    inline PieceTransform Mate(float seconds, float direction) noexcept {
        const float rear = Utils::Smooth(seconds / Rear);
        const float fall = Topple((seconds - Rear) / Fall);

        const float angle = -RearAngle * rear + (Utils::Pi * 0.5f + RearAngle) * fall;

        return {
            .Angle = direction * angle,
            .Scale = std::lerp(1.f + Swell * rear, RestScale, fall)
        };
    }

    [[nodiscard]]
    inline PieceTransform Transform(float seconds, bool mate, float direction) noexcept {
        return mate ? Mate(seconds, direction) : Wiggle(seconds);
    }
}
