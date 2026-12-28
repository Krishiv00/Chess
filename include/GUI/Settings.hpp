#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>

#include "Chess/TimeManager.hpp"
#include "GUI/Tables.hpp"

namespace Platform {
    [[nodiscard]]
    unsigned int TotalThreads() noexcept;

    [[nodiscard]]
    unsigned int MaxHashMB() noexcept;
}

enum class GameMode : uint8_t {
    Engine,
    Local,
    Online,
    Review,
};

constexpr inline const char* ProfileNames[] = {
    "Quick Draw",
    "Light Work",
    "Hard Knight",
};

constexpr inline const std::size_t ProfileCount = sizeof(ProfileNames) / sizeof(ProfileNames[0]);

struct EngineProfile {
    bool LimitByDepth;
    int ThinkTimeMs;
    int SearchDepth;
    bool OwnBook;
    int HashMB;
};

constexpr inline std::array<EngineProfile, ProfileCount> DefaultProfiles = {{
    {false, 250, 8, true, 128},
    {false, 500, 12, true, 64},
    {false, 1250, 18, false, 512}
    }};

struct Settings {
    // engine
    std::array<EngineProfile, ProfileCount> Profiles{DefaultProfiles};
    std::size_t ActiveProfile{0};
    bool CatchAll{false};
    bool Ponder{true};
    int PonderFactor{Chess::DefaultPonderFactor};
    int Threads{1};
    int EvalDepth{Tables::Analysis::DefaultDepth};

    // display
    std::string Theme;
    std::string PieceSet{"neo"};
    bool ShowEvalBar{true};
    bool ShowMoveList{true};
    bool ShowCoordinates{true};
    bool ShowOpening{true};
    bool SmoothAnimations{true};

    // time control last picked for a new game, 0 = unlimited
    int Minutes{0};

    // sound
    bool SoundEnabled{true};
    int Volume{100};

    // online
    std::string PlayerName{"Player"};

    // window
    int WindowWidth{0};
    int WindowHeight{0};
    bool WindowMaximized{true};

    [[nodiscard]]
    inline EngineProfile& Active() noexcept {
        return Profiles[ActiveProfile];
    }

    [[nodiscard]]
    inline const EngineProfile& Active() const noexcept {
        return Profiles[ActiveProfile];
    }

    void Load(const std::filesystem::path& path);
    void Save(const std::filesystem::path& path) const;

    void ResetEngine();
    void ResetDisplay();
    void ResetSound();
    void ResetOnline();

private:
    void clamp();
};

// an unfinished game, written while it runs so it can be continued later
struct SavedGame {
    GameMode Mode{GameMode::Local};
    std::string StartFen;
    std::string Moves; // uci, space separated
    bool PlayAsBlack{false};
    bool Flipped{false};
    bool RandomSide{false}; // the engine game drew its colour, rematches swap it
    int Minutes{0};
    int64_t WhiteMs{0};
    int64_t BlackMs{0};
    int64_t StartedAt{0};
    int64_t SavedAt{0}; // unix seconds

    // the seat in an online game
    std::string Code;
    std::string Token;
    std::string Owner;
    std::string PeerName;
    bool Host{false};
    bool HostBlack{false};
    bool RandomHostSide{false};
    bool EvalBar{true};
    bool Assist{false};
    int UndoCount{0};
    int64_t UndoTo{0};

    // false if there is no readable save
    [[nodiscard]]
    bool Load(const std::filesystem::path& path);
    void Save(const std::filesystem::path& path) const;
};
