#pragma once

#include <atomic>
#include <mutex>
#include <optional>
#include <thread>
#include <unordered_map>
#include <vector>

#include "Chess/Chess.hpp"

enum class MoveClass {
    Book, Forced, Brilliant, Great,
    Best, Excellent, Okay, Inaccuracy, Mistake, Blunder
};

inline unsigned int ColorOf(MoveClass c) noexcept {
    static constexpr unsigned int Colors[] = {
        0xA88764, 0x8B8987, 0x1BAAA6, 0x5B8BAF, 0x98BC49,
        0x6FAE5A, 0x97AF8B, 0xF4BF44, 0xE28C28, 0xC93230
    };

    return Colors[static_cast<int>(c)];
}

// what the review says about one position of a line, always complete
struct Reviewed {
    Chess::Evaluation Eval;
    std::optional<MoveClass> Class; // of the move that led here, the start has none
    Chess::Move Best; // the engine's move from here, empty until a following move needs it
};

// works through a line of moves in the background, one position at a time.
// each search starts from an empty engine, so the same game and depth give the same answers
class ReviewRunner final {
private:
    struct Line {
        Chess::Move Best; int Cp{0}; std::optional<int> Mate; float Confidence{0.5f}; bool Valid{false};
    };
    struct Position {
        Line Top, Second;
        std::optional<MoveClass> Class; // of the move that led here
        Chess::Evaluation Eval; // the score shown, set once and then kept
        bool Searched{false}; // false after a forced or engine move, until a following move needs it
    };
    Position m_Last; // written by the search thread only

    Chess::Engine m_Engine; // table sized in the constructor
    int m_Depth{0};
    Chess::PieceColor m_Side{Chess::PieceColor::White};

    mutable std::mutex m_Mutex;
    // every position worked out, by the moves that led to it: nothing is searched twice.
    // the search thread alone adds to it, under the lock
    std::unordered_map<uint64_t, Position> m_Done;
    std::vector<uint64_t> m_Keys; // the line being worked on
    std::atomic<bool> m_Busy{false};

    std::jthread m_Thread; // last member

    static std::vector<uint64_t> keys(const std::vector<Chess::Game>& line);
    Position search(const Chess::Game& game, std::stop_token stop);
    // the position after the engine's own move, taken from the search that chose it
    static std::optional<Position> reuse(const Chess::Game& before, const Chess::Game& after, const Position& was);
    static Chess::Evaluation evaluationOf(const Line& line);
    void publish(std::size_t i, const Position& position);
    // position i is missing, or has to be searched for the move after it
    bool pending(const std::vector<Chess::Game>& line, std::size_t i) const;

    // classes known from the move alone: forced and book
    static std::optional<MoveClass> lookup(const Chess::Game& before, const Chess::Game& after);
    // any other move from `before` to `after`, judged by the engine's view of both
    static MoveClass classify(const Chess::Game& before, const Chess::Game& after, const Position& was, const Position& now);

public:
    ReviewRunner();

    // fills in whatever the line is still missing, in order; a different depth starts over
    void Sync(const std::vector<Chess::Game>& line, int depth, int threads);
    void Stop();
    void NewGame();

    // from the start of the line up to the first position not worked out yet
    [[nodiscard]]
    std::vector<Reviewed> Results(const std::vector<Chess::Game>& line) const;
};
