#pragma once

#include <algorithm>
#include <vector>

#include "Chess/Board.hpp"
#include "Chess/Tables.hpp"

namespace Chess::Eval {
    // call after MoveGen::Init
    void Init();

    // pawn structure cache, keyed by the pawn and king hash
    class PawnTable {
    public:
        struct Entry {
            uint64_t Key{0};
            uint64_t Passed[2]{0, 0}; // per color
            int16_t Mg{0};
            int16_t Eg{0};
            // central squares free for each color, counts only while the other side has a queen
            uint8_t Space[2]{0, 0};
        };

    private:
        std::vector<Entry> m_Entries;

    public:
        void Clear() {
            m_Entries.assign(m_Entries.size(), Entry{});
        }

        [[nodiscard]]
        const Entry* Probe(uint64_t key) const noexcept {
            if (m_Entries.empty()) return nullptr;

            const Entry& e = m_Entries[FastRange(key, m_Entries.size())];
            return (e.Key == key) ? &e : nullptr;
        }

        void Store(uint64_t key, const Entry& entry) noexcept {
            if (m_Entries.empty()) return;

            Entry& slot = m_Entries[FastRange(key, m_Entries.size())];
            slot = entry;
            slot.Key = key;
        }

        void SetSize(unsigned int sizeMb) {
            m_Entries.resize((sizeMb * 1024 * 1024) / sizeof(Entry));
            Clear();
        }

        [[nodiscard]]
        unsigned int GetSize() const noexcept {
            return (m_Entries.size() * sizeof(Entry)) / 1024 / 1024;
        }
    };

    // 0 opening .. 1 bare endgame
    [[nodiscard]]
    inline float EndgameWeight(const Board& board) noexcept {
        return 1.f - std::clamp(static_cast<float>(board.GetPhase()) / Tables::Eval::MaxPhase, 0.f, 1.f);
    }

    [[nodiscard]]
    int Evaluate(const Board& board, PawnTable& pawnTable, float endgameWeight) noexcept;

    [[nodiscard]]
    inline int Evaluate(const Board& board, PawnTable& pawnTable) noexcept {
        return Evaluate(board, pawnTable, EndgameWeight(board));
    }
}
