#pragma once

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <optional>

#include "Chess/Chess.hpp"

class ChessClock final {
private:
    int64_t m_Left[2]{};
    std::optional<Chess::PieceColor> m_Running;
    std::chrono::steady_clock::time_point m_Since{};

public:
    inline void Reset(int64_t ms) noexcept {
        m_Left[0] = m_Left[1] = ms;
        m_Running.reset();
    }

    [[nodiscard]]
    inline int64_t Remaining(Chess::PieceColor color) const noexcept {
        int64_t left = m_Left[static_cast<std::size_t>(color)];

        if (m_Running == color) {
            left -= std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - m_Since).count();
        }

        return std::max<int64_t>(0, left);
    }

    inline void Run(std::optional<Chess::PieceColor> side) noexcept {
        if (side == m_Running) return;

        if (m_Running) {
            m_Left[static_cast<std::size_t>(*m_Running)] = Remaining(*m_Running);
        }

        m_Running = side;
        m_Since = std::chrono::steady_clock::now();
    }

    inline void Set(Chess::PieceColor color, int64_t ms) noexcept {
        m_Left[static_cast<std::size_t>(color)] = std::max<int64_t>(0, ms);

        if (m_Running == color) {
            m_Since = std::chrono::steady_clock::now();
        }
    }

    [[nodiscard]]
    inline std::optional<Chess::PieceColor> Running() const noexcept {
        return m_Running;
    }
};
