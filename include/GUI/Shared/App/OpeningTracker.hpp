#pragma once

#include <string_view>

#include "Chess/Board.hpp"

class OpeningTracker final {
private:
    std::string_view m_Name; // last opening passed through
    bool m_Open{true}; // a listed one is still reachable

public:
    inline void Reset(const Chess::Board& board) noexcept {
        m_Name = {};
        m_Open = true;
        Update(board);
    }

    static bool Listed(uint64_t hash) noexcept;

    void Update(const Chess::Board& board) noexcept;

    [[nodiscard]]
    inline std::string_view Name() const noexcept {
        return m_Name;
    }
};
