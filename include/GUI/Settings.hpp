#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>

namespace Platform {
    [[nodiscard]]
    unsigned int TotalThreads() noexcept;

    [[nodiscard]]
    unsigned int MaxHashMB() noexcept;
}

constexpr inline const char* SettingsFile = "Settings.cfg";

enum class GameMode : uint8_t {
    Engine,
    Local,
    Online,
};

namespace Limits {
    constexpr inline const int ThinkTimeMin = 50; // ms
    constexpr inline const int ThinkTimeMax = 120000;
    constexpr inline const int ThinkTimeStep = 50;
    constexpr inline const int EvalTimeMin = 5; // ms
    constexpr inline const int EvalTimeMax = 100;
    constexpr inline const int EvalTimeStep = 5;
    constexpr inline const int DepthMin = 1;
    constexpr inline const int DepthMax = 20;
    constexpr inline const int VolumeMin = 0;
    constexpr inline const int VolumeMax = 100;
    constexpr inline const int HashMaxMB = 1024;
    constexpr inline const std::size_t PlayerNameMax = 20;
}

constexpr inline const char* ProfileNames[] = {
    "Quick Draw",
    "Fair Square",
    "Hard Knight",
};

constexpr inline const std::size_t ProfileCount = sizeof(ProfileNames) / sizeof(ProfileNames[0]);

struct EngineProfile {
    bool LimitByDepth;
    int ThinkTimeMs;
    int SearchDepth;
    bool OwnBook;
    bool Ponder;
    int HashMB;
};

constexpr inline std::array<EngineProfile, ProfileCount> DefaultProfiles = {{
    {false, 250, 8, true, false, 128},
    {false, 750, 12, true, false, 128},
    {false, 1250, 18, false, true, 512}
    }};

struct Settings {
    // engine
    std::array<EngineProfile, ProfileCount> Profiles{DefaultProfiles};
    std::size_t ActiveProfile{0};
    bool CatchAll{false};
    int Threads{1};
    int EvalTimeMs{20};

    // display
    std::string Theme;
    std::string PieceSet{"neo"};
    bool ShowEvalBar{true};
    bool ShowMoveList{true};
    bool ShowCoordinates{true};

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
